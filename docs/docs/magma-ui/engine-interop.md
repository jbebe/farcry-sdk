---
sidebar_position: 5
---

# Interop with the Dunia engine

:::info[Verified via reverse engineering]
Symbol names, addresses and call counts are read from `FarCry2_server`'s symbol table (the Linux
dedicated-server build links the same portable UI code with full `magma::` and game-class symbols)
and cross-checked against `Dunia.dll` by string reference. Where a claim is inferred or untraced,
it says so.
:::

A `.mgb` is a **view with no behaviour**. It draws, it animates, it can drive its own timeline — and
that is the whole of what it can do alone. Everything else is a contract with compiled C++ in
`Dunia.dll`, and the contract is made entirely of **names**. This page is that contract.

## The split

| Lives in the `.mgb` | Lives in `Dunia.dll` |
|---|---|
| Geometry, colour, materials, fonts | Every decision |
| Keyframe animation and its easing | What a click *means* |
| Timeline control (`Stop`, `Continue`, `GotoFrameIndex`, `GotoKeyframe`) | The list of action names that exist at all |
| Which named action an event raises | The handler that receives it |
| Which widgets exist, and their names | What text/values go into them |

## The runtime object model

The C++ API is split across three object families that the `.mgb` vocabulary presents as one thing.

```
magma::Engine                     one per process; owns loaded packages
 └── magma::Package               one .mgb
      ├── magma::GenericObjectTable   the package's exported names
      ├── magma::Area              a timeline container
      │    └── magma::Element      a node: transform, visibility, keyframes, actions, UserData
      │         │                  (magma::Focusable is an Element subclass — see below)
      │         └── magma::Widget  the typed behaviour, attached at Element+0x14
      │                            Text, Image, ListBox, Slider, CheckBox, EditBox,
      │                            AreaInstance, PageInstance, ButtonInstance, Placeholder…
      └── magma::Page              a focus/input root that can go on the page stack
```

Three consequences that shape every API call you will make:

- **`Element` and `Widget` are different objects.** `Area::FindElement` returns an `Element*`. The
  `ListBox`/`Text`/`Image` you actually want hangs off it at **`Element+0x14`**, and you must
  type-check it before use. That is exactly what
  `CMagmaFacade::GetWidgetFromXml<T>` (`0x08a65860`) and `CMagmaFacade::GetListBox(Element*)` do:
  read `*(T**)(element + 0x14)`, call its `GetType()`, and run
  `magma::BaseObject::ObjectTypeInfo::IsKindOf(T::Type)`, returning `nullptr` on mismatch.
- **`Focusable` is not a Widget.** `CMagmaFacade::FindElement<magma::Focusable>` (`0x08af2e70`)
  runs `IsKindOf(Focusable::Type)` against the **element itself**, not against `+0x14`. This is the
  runtime counterpart of the `<FOCUSABLE>` wrapper documented in
  [the reference](./reference.md#widget-bodies): the wrapper is the element, the widget body inside
  it is the thing at `+0x14`. So a list box is a `Focusable` element carrying a `ListBox` widget,
  and input arrives as `ListBox::OnKeyDown(Focusable*, const KeyInput&, MessageData&)` — the widget
  is told which focusable it is acting for.
- **Names are resolved through a global registry, not a package pointer.**
  `magma::GenericObjectServer` is a `magma::Singleton` with `FindGenericObject(const Id&)`;
  `magma::Engine::LoadPackage` publishes each package's `GenericObjectTable` into it via
  `RegisterGenericObjectTable`, and `UnloadPackage` withdraws it. Once a package is loaded, its
  exported names are visible process-wide with no reference to the package that supplied them.

| Class | Role | Selected API |
|---|---|---|
| `magma::Engine` | Package lifetime | `LoadPackage(const FileName*, LoadErrorId&)` (+2 overloads), `UnloadPackage(Package*&)`, `UnloadAllPackages()`, `SetViewport`, `InitializeClientEngine(const ClientFactory*)` |
| `magma::Package` | One `.mgb` | `FindArea(Id)`, `FindArea(const BasicString&, bool)`, `AppendArea`, `InsertArea`, `RemoveArea`, `AppendFont`, `InsertMaterial`, `SetDefaultMaterial` |
| `magma::Area` | Timeline container | `FindElement(Id)`, `FindElement(const BasicString&, bool)`, `AppendElement`, `InsertElement(Element*, int)`, `RemoveElement`, `LinkElement`, `UnLinkElement`, `SetVisible(bool,bool)`, `SetPlaying(bool,bool)`, `SetTime`, `Tick(uint,bool)`, `SetFrameRate` |
| `magma::Element` | Scene node | `SetVisible(bool)`, `SetWidget(Widget*)`, `ExecuteActions(uint,uint,ushort)`, `SetTime`, `InsertKeyframe`, `PushDrawHandler`, `CopyFrom` |
| `magma::Focusable` | Input/focus element | `Activate()`, `Escape()`, `SetFocus(InputType)`, `KillFocus(InputType)`, `Enable(bool)`, `SetSelected`, `SetPressed`, `SetDefault`, `PushEventHandler`, `SetNeighbor`, `ResolveNeighbors()` |
| `magma::Widget` | Typed behaviour | `SetParent(EngineObject*)`, `InitState(Focusable*)`, `OnChangeState(Focusable*)`, `On{Key,Mouse}*`, `Interpolate`, `GetAreaLink(uint)` |
| `magma::Page` | Focus root / stack entry | `Enter()`, `Exit()`, `SetSelected(InputType, Focusable*)`, `SelectDefaultElement(InputType)`, `MoveSelection(InputType, Direction::Type)`, `PushEventHandler`, `FindTopPage()`, `Overlapped(Page&)` |

## `CMagmaFacade`: the engine-side UI API

Game code almost never touches `magma::` types directly. It goes through **`CMagmaFacade`**, a
singleton (`CMagmaFacade::ms_instance`, ctor `0x09608020`) of roughly 130 methods that wraps the
raw object model in `CryStringBase`-friendly, null-safe helpers. If you are writing a native UI
plugin, this is the surface to mirror — it already does the `Element+0x14` casting, the
`IsKindOf` checks and the not-found handling.

| Group | Methods |
|---|---|
| **Find by name** | `FindPackage(name)`, `FindArea(Package*, name)`, `FindPage(Package*, name)`, `FindElement(Area*, name/Id)`, `FindElement<T>(Area*, name)`, `FindAreaRecurse(Area*, path)`, `FindAreaInstance`, `FindAutonomousAreaInstance`, `FindList`, `FindText`, `FindImage`, `FindButton`, `FindMaterialInPackage`, `GetElement(Area*, index)`, `GetElementIndex`, `FindElementIndex` |
| **Global registry** | `GetGenericObject<T>(name)` for `Area`/`Element`/`Focusable`/`Page`/`Keyframe`/`PageFocusable`; `GetGenericObjectWidget<T>(name / Id)` for `ListBox`/`Text`/`EditBox`/`Image`/`Widget`/`AreaInstance`; `GetGenericObjectId(name)`, `GetGenericObjectFrameIndex(name)` |
| **Text** | `SetLabel(Text*, char/wchar_t, colour)`, `SetLabel(Area*, …)`, `SetLabel(AreaInstance*, …)`, `GetLabel(const AreaInstance*)`, `SetLabelRecurse(Area*, …)`, `LocalizeText(Area*, name, CStringID, bool)`, `GetVisibleStringLengthOfWrappedText` |
| **Geometry / visibility** | `SetVisible(Element*/Area*/AutonomousAreaInstance*, bool)`, `SetChildVisible(Area*, name/Id, bool)`, `GetPosition`, `SetPosition(Element*, Vec2i)`, `GetSize`, `GetColor`/`SetColor(Element*, Vec4f)`, `AlignElementPositionRelativeTo(Element*, Element*, bool, EElementAlignment)`, `ResizeFitColumns` |
| **Timeline** | `SetPlaying`/`IsPlaying`, `SetCurrentFrame`/`GetCurrentFrame`, `SetFrameRate`, `GetNextKeyFrame(Keyframe*)` — each overloaded for `Area*`, `AreaInstance*` and `AutonomousAreaInstance*` |
| **Lists** | `AddItem(ListBox*, const char*, void* userData)`, `RemoveItem`, `RemoveAllItems`, `SetItemColumn(…, const char*/Material*)`, `SetItemColumnColor`, `SetItemDisabled`, `SetItemPlaying`, `SetHeaderText`, `UseAsColumn`, `SetMaxVisibleItems`, `SelectNextListItem`, `SelectPreviousListItem`, `SetNomadListCurrentItem`, `GetListBox(Element* / name)` |
| **Materials** | `GetMaterial(pkg, name)`, `SetMaterial(Element*, Material*)`, `SetMaterial(AutonomousAreaInstance*, Material*, name)`, `CreateTexture(void*, size, name, Material*&)`, `CreateTexture(CSmartResourcePtr<CTextureResource>&, name, Material*&)`, `GetMaterialSize` |
| **Page stack / focus** | `Push(Page*, …)`, `Pop(…)`, `Peek(…)`, `GetPage(NamedObject*)`, `SelectDefaultElement(Page*, InputType)`, `ClearDefaultElement`, `SelectElement(Page*, name, InputType)`, `SelectWidget(Page*, Widget*)`, `PushMouseCursor`/`PopMouseCursor` |
| **Handlers** | `PushEventHandler(Page*, CEventHandlerNomadUI*)`, `PopEventHandler(Focusable*, EventHandler*)`, `PopAllEventHandlers(Page*)`, `PushPageHandler(Page*, CPageHandlerNomadUI*)`, `PopAllPageHandlers`, `PopAreaHandler` |
| **UserData** | `GetUserDataInteger(Action*, key, int&)`, `CopyUserData(UserData*, UserData*)` |
| **Type tests** | `IsMagmaListBox`, `IsMagmaText`, `IsMagmaImage`, `IsMagmaAreaInstance`, `IsMagmaAutonomousAreaInstance`, `IsMagmaButtonInstance`, `IsNameMatching(Focusable&, name)` |
| **XML config** | `GetWidgetFromXml<T>(Area*, XmlNodeRef&, tag, T*&)`, `GetAreaFromXml(Area*, XmlNodeRef&, tag, Area*&)` |

`CreateTexture` is the one route by which content that is *not* in any `.mgb` reaches the screen: it
wraps a raw buffer or a `CTextureResource` into a `magma::Material` you can then hand to
`SetMaterial`. Everything else in the table operates on objects the package already authored.

Two lighter-weight value handles wrap the same objects for call sites that only need a few
operations — `CPageHandle` (`FindElement`, `GetSelected`/`SetSelected`, `SelectDefaultElement`,
`PushEventHandler`, `PushAreaHandler`, `KeyDown`/`KeyUp`, `IsOnStack()`, `SetPlaying`,
`Get`/`SetCurrentFrame`, `GetId`) and `CAreaHandle` (`FindElement`, `GetUserData`, `IsVisible`,
`IsPlaying`, `GetCurrentFrame`, `IsKindOf`). `CPageStackHandle::Push(CPageHandle, …)` is the
handle-level page push.

## Actions: a registry compiled into the binary

`ACTIONNAME` in a `.mgb` is `CRC32(string)`. `magma::ActionServer` holds a `name-hash → Action*
(*create)()` table, built once at startup by exactly two registrars:

| Registrar | `FarCry2_server` | `Dunia.dll` | Registers |
|---|---|---|---|
| `magma::ActionServer::RegisterStandardActions` | `0x09fdb500` | `0x10ab8000` | **6** — magma's own |
| `CMagmaActionDispatcher::RegisterCustomActions` | `0x095f47f0` | `0x105031b0` | **81** — the game's |

`magma::ActionServer::RegisterAction(char const* name, Action* (*create)())` takes a literal string
and a factory pointer, hashes the name with `magma::Id::Hash`, and appends a `CreateEntry`.
`MakeAction` later runs `FindActionCreateFunc` — a linear scan — and calls the factory. **There is no
data path into this table.** A name your package fires that nobody registered resolves to nothing.

Each game action is a template instantiated over a per-action C++ symbol, which is what makes 81
distinct classes out of two templates:

```
CActionSignal<&_magmaactiondispatcher_NavBar_ButtonActivated>::CreateObject
CInputAction  <&_magmaactiondispatcher_Vote>::CreateObject
```

`CInputAction` is the variant carrying a `Trigger` string — which is exactly the `Trigger` `UserData`
key you see on `KeyPressed`, `Vote`, `Setting_Next_Value` and the `*_Gamepad` actions in shipped
packages. **An action's argument schema is compiled in too**: `SoundEvent` reads
`Sound Event Name` + `Sound Event Type` because its C++ class does, and no other keys mean anything
to it.

### The six standard actions

`Continue`, `GotoFrameIndex`, `GotoKeyframe`, `PopPage`, `PushPage`, `Stop` — the first five read
directly off `Dunia.dll 0x10ab8000`'s string references, the sixth confirmed by
`CRC32("Stop") = 0x1964B988`, the hash on 1,279 corpus keyframes.

**`PushPage` and `PopPage` are registered and no shipped package uses either** (0 uses of
`#3FDC56C2` / `#2BB5AD8B` across all 50). They are the one unexplored data-only capability: page
navigation without native code. Their argument keys are unknown for the same reason —
there is no shipped example to read them off.

### The 81 game actions

The complete registry, from the union of `RegisterCustomActions`' string references and the
`CActionSignal`/`CInputAction` template instantiations (both sets agree at exactly 81):

| Group | Names |
|---|---|
| Generic widget | `Activated`, `Escaped`, `CheckBox_Activate`, `ListBox_SelectionChanged`, `List_Item_Selected`, `Slider_ValueChanged`, `SetFocusNomad`, `SetFocusListNomad`, `ShowElementNomad`, `HideElementNomad`, `ShowSelectionListNomad`, `HidePageNomad`, `KeyPressed`, `SoundEvent` |
| Menu lists | `MenuList_Item_Activated`, `MenuList_Item_Escaped`, `MenuList_Item_Selected`, `MenuList_SelectItem`, `MenuList_Left_KeyDown`, `MenuList_Right_KeyDown`, `MapList_Item_Escaped`, `TapeList_Item_Selected` |
| Settings rows | `Setting_Activated`, `Setting_Next_Value`, `Setting_Previous_Value` |
| Drop-downs | `DropDown_Activate`, `DropDown_Item_Activate`, `DropDown_Item_Escape`, `DropDown_GotFocus`, `DropDown_LostFocus` |
| Message boxes | `MessageBox_Accept`, `MessageBox_Cancel`, `MessageBoxList_SelectItem` |
| Nav bar | `NavBar_ButtonActivated` |
| Music / misc | `OnMainMenuMusicStart`, `OnMainMenuMusicStop`, `OnCreditMusicStart`, `Diamond_StartCount` |
| Bazaar | `Bazaar_Buy`, `Bazaar_Buy_Gamepad`, `Bazaar_Cancel`, `Bazaar_CancelShopPad`, `Bazaar_CancelCheckoutPad`, `Bazaar_CheckOut`, `Bazaar_CheckOut_Gamepad`, `Bazaar_Checkout_List_Selected`, `Bazaar_Category_LeftSelectPad`, `Bazaar_Category_RightSelectPad`, `Bazaar_WeaponShop_Category_Selected`, `Bazaar_WeaponShop_MainList_Selected`, `Bazaar_Done`, `BazaarShop_AddRemove`, `BazaarCheckout_AddRemove` |
| Map editor (IGE) | `IGE_SelectTool`, `IGE_Tool_Settings_HeaderFocus`, `IGE_Tool_Settings_Update`, `IGE_Toolbox_Open_Done`, `IGE_Toolbox_Close_Done` |
| Multiplayer | `Multi_JoinMatch`, `Multi_DeleteMap`, `Multi_LaunchMapEditor`, `Multi_Loadout_ChangeWeapon`, `Multi_XP_ChangeRank`, `Multi_Avatar_ButtonActivated`, `Multi_Avatar_ButtonFocus`, `Multi_Avatar_CustomizationButton`, `Multi_Avatar_CustomizationLeftButton`, `Multi_Avatar_CustomizationRightButton`, `Vote` |
| Profile / chat | `Profile_Create`, `Profile_Load`, `Profile_ApplyChanges`, `Profile_UbiCom`, `CHAT_Setup`, `CHAT_Commit`, `CHAT_Cancel` |
| Player popup | `PlayerPopup_Show`, `PlayerPopup_Next`, `PlayerPopup_Previous` |
| Pause screens | `Pause_JackalFiles_TitleLR_Selected`, `Pause_PlayerStats_SettingsLR_Selected` |

Names that read generically (`Activated`, `Escaped`, `KeyPressed`, `SoundEvent`, the `*Nomad`
family) are the reusable ones. Everything under Bazaar/IGE/Multi/Profile is a doorbell wired to one
screen's handler: fire `Bazaar_Buy` from your own page and you get either nothing or the weapon shop
doing something you did not intend.

## Dispatch, and who is listening

`CActionSignalBase::Execute` (`FarCry2_server 0x095f9630`) is the `Action::Execute` override every
signal action shares — raising the action is a signal emission, not a direct call.

The receiving side is ordinary game code implementing **`OnActionSignal`**. Roughly forty classes do,
one per screen or service:

```
CFCXBaseOptionPage   CFCXOptionNetworkPage   CFCXBrightnessPage      CFCXLobbyPage
CFCXPauseBuddiesPage CFCXPauseGameStatsPage  CFCXPlayerStatsPage     CFCXReputationPage
CBazaarComputerUI    CLoadOutUI              CPlayerPopupMenu        CEndOfGamePage
CFCXMainHudUI        CFCXHudService          CSavePointSaveGamePage  CGameOverLoadPage
CFCXMultiCreateMapRotationPage   CValueListSetting<unsigned int>     …
```

### The routing

Signals reach those classes through **`CMagmaActionDispatcher::OnActionSignal(const CStringID&,
magma::Action*)`** (`0x095f6370`). Decompiled, it does four things in this order:

1. **Snapshots the listener list.** The live `std::list<IMagmaActionListener*>` is copied to a
   temporary before anything is called, so a handler may register or unregister listeners mid-signal
   without invalidating the walk.
2. **Handles five actions itself, before any listener sees them** — see below.
3. **Otherwise broadcasts**, newest registration first, to every registered
   `IMagmaActionListener`:

   ```cpp
   if (m_listenersEnabled)                          // byte at dispatcher+4
       for (IMagmaActionListener* l : reverse(snapshot))
           if (l->IsActionListenerEnabled())        // vtable slot 0
               if (l->OnActionSignal(id, action))   // vtable slot 1
                   return;                          // consumed — no one else runs
   ```
4. Frees the snapshot.

So dispatch is a **global, ordered chain of responsibility, not page scoping**. Five facts follow:

- **The newest registration is asked first.** `CMagmaActionDispatcher::AddListener` (`0x095f4780`)
  scans for the pointer first and appends only if absent, so registration is idempotent. The walk
  starts at the list's tail and follows the back links: the most recent registrant gets first
  refusal on every signal. Both builds walk it this way **(RE-verified)**: server `0x095f6370`, GOG
  `0x104F5A70`.
- **A page registers when it is shown.** `CUIPageBase::Show` (GOG `0x10108730`) adds the page to
  the dispatcher, but only when its Magma page is bound and not already visible. `Hide` (GOG
  `0x10108860`) removes it. So the page shown last is offered every signal before the pages
  beneath it **(RE-verified on GOG)**.
- **The first listener returning true consumes the signal.** Nothing downstream runs. A listener
  that handles an action it did not author will silently starve the screen that owns it.
- **`IsActionListenerEnabled()` is the gate that makes a global broadcast behave like page scoping.**
  Each listener declares whether it is currently interested; `CUIPageBase` exposes this as the
  overridable `OnIsActionListenerEnabled()`, which is how a page that is loaded but not on top stops
  responding.
- **There is a global kill switch.** The byte at `dispatcher+4` gates the entire loop.
  `CFCXUiService::DisableMagmaActionDispatcherOneFrame()` (`0x091eed00`) clears it and sets a flag to
  restore it next frame — used to swallow input during transitions. The five built-in actions below
  sit *outside* this gate and still fire while listeners are muted.

### Five actions the dispatcher handles itself

These never reach a listener, and therefore need **no native code at all**. Their `UserData` keys are
read by string, and the names match what the corpus actually uses
([reference](./reference.md#the-action-catalogue)):

| Action | Hash | Keys read | Effect |
|---|---|---|---|
| `ShowElementNomad` | `0xD43EE265` | `Target element` (link) | `Element::SetVisible(true)` |
| `HideElementNomad` | `0x4A5A04D2` | `Target element` (link) | `Element::SetVisible(false)` |
| `SetFocusNomad` | `0xCA729FD4` | `Target element` (link) | `Page::SetSelected(page, controller, element)` |
| `SetFocusListNomad` | `0x0AE41C5B` | `Target list` (link), `Top?` (bool) | selects first or last item, then focuses the list |
| `ShowSelectionListNomad` | `0xB8E88588` | `Target list` (link), `Focus?` (bool) | toggles the list's selection highlight without moving focus |

The hashes are plain **CRC32** of the action name — confirmed by computing all five and matching the
dispatcher's compiled constants exactly, which also re-confirms `CRC32("Stop") = 0x1964B988` from the
keyframe corpus. `SetFocusNomad` resolves the owning page with `CMagmaFacade::GetPage(NamedObject*)`
rather than being told it, so the target element may live anywhere in the loaded tree.

### The second hop: pages and modules

`CUIPageBase` is itself an `IMagmaActionListener`. Its base `OnActionSignal` (`0x091296e0`) is a
second chain of responsibility:

```cpp
bool CUIPageBase::OnActionSignal(const CStringID& id, magma::Action* a) {
    for (IUIModule* m : m_modules)      // populated by RegisterModule
        if (m->OnActionSignal(id, a))   // vtable slot 6
            return true;
    return false;
}
```

A derived page overrides this, handles its own actions, and delegates the rest to the base — which
offers them to each `IUIModule` registered via `CUIPageBase::RegisterModule(IUIModule*)` /
`UnRegisterModule`. `CNavBarModule` is the worked example: it is a reusable widget-plus-behaviour
bundle with `OnLinkedToPage(CUIPageBase*)` / `OnUnLinkedToPage(CUIPageBase*)` hooks, shared by every
screen with a nav bar instead of being reimplemented per page.

The full round trip is therefore:

```
element raises ACTIONNAME
  → ActionServer::MakeAction builds the registered Action object (its UserData = the arguments)
    → CMagmaActionDispatcher::OnActionSignal(CStringID(name), action)
       ├── one of the five built-ins?  handle inline, done
       └── else, newest registration first, to each enabled IMagmaActionListener
            └── CUIPageBase::OnActionSignal
                 ├── the derived page's own handling
                 └── each registered IUIModule, until one returns true
```

## Registering for events

Actions are only one of **four** independent notification mechanisms. They differ in what they
observe and where you attach them, and a real screen uses several at once.

| Mechanism | Interface | Attach to | Observes |
|---|---|---|---|
| Action listener | `IMagmaActionListener` | dispatcher (global) | named actions raised by any element |
| Event handler | `magma::EventHandler` | a `Focusable`, or a `Page` | input and focus on that widget/page |
| Page handler | `magma::PageHandler` | a `Page` | page lifecycle and page-level input |
| Draw / area handler | `magma::DrawHandler`, `magma::AreaHandler` | an `Element` / an `Area` | the render pass |

### Event handlers — per-widget input and focus

`magma::EventHandler` is a virtual interface. Every method takes the `Focusable` it concerns, so one
handler instance can serve many widgets:

```cpp
OnActivate(Focusable&)                          OnEscape(Focusable&)
OnSetFocus(Focusable&)                          OnKillFocus(Focusable&)
OnKeyDown(Focusable&, const KeyInput&)          OnKeyUp(Focusable&, const KeyInput&)
OnMouseDown/OnMouseUp/OnMouseMove(Focusable&, const MouseInput&)
OnMouseEnter/OnMouseLeave/OnMouseDoubleClick(Focusable&, const MouseInput&)
OnEnterPageInstance(InputType, PageInstance*, Focusable&, Focusable&, Focusable*&)
```

Handlers form a **stack**, not a list: `Focusable::PushEventHandler(RefPtr<EventHandler>)`,
`PopEventHandler()`, `PopAllEventHandlers()`, with the same trio on `magma::Page`
(plus `Page::HasPushedEventHandler`). The `Focusable::Notify*` family (`NotifyActivate`,
`NotifySetFocus`, `NotifyKeyDown`, `NotifyMouseEnter`, …) is what walks that stack; the
`Focusable::KeyDown`/`MouseDown`/`Activate` entry points are what the engine calls into.

Game code does not implement `magma::EventHandler` directly. It derives **`CEventHandlerNomadUI`**,
which owns a nested `SEventHandlerImpl : magma::EventHandler` and forwards to the outer class's own
virtuals (`OnKeyDown`, `OnKeyUp`, `OnMouseDown`, `OnMouseUp`, `SetFocus`, `KillFocus`) — a pimpl that
keeps game classes free of magma's inheritance. Registration is
`CUIPageBase::AddEventHandler(CEventHandlerNomadUI*)` / `RemoveEventHandler`, which reaches
`CMagmaFacade::PushEventHandler(Page*, CEventHandlerNomadUI*)`.

### Page handlers — lifecycle

`magma::PageHandler` covers what an event handler cannot see:

```cpp
OnEnter(Page&)                 OnExit(Page&)
OnTick(Page&, uint)
OnKeyDown/OnKeyUp(Page&, const KeyInput&)
OnMouseDown/Up/Move/Enter/Leave/DoubleClick(Page&, const MouseInput&)
OnOverlapped(Page&, Page&)     OnUnOverlapped(Page&, Page&)
```

`Overlapped`/`UnOverlapped` fire when another page is pushed on top of or popped off this one — the
correct hook for "pause when a dialog opens". The game's adapter is `CPageHandlerNomadUI`, pushed
with `CMagmaFacade::PushPageHandler(Page*, CPageHandlerNomadUI*)`; `Page::NotifyPageHandlers` walks
them, and `Page::HasPushedPageHandlerType(const Handler::ObjectTypeInfo*)` tests for one by type.

### Draw handlers — the render pass

`magma::DrawHandler` (`OnPreDraw(const Element&)`, `OnPostDraw(const Element&)`) and
`magma::AreaHandler` (`OnPreDraw(Area&)`, `OnPostDraw(Area&)`) bracket drawing. Push them with
`Element::PushDrawHandler(RefPtr<DrawHandler>)` / `Area::PushDrawHandler` /
`Area::PushAreaHandler(RefPtr<AreaHandler>)`, and the matching `Pop…`/`PopAll…`. These are the only
hooks that let native code inject rendering into a Magma page rather than merely reposition
authored content.

## Page lifecycle

`CUIPageBase` is the base every menu screen derives from. Its surface is small, and a native page
must participate in all of it:

| Group | Methods |
|---|---|
| Lifetime | `Init()` / `DoInit()`, `Unload()` / `DoUnload()`, `Shutdown()` / `DoShutdown()` |
| Display | `Display()`, `Hide()`, `Update(float)`, `GetShowCursor()`, `GetLayer()`, `GetTopLevel()` |
| Binding | `SetPage(magma::Page*)`, `FetchMagmaElements()`, `ConfigPage()` |
| Navigation | `PushPage()`, `PopPage()` |
| Events | `OnActionSignal(const CStringID&, magma::Action*)`, `AddListener`/`RemoveListener(IMagmaActionListener*)`, `IsActionListenerEnabled()` / `OnIsActionListenerEnabled()`, `AddEventHandler`/`RemoveEventHandler(CEventHandlerNomadUI*)` |
| Composition | `RegisterModule`/`UnRegisterModule(IUIModule*)`, `AddCommand`/`RemoveCommand(CUICommand*)`, `ExecuteCommands()` |

`Init()` is the step that binds the C++ object to its layout, by hashing the page's authored name and
resolving it through `GenericObjectServer::FindGenericObject` — which is why a page's `.mgb` must be
loaded before its class is constructed, and why skipping `Init()` produces a page object whose
element pointers are all null. `FetchMagmaElements()` is the override where a derived page grabs and
caches the widgets it will drive; `ConfigPage()` is a pure forward to a vtable slot, i.e. a
derived-class hook with no base behaviour.

## Reading and writing parameters

`magma::UserData` is the parameter store. Every element, and every `Action` object, is a `UserData`
— a keyed map of `magma::Variant`, addressable by `magma::Id` (the name hash) or by the literal
string. It is **readable and writable at runtime**, which makes it the general-purpose channel
between the layout and the code.

| Direction | Methods |
|---|---|
| Read | `GetUserData(key)` → `Variant`; typed: `GetUserDataBool`, `GetUserDataInteger`, `GetUserDataFloat`, `GetUserDataString`, `GetUserDataPointer`, `GetUserDataElement`, `GetUserDataArea`, `GetUserDataAreaLink` (→ `FullLink*`), `GetUserDataKeyframe`, `GetUserDataStringResourceExternalId` — each `(key, out&)` returning `bool` |
| Enumerate | `GetUserDataItem(uint index)` |
| Write | `AddUserData(key, const Variant&)`, `SetUserData(key, const Variant&)`, `RemoveUserData(key)`, `ReserveNbUserData(uint)`, `CopyFrom(EngineObject*)` |

Every typed getter has both a `magma::Id` and a `BasicString<char>` overload, and they map
one-to-one onto the `UserData` value kinds you author in the `.mgb`
([reference](./reference.md#userdata-properties)) — so the XML side and the C++ side are the same
table seen from two directions.

**This is how an action's arguments arrive.** `CMagmaActionDispatcher::OnActionSignal` reads
`Target element` and `Focus?` straight off the `Action*` it is handed, and
`CMagmaFacade::GetUserDataInteger(magma::Action*, const char*, int&)` is the convenience wrapper
game handlers use. An action's argument schema is not declared anywhere — it is whichever keys its
C++ class chooses to read, which is why the tables in the reference were recovered by decompilation
rather than from a manifest.

### Per-instance overrides on `AreaInstance`

The one place Magma does have something like data binding is `magma::AreaInstance` — an element that
re-instantiates another `Area`. Rather than editing the shared source area, you override values
**per instance, keyed by `Id`**:

| Call | Overrides |
|---|---|
| `AreaInstance::SetLabel(Id, const BasicString<wchar_t>&)` (also `(const char*, …)` and `PKw` forms) | a text element's string inside this instance |
| `AreaInstance::SetStringResourceLabel(Id, const StringResourceExternalId&)` | the same, as a localised OASIS key |
| `AreaInstance::SetMaterial(Id, Material*)` / `(const char*, Material*)` | an image's material inside this instance |
| `AreaInstance::RemoveLabel(Id)`, `RemoveResourceLabel(Id)` | drops back to the source area's value |
| `AreaInstance::SetTimeOffset(int)`, `SetIndexOffset(int)` | staggers this instance's timeline |

`CMagmaFacade` mirrors these as `SetLabel(AreaInstance*, …)`, `GetLabel(const AreaInstance*)` and
`GetSubAreaInstance(AreaInstance*, name)`. Authoring one row/card/button area and stamping it out N
times with different labels is exactly this mechanism, and it is why `AreaInstance` is the
second-most common element in the corpus.

These overrides are applied by code after the package is live.

## How runtime data reaches a widget

Nothing in a `.mgb` is filled in at load time — there is no templating pass and no substitution.
Native code **finds live objects by name hash and writes into them** (the nearest thing to binding
is the per-instance `AreaInstance` override described [above](#per-instance-overrides-on-areainstance),
which is also applied by code after load):

| Call | Call sites | Role |
|---|---|---|
| `magma::Package::FindArea` | 20 | area by name |
| `magma::Area::FindElement` | 60 | element by name |
| `magma::UserData::GetUserDataElement` | 12 | resolve a `FullLink` property to a widget |
| `magma::ListBox::AddItem` | 81 | append a row |
| `magma::ListBox::RemoveAllItems` | 70 | clear before a rebuild |
| `magma::Element::SetVisible` | 94 | show/hide |
| `magma::Slider::SetValue` | 16 | push a value |
| `magma::TextBase::SetString` | — | push text |

### The name contract, in both directions

- **Names the code demands of your layout.** `CUIPageBase::FetchMagmaElements` looks up
  `p_menu_nav` → `l_menu_nav_list` and `a_title_bar` → `t_page_title` by hardcoded name. Miss one and
  the page renders empty — `AddButton` returns −1 and does nothing.
- **Names your layout offers to the code.** The `SETTING_*` `UserData` `FullLink` properties are a
  manifest: "the widget you will ask for as `SETTING_DIFFICULTY` is this one". That is the closest
  thing Magma has to a binding, and it carries a pointer, not a value.

Both are covered with worked examples in
[binding a page to native code](./patterns.md#binding-a-page-to-native-code).

## Element names are indirected through XML config

The name a page looks up is not always a literal in the binary. Two cooperating systems put an XML
file in between.

**`CFCXUiService::AddMagmaUIConfig(CMagmaConfigUIResource*)`** (`0x091f0640`) walks a config
resource's XML children, hashes each node's *name* with `magma::Id::Hash`, and inserts it into a
`std::map<magma::Id, XmlNodeRef>` on the service, recursing into nested resource containers. The
result is a registry of config nodes keyed by hashed name.

**`CMagmaFacade::GetWidgetFromXml<T>(magma::Area* root, XmlNodeRef& cfg, const char* childTag,
T*& out)`** then resolves a widget through one of those nodes. Both compiled specializations
(`magma::Text` at `0x08a65860`, `magma::AreaInstance` at `0x08a656c0`) are byte-for-byte the same
shape:

1. `cfg->findChild(childTag)` — bail if absent, leaving `out` untouched;
2. read the **`path`** attribute → `CMagmaFacade::FindAreaRecurse(root, path)`;
3. read the **`text`** attribute → `magma::Area::FindElement(area, name)`;
4. type-check `*(T**)(element + 0x14)` with `IsKindOf(T::Type)`; `nullptr` on mismatch.

So a config node child looks like `<someTag path="a_containing_area" text="t_the_element"/>`, and
the attribute names are fixed regardless of widget type. `GetAreaFromXml` is the same for areas.

Separately, **`CMagmaElementFactory`** (singleton, ctor `0x09283310`) is a fuller version of the
same idea: `LoadFromXML(const XmlConstNodeRef&)` parses a config into per-page `CFactoryPage`
objects — each holding a package name, page attributes, an element map and a material map keyed by
`CStringID` — with `ParseItems` and `ParseMaterials` doing the reading. Pages then ask for logical
names: `GetElement(pageId, id)`, `GetText`, `GetListBox`, `GetImage`, `GetAreaInstance`,
`GetButtonInstance`, `GetPrivateElement`, `GetMaterial`, `GetElementName(pageId, id)`,
`GetPackageName(pageId)`, `GetPageAttributes(pageId)`. `CFactoryPage::CacheElements(Area*,
Package*)` and `CElement::Cache(Area*)` resolve the logical names against a live package once, and
`RebuildElement`, `CopyElements(pageA, pageB)`, `Finalize(pageId)` and `Reset()` manage the lifetime.

The modding consequence: where a screen goes through the factory or `GetWidgetFromXml`,
**the binding between code and layout is a data file, not a hardcoded string** — you can re-point it
at differently-named widgets without patching code. Where a screen calls `FindElement` with a
literal (as `CUIPageBase::FetchMagmaElements` does for `p_menu_nav` and `a_title_bar`), you cannot.
Which screens use which is not enumerated.

## Adding widgets at runtime

**You don't, and neither does the game.**

The mutation API exists and is complete — `Area::AppendElement(Element*)`,
`Area::InsertElement(Element*, int)`, `RemoveElement`, `LinkElement`/`UnLinkElement`,
`ReserveNbElement(int)`, `Element::SetWidget(Widget*)`, `Package::AppendArea`/`InsertArea`, and every
element type has a `ms_pool` `magma::MemoryPool` to allocate from. But it is the **package loader's**
API: `magma::BinaryLoadVisitor` builds the tree with it while parsing the `.mgb`. No game-code call
sites were observed constructing an element and appending it to a live area, and the whole rest of
the API — find-by-name, type-check, set properties — is shaped around the assumption that the tree
is fixed once loaded.

What the game does instead, in descending order of how much you get for free:

1. **`ListBox` items.** The one genuine create-at-runtime path. `ListBox::AddItem(const wstring&,
   void* userData)` (also `const wchar_t*` and `StringResourceExternalId` overloads) clones the
   authored row template per item; `InsertItem(int, …)`, `RemoveItem(int)`, `RemoveAllItems(bool)`
   and `RemoveDuplicatedItems()` complete it. Rows are addressed by index thereafter:
   `SetItemColumn(row, col, text/Material*)`, `SetItemColumnColor`, `SetItemDisabled`,
   `SetCurrentItem(int, bool, bool)`, `Sort(int)` / `SetSortFunction(const SortFunctor*)`,
   `FindItem(const wchar_t*)`, `GetAreaLink(uint)` for the row's own area. The `void* userData` you
   pass to `AddItem` round-trips back to you, which is how rows carry a payload pointer.
2. **`AreaInstance` stamping.** Instantiate an authored area repeatedly and override labels and
   materials per instance, as above.
3. **Pre-authored slots.** Author more widgets than you need and drive the ones you use by name.
   This is the standard trick for a variable-length screen that is not a list — and it is what FCSE
   does: ship a layout declaring 20 `FCSE_SLOT_nn` widgets, then bind them one per row. The slot
   count is a limit on lines rather than on content, since a window over a longer list can rebind
   all 20 whenever it moves.

:::danger[Authoring a slot `HIDDEN` and revealing it from code does not work]
It is the obvious way to build such a bank. `HIDDEN` and `magma::Element::SetVisible` are **different bits of the same flags byte** at
`element+0x34`: `SetVisible` (`0x10ab13f0`) writes bit 0, while the authored `HIDDEN` flag is bit 1 —
and magma's draw collection (`0x10ad3fb0`) skips any element whose bit 1 is set. So `SetVisible(true)`
on an authored-hidden element leaves it in a state that is neither drawn nor inert, and the engine
dereferences a null shortly after.

Author every slot visible and hide the unused ones at runtime instead. That only ever moves bit 0,
which is what `ShowElementNomad` and `HideElementNomad` do, so it is a path the engine already
exercises. To reach a slot's element without binding anything to it, resolve the page's own
`FullLink` property by name with `magma::UserData::GetUserDataElement` (`0x10a963a0`,
`bool(const std::string&, Element*&)`) — the same lookup `CUISettingBase::FetchMagmaElements`
performs. Resolve once after the page's `Init`, cache the pointers, and toggle them per rebuild.
:::

`Area::SetDynamicSize()` and `Area::SetStaticBox(const Rect2D<short>&)` control whether the
container re-measures itself after its contents change, which is what keeps a rebuilt list from
clipping.

:::warning[Rebuilds discard anything you appended out-of-band]
`RemoveAllItems` at 70 call sites against `AddItem` at 81 is the shape of the whole system: screens
**rebuild their lists from scratch** every time they display. Anything inserted outside that rebuild
disappears on the next `Display()`.
:::

## Driving an area's timeline from code

:::info[Verified via reverse engineering]
Traced in the Steam `Dunia.dll` and used live on the GOG build through the address library.
Addresses are Steam.
:::

How the HUD shows its pills, and how a mod shows anything it authored the same way. `CFCXMainHudUI`
caches the pills `Area` and, to show it, calls `Area::SetTime(0, true, false)` then the area's virtual
`SetPlaying(true, false)` (`0x10807740`). The keyframes and the `Stop` action in the layout do the
rest.

| Call | Address | Signature |
|---|---|---|
| `GenericObjectServer` singleton | `[0x10fe3f60]` | read off `CMagmaFacade::GetGenericObject<Keyframe>` (`0x10534500`), whose second instruction loads it |
| `GenericObjectServer::FindGenericObject` | `0x10aa6f60` | `__thiscall(server, const magma::Id*)` → `GenericObject*`, or null |
| the object a `GenericObject` resolves to | `0x10aa65c0` | `__thiscall(genericObject + 0xC)` → the last object of its `FullLink` |
| `magma::Id::Hash` | `0x10aa7150` | CRC32 of the name |
| `Element::SetVisible` | `0x10ab13f0` | `__thiscall(element, int)` |
| `Area::SetTime` | `0x10a973e0` | `__thiscall(area, u32 milliseconds, bool executeActions, bool)`, `ret 0xC` |
| `Area::SetPlaying` | `0x10a973a0` | `__thiscall(area, bool playing, bool)` |

`FindGenericObject` takes the id **by reference**. Passing the hash itself dereferences it as an address
and crashes in the table lookup **(crashed)**.

An `Area` keeps its milliseconds per frame as a `u16` at `+0x18`, its playhead in milliseconds as a
`u32` at `+0x4C`, and its playing flag as a byte at `+0x54`; the frame is the playhead divided by the
frame time. After `SetTime` and `SetPlaying` the playhead advances in real time
**(measured)**.

**`SetTime` blends between keyframes, with no play.** Each element finds the keyframes either side of
the time and hands its widget's `Interpolate` (vtable `+0x5C`) both states, the fraction of the way and
the later keyframe's easing; a keyframe keeps its state at `+0x14`, its frame at `+0x18` and its easing
at `+0x1C`, and an element its keyframes from `+0x1C` to `+0x20` **(RE-verified)**. So a timeline of two
keyframes, the later one `Linear`, maps a frame to a value: Dialog System sets each row's stain to its
text's width, and its list's left edge, by the frame it sets **(seen in game)**.

**An instance of another package's area is that area, not a copy.** The `Area` an export's path
resolves to through an instance has the defining package for parent, so every instance of it, in any
package, shares its playhead and frame time: changing either for one changes it for all
**(seen in game: `common.mgb`'s page flip, instanced in the HUD, has a package other than the HUD's
for parent)**.

**A keyframe's actions run when an element moves onto that keyframe, not when its time is set.** Each
element remembers the time it was last set to at `+0x2C` and the index of its keyframe then in the
low 12 bits of `+0x30` (all ones for none); its keyframe is the last one at or before the time. An
element whose only keyframe is at frame 0 therefore runs that keyframe's actions once, the first
time, and never again however often its area is set back to 0. Writing `0xFFFFFFFF` to its time and
all ones to the index bits first makes the next `SetTime` run them again **(RE-verified; the page
flip's sound then plays on every turn)**.

Only a visible element takes a time: `Element::SetTime` skips one whose `+0x34` bit 0, the bit
`SetVisible` writes, is clear, so a hidden element runs no actions. `SetTime` with `executeActions`
false moves every element without running any **(RE-verified; `mods/inventory-overhaul` steps the page
flip that way)**.

### What R shows

The HUD hears R itself: its terminal input listener, `0x70` into `CFCXMainHudUI`, sets the HUD's
tried-reload flag, a byte at `+0x264`, for the `reload` signal while `+0x80` is set (`Execute`, Steam
`0x10806170`, the write at `0x108061CB`). A reload starting sets it too: the reload state sends a
`CWeaponEventReload`, which `CFCXMainHudUI::OnEvent` (`0x1080CBE0`) answers with the same write
(`0x1080CDAE`), so a reload that starts without R also shows the HUD. On its next update every
group R shows reads the flag - the health bar (`0x10808220`), the syringes (`0x10808850`), the ammo
and the grenade groups - and the last of them, counted at `+0x26C` up to `+0x268`, clears it. The
health bar and the ammo and grenade groups top their countdowns up to `fadeOutDelay`, a float at
`+0x250` read from `CFCXMainHudUI`'s entry in `gamemodesconfig.xml`, and show until it runs out; the
ammo group only for a weapon with an ammo counter **(RE-verified: both writes, the health bar and the
syringes in the Steam build, the ammo and grenade groups and the reload state's event in the server
build; a mod's HUD icon shown from both writes, seen in game)**.

A plugin reaches the HUD through the engine's registry: the pointer at Steam `0x116454D0` holds an
object whose slot at `+0x08` the HUD's constructor (`0x1080DFF0`) fills with its second base,
`this + 0x74`, and its destructor (`0x1080DC50`) clears. Writing 1 to the tried-reload byte from there
brings up what R brings up, the HUD's own fade included **(RE-verified; seen in game, GOG v1.03)**.

### Sounds a layout plays

The `SoundEvent` action is handled by `CSoundMenuManager::OnActionSignal` (Steam `0x100BD220`)
wherever the area raising it is, the HUD's included: it reads `Sound Event Name`, a sound id written
as a string such as `0x004ebebc`, passes it to `ISoundSystem::ConvertSoundStringToSoundId`, and plays
it through the sound system with `Sound Event Type` **(RE-verified; seen played from the HUD)**.

`CSoundSystem::PlaySound` (vtable `+0x9C`) returns the playing sound's handle, which `OnActionSignal`
drops, so a sound a layout raises cannot be cut short. To cut one, set the area's time without its
actions and play the event from code with the same id and type: the handle then goes to `StopSound`
(`+0xA8`, with a fade-out in seconds), and `GetSoundLength` (`+0xC0`) takes the event id and returns
its length in seconds, 0.656 for `0x004ebebc` **(RE-verified; logged)**.

The notebook's page flip is one such layout: `common.mgb`'s area `#5B36589B`, at 30 frames a second.
Frames 0 to 16 cycle `notebook_flip_03`, `_02` and `_01` over the whole spread and sweep three
`notebook_flip_single` pages and a `page_blur` across it, faded out by frame 16. Frame 0 raises `SoundEvent` with
`0x004ebebc` (`soundbinary\004ebebc.spk`) and type 20, and frame 50 `Stop`s the area. The pause pages
instance it with `SyncTimingStrategy` over their notebook: turning forward at (−27, −24) scaled
(1, 1.0390625), and once mirrored at x 998 for the other way.

## Writing text and pictures from code

:::info[Verified via reverse engineering and in game]
Traced in the Steam `Dunia.dll` against the server build's symbols and used by
`mods/inventory-overhaul` on the GOG build, whose notebook page shows its text, pictures and crops
**(seen in game)**. Addresses are Steam.
:::

| Call | Address | Signature |
|---|---|---|
| `CMagmaFacade::SetLabel(Text*, const char*, const ndVec4&)` | `0x105358b0` | `__thiscall(facade, Text* text, const char* label, const ndVec4* rgba)`, `ret 0xC`; the facade is never read |
| `TextBase` string assignment it calls | `0x10535560` | `__thiscall(Text*, const std::wstring&)`, `ret 4` |
| `CMagmaFacade` singleton | `[0x11645c3c]` | |
| `CMagmaFacade::FindPackage(const std::string&)` | `0x105355b0` | `__thiscall(facade, const std::string*)` |
| `magma::Package::FindMaterial(Id)` | `0x10a992c0` | `__thiscall(package, u32 id)` → `Material*` |

`SetLabel` at that address is the narrow overload: it widens the string a byte at a time, so a wide
string handed to it shows its first character only **(seen in game)**. It assigns the string to the
`Text` widget, which is the element's `+0x14`, and re-measures the box, all in `0x10535560`, which a
wide string can be handed straight to: the engine's `std::wstring` is an allocator word, the text
inline until it outgrows 8 units, then its length at `+0x14` and capacity at `+0x18`, and a capacity
of 8 or more makes the second word a pointer to the text.

The colour is an aligned `ndVec4`, loaded with `movaps`; an unaligned one faults **(crashed)**.
Unless all four floats are zero, `SetLabel` writes it into the widget's current state
(`widget+0x8`, then `+0x10`) as bytes red, green, blue, alpha. On a text inside an instance that does
not tick, the keyframe's colour is back by the next frame, so a text that changes colour is better
authored once per colour and shown or hidden **(seen in game)**.

That byte order is the renderer's too: a colour in a package's XML is authored `AABBGGRR`, so a
`RectShape` filled `FFFF0000` draws blue, and ink written `FF2A6B2F` draws green **(seen in game)**.

An `Image` widget keeps its `Material*` at `+0x20` on PC (`+0x1c` in the server build):
`magma::LoadVisitor::ReadImage` (`0x10ae6d10`) stores the `MATERIALLINK` there, and the pause menu's
Buddies page (`SetBuddyDescription`, `0x108621e0`) writes a buddy's portrait there. So one image's
picture can be another's by copying that pointer: a list row takes a portrait from a hidden image of
the same package that way **(seen in game)**.

A `Text` authored with `WRAPPING="true"` wraps a string written at runtime over lines from the top of
its box **(seen in game)**.

A `Text` measures its own string: vtable slot 49, `ComputeSize(Rect2D<short>* box, State* state)`,
`__thiscall`, `ret 8`, widens the box's right edge (the second of left, right, top, bottom) to the
string's width and sets its bottom, in the text's own units with its `HEIGHT` and `TRACKING` applied; a
null state takes the widget's current one. Slot 50 measures a string it is given. The width is 0 while
the text's font family (`+0x58`) has no font (`+0x10`) **(RE-verified; seen in game: "Cattle Xing" is 114
units at `HEIGHT` 22)**.

An `ImageState`'s `OFFSET` and `TILING` crop the material: `magma::Image::RenderMaterial` draws
`u` from `region.x + OFFSET.x * region.w` to that plus `TILING.x * region.w`, and `v` the same way.
`TILING` below 1 shows part of a texture, so a shared material such as `common.mgb`'s `notebook` can
be drawn cut to one spread without a material of its own **(seen in game)**.

`hud.mgb` can use `common.mgb`'s materials, as it already does in 40 places, since common is loaded
with the HUD. A material of its own on a texture no package's `_depload.xml` lists, the shop's
`textures\guns\gun_icon_*.png`, also draws in game, so that list is not what loads a texture.

Magma draws every quad through `magma::Render` (`BeginQuad`, `SetVertex`, `SetColor`, `SetUV`,
`EndQuad`, blend and mask modes). On PC its implementation feeds `CSceneRenderer::Render2DView`'s
render pass, which runs after the world's composite, so an area drawn into a texture of its own has
to be caught there.

It can be caught at the Direct3D device **(seen in game)**. An area's elements reach the
device in their order in the package, each image binding its own texture, so the binds of an area's
first and last image bracket its draws. The Inventory Overhaul brackets its page with two clear
textures of a size no other texture has, and points render target 0 at a target of its own between
them; the rest of the HUD still reaches the screen. The texture is a frame late for the world, which
has already drawn.

The HUD's canvas page covers the whole screen, stretched to it rather than cropped: the widescreen
page, 1280 by 800 canvas units, fills a 1920 by 1080 screen, its 720 middle units falling on rows 54
to 1026 **(seen in game)**. Something laid over the whole page therefore covers the screen at any
aspect.

### Naming the keys bound to an action

`CMagmaTextUtil::ExpandInputString` (Steam `0x105EB830`, `cdecl(const std::wstring* text,
std::wstring* out, int flag)`, its callers passing 1) words each `{signal}` in `text` as the keys
bound to that action map signal. It takes the names from the string table's `Keyboard` and `Mouse`
sections and joins several with `Generic/OR`, as the tutorials' messages do ("press `{use}` to
interact"). `out` is the engine's own string, freed with its destructor (`0x10002890`). It gives
"Tab" for `toggle_notebook`, "R" for `flipside`, "X" for a new control's `drop_item` and "left mouse
button" for `startshooting` **(seen in game)**.

## Settings rows

Every options screen is a `CSettingsPage`, and its rows are not built widget by widget. Three calls
each produce a complete row — a label in the page's row `ListBox` plus a bound control — and they
are the whole vocabulary:

| Call | `Dunia.dll` | Control | Cell area |
|---|---|---|---|
| `CSettingsPage::AddBoolSetting` | `0x10cde0d0` | YES/NO spinner | `common #652FD37C` |
| `CSettingsPage::AddValueListSetting<unsigned>` | `0x1081d660` | `‹ value ›` spinner over N options | `common #652FD37C` |
| `CSettingsPage::AddSliderSetting` | `0x10cddff0` | draggable slider | `common #62EA6603` |

```c
CUISettingBase* AddBoolSetting      (page, const wchar_t* label, const char* labelListParam,
                                     const char* slotParam, const wchar_t* yes, const wchar_t* no,
                                     int enabled, void* handler);
CUISettingBase* AddValueListSetting (page, const wchar_t* label, const char* labelListParam,
                                     const char* slotParam, unsigned count,
                                     const wchar_t* const* itemLabels, const unsigned* itemValues,
                                     int enabled, void* handler);
CUISettingBase* AddSliderSetting    (page, const wchar_t* label, const char* labelListParam,
                                     const char* slotParam, int min, int max,
                                     int enabled, void* handler);
```

**The bool row and the dropdown are the same widget.** `#652FD37C` is a `ListBox` with
`BUTTONCOUNT="1"` — a one-item viewport that scrolls whatever was added to it. Two items is a
toggle, four is the Difficulty row. A layout that declares one kind of cell per row already supports
both.

**`labelListParam` and `slotParam` are `UserData` property names on the page's own area**, not
widget names: each is a `FullLink` the page resolves through `CUISettingBase::FetchMagmaElements`.
This is the [name contract](#the-name-contract-in-both-directions) in its most concrete form — the
layout publishes `SETTING_DIFFICULTY`, the code asks for it by that string.

**Every stock call site passes `handler = 0`.** A settings row is driven by the `CUISettingBase`
attached to it and by widget events, not by a menu-item handler. The setting caches its value and
exposes it through vtable slots 13 and 14 (`+0x34` `SetValue`, `+0x38` `GetValue`), both taking and
returning a *pointer* to the value — one byte for the bool variant, four for the others. The slider
stores an `int` and converts to float inside `magma::Slider::SetValue`.

Field layout differs by variant, which matters if you inspect a setting to check its slot resolved:
a `CValueListSetting` puts its element at `+0x48` and its widget at `+0x44` (plus the value array at
`+0x4c`/`+0x50`), while `CSliderSetting::FetchMagmaElements` (`0x10cde3c0`) uses `+0x4c` and `+0x48`.
An unresolved `slotParam` is silent: the item-adds are guarded on the widget being non-null, so the
row appears with no control rather than failing.

### Text entry is an authored element, not a dialog

**`CGameMessageBoxEditBox` is not a text prompt.** Raised live, it produces the "you have unsaved
changes" confirmation, not something a player can type into. The message-box family is for
confirmations.

The game takes text in a far simpler way, and the stock **Options → Network** page is the
reference: it authors bare **`EditBox` elements directly on the page area**, six of them, at the row
positions immediately below its four spinner rows. Each is a top-level element of type `EditBox`
carrying:

- a `FIELDLINK` and a `CURSORLINK` into `common.mgb` (the field backing and the caret),
- its own `ActionExecuterEditbox` raising an action on the `enter` trigger,
- a `FOCUSABLE`, so the player can reach and type into it.

Two consequences for a mod. First, no modal and no new engine call are needed — text entry is
authoring. Second, those elements are **not** reachable through the page's `SETTING_*` links: the
stock page resolves them through the XML element factory, which is why their name hashes appear
nowhere in `Dunia.dll`. A layout you own can do better by giving each one a `FullLink` property like
any other slot — but every `FullLink` in the shipped corpus is a 5-id chain *through an
instanced area* (package, page, element, area, widget); a 3-id chain naming a direct element is
unattested. The safe shape is therefore a small local area holding the `EditBox`, instanced once per
row, exactly like the value and slider cells.

### Modal dialogs

The game carries a family of modal boxes and **all of their layouts live in `common.mgb`**, which is
loaded whenever a menu is up. So any screen — including a mod's own — can raise one with no layout of
its own. (Verified by probing each page name's CRC32 against every shipped menu package:
`MESSAGEBOX_EDIT_BOX` (`0xA98A4F3F`), `MESSAGEBOXLIST`, `MESSAGEBOX` and `MESSAGEBOX_SINGLEBTN`
appear in `common.mgb` and nowhere else.)

`CGameMessageBoxHelper`'s constructor (`0x1004cc10`) registers one factory per box type —
`CGameMessageBox`, `CGameMessageBoxList`, `CGameMessageBoxListSingleButton`,
`CGameMessageBoxEditBox`, its password variant, and one more. Raising one is four steps:

1. **Build a `CGameMessageBoxParam`** on the stack with `0x1004d9b0`
   (`ctor(const wstring& title, const wstring& text, int flags)`; `0x11` is the stock two-button
   shape). Its destructor is `0x1003d5e0`.
2. **Choose the class** by overwriting the registration handle at `param+0x10`, which the
   constructor defaults to the plain box.
3. **Caption the buttons** with `0x1004d890` (`SetButtonCaption(int buttonBit, const wstring&)`);
   the stock caller uses bit `0x01` and bit `0x10`.
4. **Show it** with `CGameMessageBoxHelper::Show` (`0x1004cd50`,
   `__thiscall(T** out, Listener*, const Param&)` on the singleton at `*(void**)0x10fded3c`).

The **listener** is where the answer comes back, and its contract is small enough to read off the
one call site that uses it (`0x1004c6a7`): `this` is the listener, and the engine calls
**slot `+0x04` with exactly one argument, the page**. The word at `listener+0x04` is not a virtual
at all — the adapter constructor (`0x1004c2b0`) writes the box's token into it, so a listener is
`{ vptr; token; }`.

`0x10ab2900` narrows a `wstring` into a `std::string` (truncating each unit to a byte, `0x7f` above
`0xFF`), and `CFCXCustomMapService::DisplayDeleteMessageBox` (`0x107b5810`) is the complete worked
example.

### The page owns its rows by button id

`CListMenuPage::AddButton` returns an **int**, and `CSettingsPage` keeps a
`std::map<int, CUISettingBase*>` at `page+0x190` mapping that id to the setting. A derived page then
stores the ids of the rows it cares about in its own members and looks them up later.

That last step is where reusing a shipped page class for a mod's own screen goes wrong.
`CFCXOptionGamePage` holds ten such ids at `+0x1d8 … +0x1fc`, and two functions walk them —
`0x1081f800` (options → settings) and `0x1081fd10` (settings → options). Both do:

```c
setting = m_settings[id];                       // operator[] inserts a null for a missing key
if (setting && !IsKindOf(setting, ExpectedType))
    setting = NULL;                             // the guard nulls it…
value = (*(setting->vtable + 0x38))(setting);   // …and the call dereferences it anyway
```

On the page they were written for the ids always resolve to a setting of the expected type, so the
shipped bug never fires. Replace that page's rows with your own and it fires immediately: the new
rows are handed the same button ids back with the wrong types. Clearing the ids does not help —
`operator[]` inserts a null and the same dereference follows.

### Reusing a concrete page class safely

The fix generalises past this one class, but only if you find *all* of the walkers. Scanning the
class's translation unit for instructions that form the address of anything in the id block turns up
24 of them, in five functions, and each is reachable through exactly one vtable slot:

| Slot | Reaches | What it is |
|---|---|---|
| `+0x08` | `RefreshOptionList` | `Display` — `RefreshOptionList(); this+0x200 = 0; CFCXBaseOptionPage::Display();` |
| `+0x10` | `FUN_1081f4f0` | `Update(float)` — base tick, then a switch on `this+0x200` |
| `+0x4c` | `FUN_1081f6c0` | `OnSettingChanged(Action*)` — see below |
| `+0x50` | `ApplyOptionsFromSettings` | apply |
| `+0x54` | `UpdateSettingsFromOptions` | refresh |

So a mod can construct the real class — which is what correctly initialises the settings map, the
embedded strings and the secondary vptrs — and then point the object at a **private copy of its
vtable** with those five slots replaced. Replacing only some of them is not a partial fix, it is a
delayed crash: with three of the five replaced, the other two surface as an access violation the
first time a player changes a value.

`+0x4c` is worth calling out, because it is the hook such a page actually wants.
`CSettingsPage::OnActionSignal` (`0x10cdde80`) offers each incoming action to every setting it owns,
and when one **consumes** it — which is how a row's value changes at all — it calls this slot through
the primary vtable. The setting has already updated itself by then, so this is a clean "a value just
changed" notification.

Two other pieces of `CFCXBaseOptionPage` state matter to a page that does its own persistence. The
byte at `page+0x1B8` is the "unsaved changes" flag: `SetDirty` (`0x1087eb50`) raises it,
`ApplyIfDirty` (`0x1087eb10`) calls `+0x50` and clears it, and the Back path reads it to decide
whether to warn. A page that writes its changes immediately should clear it rather than answer the
prompt. And `this+0x200` is a small state machine whose *only* reader is the `Update` slot, so
neutralising that slot makes it inert no matter what writes it.

Nothing is patched, so the stock screen that shares the class is unaffected *by construction* rather
than by a `this`-comparison inside a global hook, and the option ids simply stay at the `-1` the
constructor left them at, because only `RefreshOptionList` ever fills them. Hand-rolling a page class
from scratch instead does not work: `CFCXBaseOptionPage` is abstract, and constructing it works right up until the input path calls one of its pure virtuals and the
process dies with R6025.

Get the vtable's size right — it is 26 slots for `CFCXOptionGamePage`, and the bytes after it are
string data, not a 27th entry.

## There is no Lua in the menus

Far Cry 2 does embed Lua — see [the Lua API surface](../engine-internals/lua-api-surface.md) and
[Domino scripts](../engine-internals/domino-scripts.md) — but that surface is mission and gameplay
scripting. It exposes **no UI construction, no widget access and no menu control**; the only
menu-adjacent entries in the whole binding table are game-state toggles like `SetCinematicUIMode`
and `SetShowRescueBuddyInMenu`. Menu logic is compiled C++ with no scripting layer, which is why
adding behaviour means a native plugin rather than a script.

## What is genuinely data-driven

The part you can use with no code at all:

- **Timelines.** Keyframes plus `Stop`/`Continue`/`GotoFrameIndex`/`GotoKeyframe` are a real state
  machine — fades, reveals, page-flip animations and button states all run with no native
  involvement.
- **Show/hide and focus, via the five `*Nomad` actions.** `ShowElementNomad`, `HideElementNomad`,
  `SetFocusNomad`, `SetFocusListNomad` and `ShowSelectionListNomad` are executed by the dispatcher
  itself and never reach game code — a `.mgb` can toggle visibility and move focus anywhere in the
  loaded tree with no C++ behind it. This is the largest data-only capability on the list and the
  corpus already uses all five.
- **List row duplication.** A `ListBox` clones its template area per item; you author one row.
- **Widget-to-widget links.** `SLIDERLINK`, and the `ListBox`/`Slider`/`EditBox` sub-links.
- **`PushPage` / `PopPage`.** Registered, unexplored.
- **Localised text.** OASIS keys in a `Text` resolve at draw time.
- **The [`.mgb.desc` sidecar](./desc-sidecar.md).** The one declarative configuration layer — nav-bar
  prompts, HUD prompt element paths, controller layouts — keyed by page name.

## The practical shape of a UI mod

1. **Reskinning and re-layout** of an existing screen needs nothing but a `.mgb` edit: the names stay
   the same, so the code keeps finding its widgets.
2. **New animation and visual state** likewise — it is all timeline.
3. **New screens** need a native plugin, because a page is bound by a C++ page object calling
   `Init()`, and rows are built by native `AddButton`/`AddBoolSetting` calls. FCSE is the worked
   example: ship a layout declaring 20 `FCSE_SLOT_nn` widgets, then call against those names.
4. **New behaviour** always means code. There is no data-only path to a new action.

The shape that native plugin must take:

| You want to… | Do this |
|---|---|
| Get your layout's names resolvable | `magma::Engine::LoadPackage`, which publishes the package's `GenericObjectTable` to `GenericObjectServer` |
| Reach a widget | `CMagmaFacade::GetGenericObjectWidget<T>(name)`, or `FindElement` + the `Element+0x14` type-check |
| React to a click | Implement `IMagmaActionListener`, register it, and gate yourself with `IsActionListenerEnabled()` |
| React to focus/keys on one widget | Push a `CEventHandlerNomadUI` |
| React to your screen opening/closing | Push a `CPageHandlerNomadUI` and use `OnEnter`/`OnExit`/`OnOverlapped` |
| Read an action's arguments | `magma::UserData` typed getters on the `Action*` |
| Put text/values on screen | `CMagmaFacade::SetLabel`, `SetMaterial`, `SetVisible`, `ListBox::AddItem` |
| Show a variable number of things | A `ListBox`, or `AreaInstance` stamping, or pre-authored hidden slots — never `Area::AppendElement` |
| Draw something Magma cannot | `CreateTexture` into a `Material`, or push a `DrawHandler` |
