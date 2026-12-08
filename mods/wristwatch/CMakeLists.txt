# CMakeLists.txt for Wristwatch - an FCSE plugin. See README.md.
cmake_minimum_required (VERSION 3.21)

# Static CRT (/MT), matching FCSE.exe; must be set before project() to take effect.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project ("Wristwatch")

if (NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Wristwatch must be built 32-bit (x86) - Far Cry 2 is a 32-bit process. "
                      "Select the x86-debug/x86-release preset.")
endif()

add_library(Wristwatch SHARED
  "src/main.cpp"
  "src/watch.cpp"
  "src/worn.cpp"
  "src/raise.cpp"
  "src/skip.cpp"
  "src/protect.cpp"
  "src/engine/ai.cpp"
  "src/engine/clock.cpp"
  "src/engine/lua.cpp"
  "src/engine/profile.cpp"
  "src/engine/safehouse.cpp"
  "src/engine/sound.cpp"
  "src/engine/entity.cpp"
  "src/engine/frame.cpp"
  "src/engine/input.cpp"
  "src/engine/player.cpp"
  "src/engine/pose.cpp"
  "src/engine/spawn.cpp"
  "src/engine/world.cpp"
)

target_include_directories(Wristwatch PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/FCSE/include"
)
target_compile_features(Wristwatch PRIVATE cxx_std_20)
