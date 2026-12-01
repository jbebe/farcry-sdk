// The real vehicles the game's cars depict, told apart by their archetypes' iAnimVehicleType.
#include "real_vehicle.h"

#include "engine/entity.h"
#include "engine/parts.h"
#include "engine/vehicle.h"
#include "engine/vehicle_sound.h"

#include "fcse_api.h"

#include <atomic>

namespace {
    using VehicleOverhaul::RealVehicle::kAtTheAxles;
    using VehicleOverhaul::RealVehicle::Spec;
    using VehicleOverhaul::RealVehicle::Start;

    // The layer's own bank of gear-change clunks, recorded on the Datsun. Set here rather than in the
    // archetypes' sndGearShift fields, which would also clunk every AI car on its made-up gear changes.
    constexpr uint32_t kShiftClunks = 0x00FD0000;

    // A solid axle's springs apart over its wheels apart, the springs under the chassis rails; estimated, not
    // measured. The Rover's leaf springs about 0.8 m apart on a 1.31 m track, the ZIL's about 0.87 m, a usual truck
    // frame, on 1.8 m, and the Unimog's coil springs about 0.8 m on 1.6 m.
    constexpr float kRoverSprings = 0.6f;
    constexpr float kZilSprings = 0.5f;
    constexpr float kUnimogSprings = 0.5f;

    // Each as the user tuned it in game (2026-10-18). The Rover's top speed puts its limiter at 90 km/h on its 0.42 m
    // wheels (2026-11-12).
    constexpr Start kRoverTuning[] = {
        {"Engine power", 0.9f},      {"Top speed", 2.0f},           {"Downshift time", 0.5f},
        {"Steering lock", 1.3f},     {"Steering at speed", 1.0f},   {"Inertia", 2.0f},
        {"Springs", 1.0f},           {"Travel", 0.8f},              {"Compression damping", 0.5f},
        {"Rebound damping", 0.5f}};
    constexpr Start kBuggyTuning[] = {
        {"Engine power", 0.9f},      {"Top speed", 2.5f},           {"Shift time", 0.5f},
        {"Downshift time", 0.3f},    {"Steering lock", 0.9f},       {"Steering at speed", 1.0f},
        {"Tyre grip", 0.5f},         {"Inertia", 1.4f}};
    constexpr Start kWranglerTuning[] = {
        {"Engine power", 1.4f},      {"Shift time", 0.5f},          {"Downshift time", 0.3f},
        {"Brake torque", 0.35f},     {"Steering lock", 1.35f},      {"Steering at speed", 0.7f},
        {"Tyre grip", 0.7f},         {"Inertia", 2.0f},             {"Springs", 0.55f},
        {"Travel", 1.2f},            {"Compression damping", 0.5f}, {"Rebound damping", 0.5f}};
    constexpr Start kQuadTuning[] = {
        {"Engine power", 0.6f},      {"Top speed", 1.7f},           {"Shift time", 0.3f},
        {"Downshift time", 0.2f},    {"Steering lock", 1.1f},       {"Steering at speed", 1.2f},
        {"Tyre grip", 0.35f},        {"Rolling resistance", 0.3f},  {"Inertia", 1.3f},
        {"Travel", 1.7f},            {"Rebound damping", 0.6f}};
    constexpr Start kDatsunTuning[] = {
        {"Engine power", 0.8f},      {"Shift time", 0.5f},        {"Downshift time", 0.5f},
        {"Steering at speed", 0.7f}, {"Tyre grip", 0.4f},         {"Rolling resistance", 0.0f},
        {"Inertia", 1.02f},          {"Springs", 0.55f},          {"Compression damping", 0.48f},
        {"Rebound damping", 0.4f}};
    // Worked out from a real empty ZIL-130 (2026-10-12): 90 km/h through its own gearbox, leaf springs at 2 Hz on
    // about 15 cm of travel; then tuned by the user in game (2026-10-18).
    constexpr Start kZilTuning[] = {
        {"Top speed", 1.55f},        {"Downshift time", 0.3f},     {"Brake torque", 0.75f},
        {"Steering lock", 1.2f},     {"Steering at speed", 0.85f}, {"Tyre grip", 0.6f},
        {"Rolling resistance", 0.2f}, {"Inertia", 3.6f},           {"Springs", 0.8f},
        {"Travel", 1.5f},            {"Compression damping", 0.65f}, {"Rebound damping", 0.55f}};

    // Worked out from a real Unimog 406 (2026-10-12), its top speed the real 71 km/h; then tuned by the user in game
    // (2026-10-19).
    constexpr Start kUnimogTuning[] = {
        {"Engine power", 1.2f},      {"Top speed", 1.65f},         {"Downshift time", 0.5f},
        {"Brake torque", 0.45f},     {"Steering lock", 1.2f},      {"Steering at speed", 1.0f},
        {"Tyre grip", 0.45f},        {"Rolling resistance", 0.2f}, {"Inertia", 3.0f},
        {"Springs", 0.9f},           {"Travel", 1.5f},             {"Compression damping", 1.0f},
        {"Rebound damping", 0.8f}};

    // An automatic, its shift times 0.
    constexpr Start kLibertyTuning[] = {
        {"Engine power", 1.4f},      {"Shift time", 0.0f},          {"Downshift time", 0.0f},
        {"Brake torque", 0.4f},      {"Steering lock", 1.3f},       {"Tyre grip", 0.35f},
        {"Inertia", 1.8f},           {"Springs", 0.5f},             {"Travel", 1.2f},
        {"Compression damping", 0.5f}, {"Rebound damping", 0.4f}};

    // 2,120 of its 4,300 kg, empty.
    constexpr float kZilFrontWeight = 0.49f;
    constexpr float kZilGears[] = {7.45f, 4.10f, 2.29f, 1.47f, 1.00f};

    constexpr Spec kVehicles[] = {
        // Its four's low idle and its start take's catch, from the takes, and a redline of 4,000, where an old 2.25 makes
        // its power: the engine is spared revs past it (2026-10-17). It tips at 1.1 g as the big truck and the Unimog
        // do: at 0.9 it rocked heavily on its soft solid axles, whatever the damping (2026-10-18).
        {"Land Rover Series III", 1, 1.1f, 525.0f, 4000.0f, 0, 0.8f, {kRoverSprings, kRoverSprings},
         kRoverTuning},
        // 54% on the front axle, a small front-engined car's; the game's put it so far forward that the rear hopped
        // about (2026-10-12).
        {"Datsun 1200", 10, 1.30f, 750.0f, 6500.0f, kShiftClunks, 0.816f, {}, kDatsunTuning, 0.54f},
        // Its four's idle and top, and its start take's catch, from the takes (2026-10-17).
        {"Buggy", 3, kAtTheAxles, 950.0f, 4800.0f, 0, 0.5f, {}, kBuggyTuning},
        // Its takes are a 2013 Volvo V70's five-cylinder diesel: its idle, its start take's catch and its cut-off
        // (2026-10-18). 57% on the front axle, a front-engined SUV's, where the game's put 63%.
        {"Jeep Liberty", 6, 1.07f, 690.0f, 4800.0f, 0, 0.9f, {}, kLibertyTuning, 0.57f},
        // Its takes are a 1999 Ram 2500's 5.9 Cummins six: its idle and start take's catch, and the diesel's governed
        // top (2026-10-18). 55% on the front axle, a front-engined Wrangler's: the game's left 59% on the rear, and the
        // car unstable.
        {"Jeep Wrangler", 9, 1.20f, 750.0f, 3000.0f, 0, 0.6f, {}, kWranglerTuning, 0.55f},
        // Its four-stroke's idle and top, and its start take's catch, from the takes (2026-10-17).
        {"Quad", 5, 1.00f, 1580.0f, 9300.0f, 0, 0.5f, {}, kQuadTuning},
        // An OM 352 diesel's idle and governed top, and its start take's catch, estimated from its loudness. It tips at
        // 1.3 g: at 1.1, the big truck's, it rocked onto its wheels on its soft solid axles (2026-10-19). The game's 60%
        // on the front axle is a Unimog's.
        {"Unimog", 12, 1.3f, 600.0f, 2800.0f, kShiftClunks, 0.4f, {kUnimogSprings, kUnimogSprings},
         kUnimogTuning},
        // Above the real truck's 0.85, at which it rolled over in left-right turns (2026-10-12).
        {"ZIL-130", 8, 1.1f, 560.0f, 3200.0f, kShiftClunks, 0.7f, {kZilSprings, kZilSprings}, kZilTuning,
         kZilFrontWeight, kZilGears, 1300.0f},
    };

    using VehicleOverhaul::Wheeled::Car;

    // A vehicle entity seen lately, on the game thread: its kind from its sound's CVehicle, its car from
    // its parts, each seen every frame, and the frame it was last seen in.
    struct Seen {
        void* entity;
        int animType = -1;
        const Spec* spec;
        Car car;
        uint32_t frame;
    };
    // A car and the vehicle it depicts, for any thread, once both halves of a Seen are known.
    struct Paired {
        Car car;
        const Spec* spec;
    };
    constexpr size_t kMaxSeen = VehicleOverhaul::Wheeled::kMaxCars;
    Seen g_seen[kMaxSeen]{};
    std::atomic<Paired> g_paired[kMaxSeen]{};
    uint32_t g_frame = 0;

    const Spec* OfType(int animType) {
        for (const Spec& spec : kVehicles) {
            if (spec.animType == animType) {
                return &spec;
            }
        }
        FCSE::Logf("vehicles: a car of iAnimVehicleType %d is not one the overhaul knows", animType);
        return nullptr;
    }

    // The slot of `entity`, or the one seen longest ago given over to it.
    size_t SlotOf(void* entity) {
        size_t oldest = 0;
        for (size_t i = 0; i < kMaxSeen; ++i) {
            if (g_seen[i].entity == entity) {
                return i;
            }
            if (g_seen[i].frame < g_seen[oldest].frame) {
                oldest = i;
            }
        }
        g_paired[oldest] = Paired{};
        g_seen[oldest] = {entity};
        return oldest;
    }

    void Publish(size_t slot) {
        Seen& seen = g_seen[slot];
        seen.frame = ++g_frame;
        if (seen.car != nullptr && seen.animType >= 0) {
            g_paired[slot] = Paired{seen.car, seen.spec};
        }
    }

    void FromSound(uint8_t* sound, bool) {
        void* vehicle = VehicleOverhaul::VehicleSound::Vehicle(sound);
        void* entity = VehicleOverhaul::Entity::Of(vehicle);
        if (entity == nullptr) {
            return;
        }
        const size_t slot = SlotOf(entity);
        const int animType = VehicleOverhaul::Vehicle::AnimType(vehicle);
        if (animType != g_seen[slot].animType) {
            g_seen[slot].animType = animType;
            g_seen[slot].spec = OfType(animType);
        }
        Publish(slot);
    }

    void FromParts(void* component) {
        void* entity = VehicleOverhaul::Entity::Of(component);
        if (entity == nullptr) {
            return;
        }
        const size_t slot = SlotOf(entity);
        g_seen[slot].car = VehicleOverhaul::Parts::Car(component);
        Publish(slot);
    }
}

namespace VehicleOverhaul::RealVehicle {

bool Install() { return VehicleSound::BeforeUpdate(&FromSound) && Parts::Subscribe(&FromParts); }

bool Named(Wheeled::Car car, const Spec*& real) {
    for (const std::atomic<Paired>& entry : g_paired) {
        const Paired paired = entry;
        if (paired.car == car) {
            real = paired.spec;
            return true;
        }
    }
    return false;
}

void Forget(Wheeled::Car car) {
    for (std::atomic<Paired>& entry : g_paired) {
        const Paired paired = entry;
        if (paired.car == car) {
            entry = Paired{};
        }
    }
}

std::span<const Spec> All() { return kVehicles; }

}
