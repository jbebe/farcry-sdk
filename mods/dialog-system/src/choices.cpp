// The list's rows by the names hud_build.py exports. A row's frame stretches its stains to its text's
// width and the list's frame centres the block on the widest row; a timeline holds its last keyframe
// past its end. Pointers are found again on each call, as a reload of the HUD frees them.
#include "choices.h"

#include "dunia/magma.h"
#include "engine/magma.h"

#include <algorithm>
#include <array>
#include <string>

namespace DialogSystem::Choices {

namespace {
    void SetShown(void* element, bool visible) {
        Dunia::magma::Element::SetVisible(element, nullptr, visible);
    }

    // A row's frame 0 draws no stain, so the HUD shows nothing before a list; a text w units wide
    // takes frame w + 1.
    constexpr uint32_t kFirstWidthFrame = 1;

    struct Row {
        void* slot;
        void* area;
        void* stains[2];
        void* dim;
        void* lit;
    };

    // The slots the shown rows fill, the last ones, and each one's frame.
    size_t g_first = kMaxRows;
    std::array<uint32_t, kMaxRows> g_frames{};

    void* Named(const char* prefix, size_t slot, const char* suffix = "") {
        return Magma::Find((prefix + std::to_string(slot + 1) + suffix).c_str());
    }

    bool Find(size_t slot, Row& row) {
        row = {Named("DS_SLOT", slot), Named("DS_ROW", slot),
               {Named("DS_ROW", slot, "_STAIN1"), Named("DS_ROW", slot, "_STAIN2")},
               Named("DS_ROW", slot, "_DIM"), Named("DS_ROW", slot, "_LIT")};
        return row.slot != nullptr && row.area != nullptr && row.stains[0] != nullptr && row.stains[1] != nullptr &&
               row.dim != nullptr && row.lit != nullptr;
    }
}

bool Show(const std::vector<std::wstring>& rows) {
    void* list = Magma::Find("DS_LIST");
    void* listArea = Magma::Find("DS_LIST_AREA");
    if (list == nullptr || listArea == nullptr) {
        return false;
    }
    std::array<Row, kMaxRows> found{};
    for (size_t slot = 0; slot < kMaxRows; ++slot) {
        if (!Find(slot, found[slot])) {
            return false;
        }
    }
    g_first = kMaxRows - std::min(rows.size(), kMaxRows);
    int widest = 0;
    SetShown(list, true);
    for (size_t slot = 0; slot < kMaxRows; ++slot) {
        const Row& row = found[slot];
        SetShown(row.slot, slot >= g_first);
        if (slot < g_first) {
            continue;
        }
        const wchar_t* text = rows[slot - g_first].c_str();
        Magma::SetText(row.dim, text);
        Magma::SetText(row.lit, text);
        const int width = std::max(Magma::TextWidth(row.lit), 0);
        widest = std::max(widest, width);
        g_frames[slot] = static_cast<uint32_t>(width) + kFirstWidthFrame;
    }
    Magma::SetFrame(listArea, static_cast<uint32_t>(widest));
    Light(0);
    return true;
}

void Light(int row) {
    for (size_t slot = g_first; slot < kMaxRows; ++slot) {
        Row found{};
        if (!Find(slot, found)) {
            return;
        }
        const bool lit = static_cast<int>(slot - g_first) == row;
        SetShown(found.stains[0], lit);
        SetShown(found.stains[1], lit);
        SetShown(found.dim, !lit);
        SetShown(found.lit, lit);
        // A hidden element keeps the frame it had, so the stains take theirs once shown.
        if (lit) {
            Magma::SetFrame(found.area, g_frames[slot]);
        }
    }
}

void Hide() {
    if (void* list = Magma::Find("DS_LIST")) {
        SetShown(list, false);
    }
    g_first = kMaxRows;
}

}
