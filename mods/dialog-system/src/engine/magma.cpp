// A Text's own string set and measured, and the lookup of Magma objects by name. See
// docs/docs/magma-ui/engine-interop.md.
#include "engine/magma.h"

#include "dunia/magma.h"
#include "fcse_api.h"

#include <cwchar>

namespace DialogSystem::Magma {

namespace {
    using ComputeSizeFn = void(__fastcall*)(void* text, void* unused, int16_t* box, void* state);

    // magma::Text's ComputeSize(Rect2D<short>*, State*), which measures its own string into the box's
    // left, right, top and bottom.
    constexpr size_t kComputeSizeSlot = 49;
}

bool Install() {
    return Dunia::magma::GenericObjectServer::InstancePointer &&
           Dunia::magma::GenericObjectServer::FindGenericObject &&
           Dunia::magma::GenericObject::GetTarget && Dunia::magma::Element::SetVisible &&
           Dunia::magma::Text::SetString && Dunia::magma::Area::SetTime;
}

void* Find(const char* name) {
    const uint32_t id = FCSE::Crc32(name);
    return Dunia::magma::GenericObject::Find(&id);
}

void SetText(void* element, const wchar_t* text) {
    const auto string = Dunia::EngineString<wchar_t>::Of(text, std::wcslen(text));
    Dunia::magma::Text::SetString(Dunia::Field<void*>(element, Dunia::magma::Element::kWidget), nullptr,
                                  &string);
}

int TextWidth(void* element) {
    void* text = Dunia::Field<void*>(element, Dunia::magma::Element::kWidget);
    int16_t box[4] = {};
    Dunia::Slot<ComputeSizeFn>(text, kComputeSizeSlot)(text, nullptr, box, nullptr);
    return box[1] - box[0];
}

void SetFrame(void* area, uint32_t frame) {
    Dunia::magma::Area::SetTime(
        area, nullptr, frame * Dunia::Field<uint16_t>(area, Dunia::magma::Area::kFrameTime), false,
        false);
}

}
