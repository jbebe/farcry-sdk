# CMakeLists.txt for Outpost Overhaul - an FCSE plugin. See README.md.
cmake_minimum_required (VERSION 3.21)

# Static CRT (/MT), matching FCSE.exe; must be set before project() to take effect.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project ("OutpostOverhaul")

if (NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "OutpostOverhaul must be built 32-bit (x86) - Far Cry 2 is a 32-bit process. "
                      "Select the x86-debug/x86-release preset.")
endif()

add_library(OutpostOverhaul SHARED
  "src/main.cpp"
  "src/patrols.cpp"
  "src/posts.cpp"
  "src/engine/counters.cpp"
  "src/engine/entity.cpp"
  "src/engine/game.cpp"
  "src/engine/ghost.cpp"
  "src/engine/hud.cpp"
  "src/engine/marker.cpp"
  "src/engine/pawn_agent.cpp"
  "src/engine/sound.cpp"
)

target_include_directories(OutpostOverhaul PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/FCSE/include"
)
target_compile_features(OutpostOverhaul PRIVATE cxx_std_20)
