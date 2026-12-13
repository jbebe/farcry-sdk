// The engine string's layout as the shared Dunia headers read it, and the readers over a buffer.

#include <cstdint>
#include <cstring>

#include <gtest/gtest.h>

#include "dunia/memory.h"

namespace {

using Dunia::EngineString;

TEST(DuniaEngineString, ShortTextIsInline) {
    EngineString<char> string{};
    std::memcpy(string.inlineText, "weapons", 8);
    string.length = 7;
    string.capacity = 15;
    EXPECT_STREQ(string.Text(), "weapons");
}

TEST(DuniaEngineString, LongTextIsBehindAPointer) {
    const char* text = "weapons.Primary.AS50";
    EngineString<char> string{};
    string.text = text;
    string.length = 20;
    string.capacity = 31;
    EXPECT_EQ(string.Text(), text);
}

TEST(DuniaEngineString, WideTextIsInlineUnderEightCharacters) {
    EngineString<wchar_t> string{};
    std::wmemcpy(string.inlineText, L"AK-47", 6);
    string.length = 5;
    string.capacity = 7;
    EXPECT_STREQ(string.Text(), L"AK-47");
}

TEST(DuniaEngineString, OfLendsTheTextEvenWhenShort) {
    const char* text = "AK";
    const EngineString<char> string = EngineString<char>::Of(text, 2);
    EXPECT_EQ(string.Text(), text);
    EXPECT_EQ(string.length, 2u);
}

TEST(DuniaMemory, CallTargetFollowsARel32Call) {
    uint8_t code[16] = {0xE8};
    const int32_t displacement = 6;
    std::memcpy(code + 1, &displacement, sizeof(displacement));
    EXPECT_EQ(Dunia::CallTarget<const uint8_t*>(code), code + 11);
}

TEST(DuniaMemory, FieldReadsAndWritesInPlace) {
    uint8_t object[16] = {};
    Dunia::Field<float>(object, 8) = 2.5f;
    float stored = 0.0f;
    std::memcpy(&stored, object + 8, sizeof(stored));
    EXPECT_EQ(stored, 2.5f);
}

}
