// Bullet impacts: a dot in the world at every bullet hit, red for the player's and blue for anyone
// else's, for a few seconds. Off by default; it changes nothing in play, but it covers the screen.
#include "engine/bullet_impacts.h"
#include "engine/world_draw.h"

#include <cstdint>

namespace {
    using DevTools::BulletImpacts::Impact;
    using DevTools::WorldDraw::Dot;
    using DevTools::WorldDraw::Frame;

    constexpr float kDotPixels = 7.0f;
    // Colours as D3DCOLOR, alpha first.
    constexpr uint32_t kPlayerColour = 0xFFFF0000;
    constexpr uint32_t kOtherColour = 0xFF0000FF;

    bool g_enabled = false;
    std::vector<Impact> g_impacts;

    void Fill(Frame& out) {
        DevTools::BulletImpacts::Snapshot(g_impacts);
        for (const Impact& impact : g_impacts) {
            out.dots.push_back({impact.id, impact.point[0], impact.point[1], impact.point[2], kDotPixels,
                                impact.byPlayer ? kPlayerColour : kOtherColour});
        }
    }
}

int GetBulletImpacts() { return g_enabled ? 1 : 0; }

void SetBulletImpacts(int value) {
    const bool enabled = value != 0;
    if (enabled == g_enabled) {
        return;
    }
    g_enabled = enabled;
    DevTools::BulletImpacts::Record(enabled);
    DevTools::WorldDraw::SetFill(&Fill, enabled);
}
