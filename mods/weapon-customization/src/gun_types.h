// The gun types the mod knows: the fire modes each has, the model parts it manages and the sights it
// takes.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace WeaponCustomization::GunTypes {

// What decides whether a managed part is drawn on the player's guns.
enum class Shown : uint8_t {
    Never,
    Always,
    WithSuppressor,
    WithSight,
    // Drawn with the irons or the holographic sight, hidden under a scope.
    WithoutScope,
    WithLaser,
    // Hidden unless the sight is in use; then the engine's own show and hide of it stands.
    EngineWithSight,
};

// What a managed part is where the mod does not decide: hidden, drawn, or left to the engine.
constexpr int kHidden = 0;
constexpr int kShown = 1;
constexpr int kEngine = -1;

// The sight a gun is aimed through: its iron sights, the holographic sight, the AR-16's scope fitted
// to a gun that has none, or the scope the gun has of its own.
enum class Sight : uint8_t {
    Irons,
    Holo,
    Ar16Scope,
    OwnScope,
};

// The arms dealer sells each accessory once for each bloc's guns.
enum class Bloc : uint8_t {
    Nato,
    Soviet,
};

// Whether `sight` is a magnifying scope.
constexpr bool IsScope(Sight sight) {
    return sight == Sight::Ar16Scope || sight == Sight::OwnScope;
}

// A model part of a gun's mesh that the mod shows or hides, by the hash of its nearest detail's name
// (<PART>_LOD0), which no stock part shares. Off the player's guns it is drawn as `elsewhere` says
// (kEngine: the engine's call); on them `shownOnPlayers` says, `sight` showing a `WithSight` part.
struct ManagedPart {
    const char* name;
    uint32_t hash;
    int elsewhere;
    Shown shownOnPlayers;
    Sight sight;
};

// How a gun fires, which says what a suppressed shot sounds like.
enum class Shot : uint8_t {
    Automatic,
    Single,
};

// A gun type, and its archetype's variants (such as AK47_gold). `bursts` are the rounds a pull fires
// in each fire mode, the gun's own first: 0 automatic. `sights` are in the order key 3 steps through
// them, `stockSight` the one a new or unsaved setup has (the gun's own, but for the M1903's irons);
// `fovDonor` is the archetype whose iron-sight field of view the irons and the holographic sight are
// aimed with, null for the gun's own. `bloc` says which of the arms dealer's accessories fit it. `raiseDonor`
// is the archetype of an iron-sight rifle whose raise time the irons come up in, for a gun whose own is a
// scope's; null for the gun's own.
struct GunType {
    static constexpr size_t kMostParts = 6;
    static constexpr size_t kMostSights = 3;

    const char* archetype;
    int modes;
    std::array<int, 2> bursts;
    std::array<ManagedPart, kMostParts> parts;
    size_t partCount;
    Shot shot;
    std::array<Sight, kMostSights> sights;
    size_t sightCount;
    size_t stockSight;
    const char* fovDonor;
    Bloc bloc = Bloc::Nato;
    const char* raiseDonor = nullptr;
};

// How many gun types there are, the index of `type` among them and the type at `index`.
inline constexpr size_t kTypeCount = 16;
size_t Index(const GunType& type);
const GunType& At(size_t index);

// Whether `type` takes a suppressor or a laser: it has the SUPPRESSOR or the LASER part.
bool TakesSuppressor(const GunType& type);
bool TakesLaser(const GunType& type);

// The type of the weapon made from the archetype `name`, or null.
const GunType* TypeOf(const char* name);

// The managed part named by `hash` on any type, or null for a hash that is not one: its default is
// the same on every gun.
const ManagedPart* Managed(uint32_t hash);

// The part of `type` named by `hash`, or null.
const ManagedPart* PartOf(const GunType& type, uint32_t hash);

}
