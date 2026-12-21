# CMakeLists.txt for Weapon Customization - an FCSE plugin. See README.md.
cmake_minimum_required (VERSION 3.21)

# Static CRT (/MT), matching FCSE.exe; must be set before project() to take effect.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project ("WeaponCustomization")

if (NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "WeaponCustomization must be built 32-bit (x86) - Far Cry 2 is a 32-bit process. "
                      "Select the x86-debug/x86-release preset.")
endif()

# DevTools' overlay contract and the Dear ImGui it pins, for the sights window; without DevTools the
# window is not drawn.
set(DEVTOOLS_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../DevTools/include")
include("${DEVTOOLS_INCLUDE_DIR}/devtools_imgui.cmake")

add_library(WeaponCustomization SHARED
  "src/main.cpp"
  "src/customization.cpp"
  "src/gun_types.cpp"
  "src/hint.cpp"
  "src/hud.cpp"
  "src/parts.cpp"
  "src/selector.cpp"
  "src/setup.cpp"
  "src/sights.cpp"
  "src/sights_window.cpp"
  "src/suppressor.cpp"
  "src/engine/aim.cpp"
  "src/engine/frame.cpp"
  "src/engine/graphic.cpp"
  "src/engine/hud.cpp"
  "src/engine/input.cpp"
  "src/engine/muzzle.cpp"
  "src/engine/pickup.cpp"
  "src/engine/player.cpp"
  "src/engine/properties.cpp"
  "src/engine/sound.cpp"
)

target_include_directories(WeaponCustomization PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/FCSE/include"
  "${DEVTOOLS_INCLUDE_DIR}"
)
# Dear ImGui is the core alone, drawing into DevTools' context.
target_link_libraries(WeaponCustomization PRIVATE imgui)
target_compile_features(WeaponCustomization PRIVATE cxx_std_20)
