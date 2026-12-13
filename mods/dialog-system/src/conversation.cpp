// Conversation mode. The Domino nodes keep themselves in the Lua table DS_Pending under an id and
// pass the id here; a callback is a chunk that calls the box's handler through that table.
#include "conversation.h"

#include "choices.h"
#include "dunia/entity.h"
#include "engine/banks.h"
#include "engine/lua.h"
#include "engine/magma.h"
#include "engine/signals.h"
#include "engine/strings.h"
#include "engine/world.h"
#include "fcse_api.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace DialogSystem::Conversation {

namespace {
    constexpr uint32_t kLook = FCSE::Crc32("ds_look");
    constexpr uint32_t kWheel = FCSE::Crc32("ds_wheel");
    constexpr uint32_t kPick = FCSE::Crc32("ds_pick");
    // The string table's section the rows' keys are in.
    constexpr const char* kRowSection = "DialogSystem";

    // Eye height of a standing player and head height of a standing NPC, above their origins.
    constexpr float kEyeHeight = 1.62f;
    constexpr float kHeadHeight = 1.6f;
    // How much of the way to the NPC the view turns each frame at 60 frames a second.
    constexpr float kTurnRate = 0.15f;
    // How far the mouse moves, in the look signal's units, to step the highlight one row.
    constexpr float kRowStep = 1.5f;

    constexpr float kDegreesPerRadian = 57.2957795f;
    constexpr float kQuarterTurnDegrees = 90.0f;

    struct State {
        bool active = false;
        int box = 0;
        void* npc = nullptr;
        int choiceBox = 0;
        std::vector<std::string> rows;
        int highlight = 0;
        float mouse = 0.0f;
    };
    State g_state;
    std::vector<std::string> g_calls;

    void Call(int box, const char* handler, int argument) {
        char chunk[160];
        std::snprintf(chunk, sizeof(chunk),
                      "local b = DS_Pending[%d] if b ~= nil then b._type.%s(b, %d) end", box, handler,
                      argument);
        g_calls.emplace_back(chunk);
    }

    void LogRows() {
        std::string line;
        for (size_t row = 0; row < g_state.rows.size(); ++row) {
            line += static_cast<int>(row) == g_state.highlight ? " [" : "  ";
            line += g_state.rows[row];
            line += static_cast<int>(row) == g_state.highlight ? "]" : " ";
        }
        FCSE::Logf("conversation: rows%s", line.c_str());
    }

    void Move(int rows) {
        const int last = static_cast<int>(g_state.rows.size()) - 1;
        const int moved = std::clamp(g_state.highlight + rows, 0, last);
        if (moved != g_state.highlight) {
            g_state.highlight = moved;
            Choices::Light(moved);
            LogRows();
        }
    }

    void End() {
        Choices::Hide();
        Dunia::CEntityProxy::DecRef(g_state.npc);
        g_state = State{};
    }

    // DS_Version(): the plugin's presence and version, for graphs to test before they rely on it.
    int __cdecl LuaVersion(void* state) {
        Lua::Push(state, "1");
        return 1;
    }

    // DS_Begin(box, npc): holds the view on the NPC until DS_End.
    int __cdecl LuaBegin(void* state) {
        const char* box = Lua::String(state, 1);
        void* npc = World::Acquire(Lua::EntityId(state, 2));
        if (box == nullptr || npc == nullptr) {
            FCSE::ApiPointer()->Log("conversation: DS_Begin needs a box id and a loaded NPC");
            Dunia::CEntityProxy::DecRef(npc);
            return 0;
        }
        End();
        g_state.active = true;
        g_state.box = std::atoi(box);
        g_state.npc = npc;
        FCSE::Logf("conversation: begun with box %d", g_state.box);
        return 0;
    }

    // DS_Choose(box, key1, ..., key6): shows the rows; the pick calls the box's Event_Picked(row).
    int __cdecl LuaChoose(void* state) {
        const char* box = Lua::String(state, 1);
        if (!g_state.active || box == nullptr) {
            FCSE::ApiPointer()->Log("conversation: DS_Choose outside a conversation");
            return 0;
        }
        g_state.choiceBox = std::atoi(box);
        g_state.rows.clear();
        std::vector<std::wstring> texts;
        for (int index = 2; g_state.rows.size() < Choices::kMaxRows; ++index) {
            const char* key = Lua::String(state, index);
            if (key == nullptr) {
                break;
            }
            g_state.rows.emplace_back(key);
            texts.push_back(Strings::Localize(kRowSection, key));
        }
        g_state.highlight = 0;
        g_state.mouse = 0.0f;
        if (!Choices::Show(texts)) {
            FCSE::ApiPointer()->Log("conversation: the HUD has no list of answers to show the rows in");
        }
        LogRows();
        return 0;
    }

    // DS_Bank(number): makes a dialog's voice bank loadable; call before LoadMissionBarkBank.
    int __cdecl LuaBank(void* state) {
        const char* bank = Lua::String(state, 1);
        if (bank == nullptr || !Banks::Add(static_cast<uint32_t>(std::strtoul(bank, nullptr, 10)))) {
            FCSE::ApiPointer()->Log("conversation: DS_Bank needs a number, after the bank list has loaded");
        }
        return 0;
    }

    // DS_End(): lets go of the view and drops any rows.
    int __cdecl LuaEnd(void*) {
        if (g_state.active) {
            FCSE::Logf("conversation: let go of box %d", g_state.box);
        }
        End();
        return 0;
    }

    bool OnSignal(uint32_t id, const float* values, uint32_t count) {
        if (g_state.rows.empty() || count == 0) {
            return false;
        }
        if (id == kLook) {
            g_state.mouse += values[1];
            if (std::fabs(g_state.mouse) >= kRowStep) {
                Move(g_state.mouse > 0.0f ? 1 : -1);
                g_state.mouse = 0.0f;
            }
            return true;
        }
        if (id == kWheel) {
            if (values[0] != 0.0f) {
                Move(values[0] < 0.0f ? 1 : -1);
            }
            return true;
        }
        if (id == kPick) {
            FCSE::Logf("conversation: picked row %d", g_state.highlight + 1);
            Call(g_state.choiceBox, "Event_Picked", g_state.highlight + 1);
            g_state.rows.clear();
            Choices::Hide();
            return true;
        }
        return false;
    }

    void HoldView(float seconds) {
        void* npc = Dunia::CEntityProxy::EntityOf(g_state.npc);
        void* player = World::PlayerEntity();
        float yaw = 0.0f;
        float pitch = 0.0f;
        if (npc == nullptr || player == nullptr || !World::Look(&yaw, &pitch)) {
            return;
        }
        const Dunia::Vec3 from = Dunia::CEntity::Place(player);
        const Dunia::Vec3 to = Dunia::CEntity::Place(npc);
        const float dx = to.x - from.x;
        const float dy = to.y - from.y;
        const float dz = (to.z + kHeadHeight) - (from.z + kEyeHeight);
        const float wantYaw = std::atan2(dy, dx) * kDegreesPerRadian - kQuarterTurnDegrees;
        const float wantPitch = std::atan2(dz, std::sqrt(dx * dx + dy * dy)) * kDegreesPerRadian;
        const float rate = std::min(1.0f, kTurnRate * seconds * 60.0f);
        World::SetLook(yaw + std::remainder(wantYaw - yaw, 360.0f) * rate,
                       pitch + (wantPitch - pitch) * rate);
    }
}

bool Install() {
    Lua::Add("DS_Version", &LuaVersion);
    Lua::Add("DS_Begin", &LuaBegin);
    Lua::Add("DS_Choose", &LuaChoose);
    Lua::Add("DS_End", &LuaEnd);
    Lua::Add("DS_Bank", &LuaBank);
    return Lua::Install() && World::Install() && Signals::Install(&OnSignal) && Banks::Install() &&
           Magma::Install() && Strings::Install();
}

void Tick(float seconds) {
    std::vector<std::string> calls;
    calls.swap(g_calls);
    for (const std::string& chunk : calls) {
        if (!Lua::Run(chunk)) {
            FCSE::Logf("conversation: callback failed: %s", chunk.c_str());
        }
    }
    if (!g_state.active) {
        return;
    }
    if (Dunia::CEntityProxy::EntityOf(g_state.npc) == nullptr) {
        FCSE::ApiPointer()->Log("conversation: the NPC went away");
        const int box = g_state.box;
        End();
        Call(box, "Event_Interrupted", 0);
        return;
    }
    HoldView(seconds);
}

}
