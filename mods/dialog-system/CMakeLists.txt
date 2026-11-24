# CMakeLists.txt for Dialog System - an FCSE plugin. See README.md.
cmake_minimum_required (VERSION 3.21)

# Static CRT (/MT), matching FCSE.exe; must be set before project() to take effect.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project ("DialogSystem")

if (NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Dialog System must be built 32-bit (x86) - Far Cry 2 is a 32-bit process. "
                      "Select the x86-debug/x86-release preset.")
endif()

add_library(DialogSystem SHARED
  "src/main.cpp"
  "src/choices.cpp"
  "src/conversation.cpp"
  "src/engine/banks.cpp"
  "src/engine/frame.cpp"
  "src/engine/lua.cpp"
  "src/engine/magma.cpp"
  "src/engine/signals.cpp"
  "src/engine/strings.cpp"
  "src/engine/world.cpp"
)

target_include_directories(DialogSystem PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/FCSE/include"
)
target_compile_features(DialogSystem PRIVATE cxx_std_20)
