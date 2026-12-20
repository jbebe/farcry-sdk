#include "engine/bullet_impacts.h"

#include "dunia/entity.h"
#include "dunia/game.h"
#include "dunia/inventory.h"
#include "dunia/memory.h"
#include "dunia/ray.h"
#include "engine/player.h"
#include "fcse_api.h"

#include <atomic>
#include <cstdint>
#include <mutex>

namespace {
    using DevTools::BulletImpacts::Impact;
    namespace CWeaponFireBulletProperties = Dunia::CWeaponFireBulletProperties;

    constexpr size_t kRingSize = 512;

    CWeaponFireBulletProperties::SpawnBulletPuffFn g_originalSpawnBulletPuff = nullptr;

    std::atomic<bool> g_recording{false};
    std::mutex g_mutex;
    // The newest impact is at g_next - 1, and the ring holds g_count of them.
    Impact g_ring[kRingSize];
    size_t g_next = 0;
    size_t g_count = 0;

    void __fastcall SpawnBulletPuffDetour(uint8_t* properties, void* unused, void* const* shooter,
                                          const uint8_t* hit, char flag) {
        g_originalSpawnBulletPuff(properties, unused, shooter, hit, flag);
        if (!g_recording.load(std::memory_order_relaxed) || hit == nullptr) {
            return;
        }
        const void* shooterEntity = shooter != nullptr ? Dunia::CEntityProxy::EntityOf(*shooter) : nullptr;
        const bool byPlayer = shooterEntity != nullptr && shooterEntity == DevTools::Player::Entity();
        const auto& point = Dunia::Field<const Dunia::Vec3>(hit, Dunia::SPhysRayHit::kPoint);
        const std::lock_guard lock(g_mutex);
        g_ring[g_next] = {{point.x, point.y, point.z}, byPlayer, Dunia::CTimer::Seconds()};
        g_next = (g_next + 1) % kRingSize;
        g_count = g_count < kRingSize ? g_count + 1 : kRingSize;
    }
}

namespace DevTools::BulletImpacts {

void Record(bool on) {
    g_recording.store(on, std::memory_order_relaxed);
    if (!on) {
        const std::lock_guard lock(g_mutex);
        g_next = 0;
        g_count = 0;
    }
}

void Snapshot(std::vector<Impact>& out) {
    out.clear();
    const double now = Dunia::CTimer::Seconds();
    const std::lock_guard lock(g_mutex);
    for (size_t i = 0; i < g_count; ++i) {
        const Impact& impact = g_ring[(g_next + kRingSize - 1 - i) % kRingSize];
        // A clock behind the impact is a new game's, which restarted it.
        if (now >= impact.at && now - impact.at < kLifetime) {
            out.push_back(impact);
        }
    }
}

void Install() {
    if (!CWeaponFireBulletProperties::SpawnBulletPuff ||
        !FCSE::ApiPointer()->Hook(reinterpret_cast<void*>(CWeaponFireBulletProperties::SpawnBulletPuff.address()),
                                  reinterpret_cast<void*>(&SpawnBulletPuffDetour),
                                  reinterpret_cast<void**>(&g_originalSpawnBulletPuff))) {
        FCSE::ApiPointer()->Log("bullet impacts: the bullets' hits were not found in this build");
    }
}

}
