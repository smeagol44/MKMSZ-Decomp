# Byward Engine. Builds alone, or as a subdirectory of a game:
#   byward_core     guest machine, recovered C at run time, host stacks, clock
#   byward_audio    WESS bank reader, sequencer and synthesizer
#   byward_soul     character packages: JSON, PNG, WAV and ZIP files
#   byward_desktop  window, renderer, artwork, input devices, files, mixer (SDL3)
#   byward_net      websocket with TLS on a thread of its own (SDL3, Mbed TLS)
# See README.md for what belongs here and what does not.
cmake_minimum_required(VERSION 3.24)
project(Byward LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
include(CTest)
include(cmake/Byward.cmake)
option(BYWARD_DESKTOP "Build the SDL3 parts" ON)
option(BYWARD_SYSTEM_SDL "Use an installed SDL3 instead of the pinned SDL" OFF)

add_library(byward_core STATIC execution/regions.c execution/machine.c execution/context.c execution/lift.c execution/fiber.c
  execution/coroutine.c simulation/clock.c)
target_include_directories(byward_core PUBLIC include)
add_library(byward_audio STATIC audio/bank.c audio/vadpcm.c audio/sequencer.c audio/synth.c audio/numerics.c
  audio/sound.c audio/clip.c audio/wav.c)
target_include_directories(byward_audio PUBLIC include)
add_library(byward_soul STATIC soul/json.c soul/deflate.c soul/folder.c soul/package.c soul/media.c soul/bind.c soul/cutout.c)
target_include_directories(byward_soul PUBLIC include)
if(NOT WIN32)
  target_link_libraries(byward_core PUBLIC m)
  target_link_libraries(byward_audio PUBLIC m)
  target_link_libraries(byward_soul PUBLIC m)
endif()
byward_warnings(byward_core)
byward_warnings(byward_audio)
byward_warnings(byward_soul)

if(BYWARD_DESKTOP)
  enable_language(CXX)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  include(cmake/Dependencies.cmake)
  add_library(byward_desktop STATIC render/renderer.cpp render/scene.cpp render/lettering.cpp render/artwork.c platform/devices.c platform/files.c
    platform/pacing.c platform/diagnostics.c platform/faults.c audio/mixer.c)
  byward_embed(byward_desktop byward_mark=assets/Byward-Master.svg)
  target_include_directories(byward_desktop PRIVATE "${BYWARD_NANOSVG_SOURCE}/src")
  target_link_libraries(byward_desktop PUBLIC byward_core byward_audio SDL3::SDL3 PRIVATE byward_imgui ${CMAKE_DL_LIBS})
  byward_warnings(byward_desktop)
  add_library(byward_net STATIC net/wire.c net/stream.c)
  target_include_directories(byward_net PUBLIC include)
  target_link_libraries(byward_net PUBLIC SDL3::SDL3 PRIVATE byward_soul byward_mbedtls)
  if(WIN32)
    target_link_libraries(byward_net PRIVATE ws2_32 crypt32)
  endif()
  byward_warnings(byward_net)
endif()

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
