// A pawn's inventory as the engine keeps it (SInventoryViewPawnImpl): its weapon items, the
// guns among them, and the calls that draw, drop, make and take away guns.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace InventoryOverhaul::Inventory {

// A weapon in an inventory: the inventory item and the CWeapon it holds.
struct Weapon {
    void* item;
    void* weapon;
};

// The weapon classes, in the order of a weapon's selCategory.
enum Class { kMachete, kPrimary, kSecondary, kSpecial };

// False when an address is missing on this build or a hook was refused; nothing below may be
// called then. Hooks once however often it is called.
bool Install();

// A CPawn's CInventoryViewPawn, and the inventory behind one.
void* ViewOf(const void* pawn);
void* OfView(const void* view);
// Whether an inventory is the local player's.
bool IsPlayers(const void* inventory);
// The local player's entity, or null when there is none.
void* PlayerEntity();
// The entity a component, such as a weapon or a pawn, belongs to.
void* Entity(const void* component);
// Whether an entity is drawn, and CEntity::SetIsVisible.
bool Visible(void* entity);
void SetVisible(void* entity, bool visible);
// The player entity's component of the class `type`, or null.
void* PlayerComponent(const uint32_t* type);

// An entity's component by class id, or null.
const void* Component(void* entity, const uint32_t* type);
// The local player's CPawn and inventory, or null when there is none.
void* PlayerPawn();
void* PlayerInventory();
// How many items an inventory holds.
size_t Count(const void* inventory);

// Every weapon, the machete too, in the inventory's order; Guns leaves the machete out.
std::vector<Weapon> Weapons(const void* inventory);
std::vector<Weapon> Guns(const void* inventory);
bool Is(void* weapon, Class weaponClass);
bool IsGun(void* weapon);
const uint32_t* Category(void* weapon);
// The archetype the weapon was made from, such as "weapons.Primary.AK47".
const char* Name(void* weapon);
// How worn a gun is, as the engine counts it: down from its MaxReliability, which a gun is made with
// at kNewReliability.
constexpr float kNewReliability = 1000.0f;
float Reliability(void* weapon);
void SetReliability(void* weapon, float reliability);
// Reliability as a share of the gun's own MaxReliability: 1 new, 0 worn out.
float Health(void* weapon);
// The rounds in a gun's magazine: for the gun in hand its own, for a holstered one those it will
// load when next drawn. SetLoaded sets the latter.
int Loaded(const void* inventory, void* weapon);
void SetLoaded(void* weapon, int rounds);
// The rounds of a gun's ammo the pawn carries outside every magazine, by its CInventoryViewPawn.
int SpareRounds(const void* view, void* weapon);
// The rounds of the ammo type named `ammo` the pawn carries, such as "syringe".
int Ammo(const void* view, const char* ammo);
// The uses left of the throwable of `category`, "grenade" or "molotov", or 0 without one.
int Throwables(const void* view, const char* category);
// The pawn's gadget of a category, such as Crc32("map"), by its CInventoryViewPawn, or null.
void* Gadget(const void* view, uint32_t category);
// Makes a gadget of `archetype` and adds it, or adds `uses` to the one of that archetype carried.
// Null when none was made.
void* AddGadget(void* inventory, const char* archetype, int uses);
// The malaria pills the player carries, or -1 when there is no player.
int Pills();
// The player's reputation and malaria levels, 0 to 5, or -1 when there is no player.
int Reputation();
int Sickness();
// The diamonds in the player's wallet, or -1 when there is no player.
int Diamonds();
// Whether the player has bought the shop item `name`, as the shop names it: "ak47 repair manual",
// "assault webbing", "medium first aid manual".
bool IsBought(const std::string& name);

// An item's id, by which the engine selects, draws and saves it.
uint32_t& Id(void* item);
bool IsInHand(const void* inventory, void* item);
// The id of the weapon in hand, else of the one last in hand.
uint32_t Current(const void* inventory);
// Whether the pawn may not change weapons now.
bool Locked(const void* inventory);
// Whether the gun in hand is out, rather than being drawn or put away.
bool Drawn(const void* inventory);
// Whether nothing is in hand, as after the gun in hand was dropped.
bool HandEmpty(const void* inventory);
// Draws `gun` at once, as a pickup does, rather than switching to it; nothing while the inventory is
// locked.
void SelectAtOnce(void* inventory, const Weapon& gun);
// Makes the gun whose item has `id` the one being drawn.
void Equip(void* inventory, uint32_t id);
// Drops a gun at the pawn's feet, or with Remove takes it away and leaves nothing behind.
void Drop(void* inventory, void* weapon);
void Remove(void* inventory, void* weapon);
// Makes a new gun of `archetype` and adds it, even when one of that model is carried. False when
// none was made.
bool AddByName(void* inventory, const char* archetype);

}
