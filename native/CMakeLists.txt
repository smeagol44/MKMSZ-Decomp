cmake_minimum_required(VERSION 3.24)
project(AbsoluteZero VERSION 0.6.0 LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
# Windows packages run without a separately installed Visual C++ runtime.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(CTest)

function(aurora_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /fp:precise)
    target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off)
  endif()
endfunction()

option(AURORA_APP "Build SDL3 application and platform checks" ON)
option(AURORA_SYSTEM_SDL "Use an installed SDL3 instead of the pinned SDL" OFF)
add_subdirectory(player)
add_subdirectory(audio)
add_subdirectory(temple)
add_subdirectory(lift)

add_library(aurora_core STATIC core/simulation.c)
target_include_directories(aurora_core PUBLIC core)
aurora_warnings(aurora_core)
add_library(aurora_rules STATIC rules/catalog.c)
target_include_directories(aurora_rules PUBLIC rules)
aurora_warnings(aurora_rules)
if(BUILD_TESTING)
  find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
  add_executable(placement_test tests/placement.c)
  target_link_libraries(placement_test PRIVATE aurora_rules)
  aurora_warnings(placement_test)
  add_test(NAME placements COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/placements.py" $<TARGET_FILE:placement_test>)
  add_executable(schedule tests/schedule.c)
  target_link_libraries(schedule PRIVATE aurora_core)
  aurora_warnings(schedule)
  add_test(NAME schedules COMMAND schedule)
  add_test(NAME fighter COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fighter_test.py")
endif()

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

# Header-only SVG reader for the two official marks.
FetchContent_Declare(nanosvg
  URL https://codeload.github.com/memononen/nanosvg/tar.gz/239e102ec2c691f2902e20ace2ed36ee4a35cfe6
  URL_HASH SHA256=2bc68bdb518d7800252042e5cad50a0ab321596f0cbf49ef2a752926329063d2
  SOURCE_SUBDIR none)
FetchContent_MakeAvailable(nanosvg)

# The program carries its own artwork and fonts, so nothing has to be found
# at run time. The SVG files are used unmodified.
set(embedded "${CMAKE_CURRENT_BINARY_DIR}/embedded.c")
set(embed_list app_mark=Absolute-Zero.svg engine_mark=Byward-Master.svg
  font_medium=Barlow-Medium.ttf font_regular=Barlow-Regular.ttf)
set(embed_text "#include \"art.h\"\n")
foreach(entry IN LISTS embed_list)
  string(REPLACE "=" ";" entry "${entry}")
  list(GET entry 0 name)
  list(GET entry 1 file)
  set(file "${CMAKE_CURRENT_SOURCE_DIR}/assets/${file}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${file}")
  file(READ "${file}" bytes HEX)
  string(REGEX REPLACE "(................................)" "\\1\n" bytes "${bytes}")
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${bytes}")
  string(APPEND embed_text "const unsigned char ${name}[] = {\n${bytes}};\nconst size_t ${name}_size = sizeof ${name};\n")
endforeach()
file(CONFIGURE OUTPUT "${embedded}" CONTENT "${embed_text}" @ONLY)
add_library(art STATIC app/art.c "${embedded}")
target_include_directories(art PUBLIC app PRIVATE "${nanosvg_SOURCE_DIR}/src")
target_link_libraries(art PUBLIC SDL3::SDL3)
if(NOT MSVC)
  target_link_libraries(art PUBLIC m)
endif()

add_library(platform STATIC app/platform.c app/options.c app/settings.c app/frontend.c)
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
# The private audio demonstration can play through the pinned SDL3.
target_link_libraries(wess_render PRIVATE SDL3::SDL3)
target_compile_definitions(wess_render PRIVATE WESS_WITH_SDL)
if(BUILD_TESTING)
  copy_sdl(platform_test)
  add_executable(launch_test tests/launch.c app/save_file.c)
  target_link_libraries(launch_test PRIVATE platform stage)
  aurora_warnings(launch_test)
  copy_sdl(launch_test)
  add_test(NAME launch COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/launch.py" $<TARGET_FILE:launch_test>)
  add_executable(music_test tests/music.c)
  target_link_libraries(music_test PRIVATE platform stage)
  aurora_warnings(music_test)
  copy_sdl(music_test)
  add_test(NAME music COMMAND music_test)
  # Local ROM only. Build the driver but never install or run it in CTest.
  add_executable(temple_live tests/temple_live.c app/play.c app/save_file.c app/music.c)
  target_link_libraries(temple_live PRIVATE platform stage)
  aurora_warnings(temple_live)
  copy_sdl(temple_live)
  add_executable(encounter_test tests/encounter.c app/stacks.c)
  target_link_libraries(encounter_test PRIVATE SDL3::SDL3 recovered)
  aurora_warnings(encounter_test)
  copy_sdl(encounter_test)
  add_test(NAME encounter COMMAND encounter_test)
  set_tests_properties(encounter PROPERTIES TIMEOUT 15)
endif()

# Icon files drawn from the official SVG by the same code as the window icon.
add_executable(make_icon app/make_icon.c)
target_link_libraries(make_icon PRIVATE art)
aurora_warnings(make_icon)
copy_sdl(make_icon)
if(BUILD_TESTING)
  add_test(NAME icons COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/icons.py"
    $<TARGET_FILE:make_icon>)
  add_executable(frontend_test tests/frontend.c app/save_file.c app/rom.c)
  target_link_libraries(frontend_test PRIVATE platform recovered stage)
  aurora_warnings(frontend_test)
  copy_sdl(frontend_test)
  add_test(NAME frontend COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/frontend.py"
    $<TARGET_FILE:frontend_test>)
  add_executable(shell_test tests/shell.c app/shell.c app/save_file.c)
  target_link_libraries(shell_test PRIVATE platform recovered stage)
  aurora_warnings(shell_test)
  copy_sdl(shell_test)
  add_test(NAME shell COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/frontend.py"
    $<TARGET_FILE:shell_test>)
  set_tests_properties(shell PROPERTIES TIMEOUT 120)
endif()

add_executable(absolute-zero app/main.c app/shell.c app/rom.c app/play.c app/save_file.c app/music.c app/stacks.c
  app/training.c app/scene.cpp app/frontend_draw.cpp app/sdl_gpu.cpp)
target_link_libraries(absolute-zero PRIVATE platform art developer_ui recovered stage)
target_compile_definitions(absolute-zero PRIVATE AZ_VERSION="${PROJECT_VERSION}")
aurora_warnings(absolute-zero)
copy_sdl(absolute-zero)
if(WIN32)
  add_custom_command(OUTPUT absolute-zero.ico
    COMMAND make_icon absolute-zero.ico DEPENDS make_icon VERBATIM)
  configure_file(package/absolute-zero.rc.in absolute-zero.rc @ONLY)
  set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/absolute-zero.rc" PROPERTIES
    OBJECT_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/absolute-zero.ico")
  target_sources(absolute-zero PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/absolute-zero.rc"
    "${CMAKE_CURRENT_BINARY_DIR}/absolute-zero.ico" package/absolute-zero.manifest)
  enable_language(RC)
endif()

# A single relocatable directory. Only bundle the audited dependency builds.
set_target_properties(absolute-zero PROPERTIES INSTALL_RPATH "$ORIGIN")
install(TARGETS absolute-zero RUNTIME DESTINATION .)
if(NOT AURORA_SYSTEM_SDL)
  if(WIN32)
    install(FILES $<TARGET_FILE:SDL3::SDL3> DESTINATION .)
  else()
    install(FILES $<TARGET_FILE:SDL3::SDL3> DESTINATION . RENAME libSDL3.so.0)
  endif()
  install(FILES ${sdl3_SOURCE_DIR}/LICENSE.txt DESTINATION licenses RENAME SDL.txt)
endif()
install(FILES ${imgui_SOURCE_DIR}/LICENSE.txt DESTINATION licenses RENAME ImGui.txt)
install(FILES ${nanosvg_SOURCE_DIR}/LICENSE.txt DESTINATION licenses RENAME NanoSVG.txt)
install(FILES assets/Barlow-OFL.txt DESTINATION licenses RENAME Barlow.txt)
install(FILES RUN.md DESTINATION .)
