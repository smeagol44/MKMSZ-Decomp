cmake_minimum_required(VERSION 3.24)
project(Aurora VERSION 0.1.0 LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
include(CTest)

function(aurora_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /fp:precise)
    target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off)
  endif()
endfunction()

add_library(aurora_core STATIC core/simulation.c)
target_include_directories(aurora_core PUBLIC core)
aurora_warnings(aurora_core)
if(BUILD_TESTING)
  add_executable(schedule tests/schedule.c)
  target_link_libraries(schedule PRIVATE aurora_core)
  aurora_warnings(schedule)
  add_test(NAME schedules COMMAND schedule)
endif()

option(AURORA_APP "Build SDL3 application and platform checks" ON)
option(AURORA_SYSTEM_SDL "Use an installed SDL3 instead of the pinned SDL" OFF)
if(NOT AURORA_APP)
  return()
endif()
enable_language(CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
if(AURORA_SYSTEM_SDL)
  find_package(SDL3 3.4 CONFIG REQUIRED)
else()
  set(SDL_TEST_LIBRARY OFF)
  set(SDL_TESTS OFF)
  set(SDL_INSTALL OFF)
  set(SDL_SHARED ON)
  set(SDL_STATIC OFF)
  FetchContent_Declare(SDL3
    URL https://codeload.github.com/libsdl-org/SDL/tar.gz/4efb4a0d95e8187a77f2574d197e6843e483c5bf
    URL_HASH SHA256=712c9ca459f1becf42fd141c5544f0ddb88050187430716049ea0c5d2cfb375e)
  FetchContent_MakeAvailable(SDL3)
endif()

# ImGui has no upstream CMake project. Use its two matching SDL3 backends.
FetchContent_Declare(imgui
  URL https://codeload.github.com/ocornut/imgui/tar.gz/1ddd7ee13d12cf2663ca175141e38398fab39711
  URL_HASH SHA256=746b8d9c2e5c636cb539b5495db4085b58bf724ec6d3f91d4a2dd2e02780196f)
FetchContent_MakeAvailable(imgui)
add_library(developer_ui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlgpu3.cpp)
target_include_directories(developer_ui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(developer_ui PUBLIC SDL3::SDL3)

add_library(platform STATIC app/platform.c)
target_include_directories(platform PUBLIC app)
target_link_libraries(platform PUBLIC aurora_core SDL3::SDL3)
aurora_warnings(platform)
if(BUILD_TESTING)
  add_executable(platform_test tests/platform.c)
  target_link_libraries(platform_test PRIVATE platform)
  aurora_warnings(platform_test)
  add_test(NAME platform COMMAND platform_test)
endif()

function(copy_sdl target)
  if(WIN32)
    add_custom_command(TARGET ${target} POST_BUILD COMMAND ${CMAKE_COMMAND}
      -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:${target}>)
  endif()
endfunction()
if(BUILD_TESTING)
  copy_sdl(platform_test)
endif()
