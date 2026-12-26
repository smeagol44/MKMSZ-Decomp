# Absolute Zero, the MKMSZ application on top of Byward Engine.
#   practice     recovered bodies that run as host C: poses, sparring, scenery
#   game         MKMSZ as a guest of Byward: stages, sound, rendering data
#   app_support  sessions, menus, settings and options, without a window
cmake_minimum_required(VERSION 3.24)
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
set(version_tool "${CMAKE_CURRENT_SOURCE_DIR}/package/version.py")
execute_process(COMMAND "${Python3_EXECUTABLE}" "${version_tool}" --cmake
                OUTPUT_VARIABLE version_number OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
project(AbsoluteZero VERSION ${version_number} LANGUAGES C)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS VERSION "${version_tool}")
# Track the checked-out ref for Windows numeric resource metadata as well.
find_package(Git QUIET)
if(Git_FOUND)
  foreach(git_name HEAD packed-refs)
    execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --path-format=absolute --git-path "${git_name}"
                    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" OUTPUT_VARIABLE git_path OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(EXISTS "${git_path}")
      set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${git_path}")
    endif()
  endforeach()
  execute_process(COMMAND "${GIT_EXECUTABLE}" symbolic-ref -q HEAD WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
                  OUTPUT_VARIABLE git_ref OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if(git_ref)
    execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --path-format=absolute --git-path "${git_ref}"
                    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" OUTPUT_VARIABLE git_path OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(EXISTS "${git_path}")
      set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${git_path}")
    endif()
  endif()
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
# Windows packages run without a separately installed Visual C++ runtime.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(CTest)
foreach(old AURORA_LIFT AURORA_LIFT_SOURCE AURORA_APP AURORA_SYSTEM_SDL)
  if(DEFINED ${old})
    message(FATAL_ERROR "${old} has a new name: BYWARD_LIFT, BYWARD_LIFT_SOURCE, AZ_APP, BYWARD_SYSTEM_SDL")
  endif()
endforeach()
option(AZ_APP "Build the application, not only what runs without a window" ON)
if(AZ_APP)
  enable_language(CXX)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
endif()
set(BYWARD_DESKTOP ${AZ_APP} CACHE BOOL "Follows AZ_APP" FORCE)
add_subdirectory(../byward byward)
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
get_filename_component(repository "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(n64 "${repository}/src/n64")

# ---- Practice modes. Configure-time projection makes the exact dependency
# set available to Visual Studio, GNU Make and Ninja without globbing the
# production tree.
set(projected "${CMAKE_CURRENT_BINARY_DIR}/projected")
# Run the existing validation on every configure, but do not invalidate
# consumers of identical headers on every commit or version change.
function(az_project script directory)
  set(stage "${directory}.new")
  file(REMOVE_RECURSE "${stage}")
  execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/${script}" "${stage}"
                  COMMAND_ERROR_IS_FATAL ANY)
  file(MAKE_DIRECTORY "${directory}")
  file(GLOB outputs RELATIVE "${stage}" "${stage}/*.inc" "${stage}/sources.txt")
  file(GLOB previous RELATIVE "${directory}" "${directory}/*.inc")
  foreach(name IN LISTS previous)
    if(NOT name IN_LIST outputs)
      file(REMOVE "${directory}/${name}")
    endif()
  endforeach()
  foreach(name IN LISTS outputs)
    file(COPY_FILE "${stage}/${name}" "${directory}/${name}" ONLY_IF_DIFFERENT)
  endforeach()
  file(REMOVE_RECURSE "${stage}")
  file(STRINGS "${directory}/sources.txt" inputs)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${script}" ${inputs})
endfunction()
az_project(practice/project.py "${projected}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${n64}/include/fighter_image.h" "${n64}/include/palette_slots.h"
  "${repository}/config/functions.tsv" "${n64}/resident/render/fighter_decoder.c")
add_library(practice STATIC game/cartridge.c practice/media.c practice/player.c practice/temple.c practice/process.c)
target_include_directories(practice PUBLIC practice game PRIVATE "${projected}" "${n64}/include")
target_link_libraries(practice PUBLIC byward_core)
byward_warnings(practice)

# ---- The game as a guest
file(GLOB tapes CONFIGURE_DEPENDS "${repository}/docs/campaigns/sigma/sigma6/*-tape.tsv")
add_custom_command(OUTPUT index.inc
  COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/game/index.py" "${repository}"
  DEPENDS game/index.py "${repository}/config/files.tsv"
          "${repository}/docs/campaigns/sigma/sigma5/temple-tape.tsv" ${tapes} VERBATIM)
byward_lift(recovered TREE "${repository}" RULES "${CMAKE_CURRENT_SOURCE_DIR}/lift")
# The table needs no linked library. Give its rule a separate owner so
# compiling the game can overlap the large recovered object.
add_custom_target(game_index DEPENDS index.inc)
add_library(game STATIC game/arena.c game/environment.c game/pools.c game/stage.c game/queue.c game/letters.c game/pictures.c game/scenery.c game/pulse.c game/visual.c game/sound.c game/bridge.c)
add_dependencies(game game_index)
target_include_directories(game PUBLIC game PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" "${projected}" "${n64}/include")
target_link_libraries(game PUBLIC practice recovered byward_core byward_audio)
byward_warnings(game)

add_library(rules STATIC rules/catalog.c)
target_include_directories(rules PUBLIC rules)
target_link_libraries(rules PUBLIC byward_core)
byward_warnings(rules)

# az_templates(<target> <table> <folder> <name...>)
# The definitions in soul/<folder>/<name> as bytes in the program. All of them
# are our own work; those of the fighters also name the places of the rest in
# the owner's other image.
function(az_templates target array where)
  set(text "#include \"extract.h\"\n")
  set(table "")
  set(n 0)
  foreach(fighter IN LISTS ARGN)
    set(folder "${CMAKE_CURRENT_SOURCE_DIR}/soul/${where}/${fighter}")
    file(GLOB_RECURSE files CONFIGURE_DEPENDS RELATIVE "${folder}" "${folder}/*.json")
    foreach(file IN LISTS files)
      set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${folder}/${file}")
      # Git can check these JSON templates out as CRLF. Their exact bytes
      # enter both the imported package and its per-file provenance record.
      file(READ "${folder}/${file}" json)
      string(REPLACE "\r\n" "\n" json "${json}")
      string(HEX "${json}" bytes)
      string(REGEX REPLACE "(................................)" "\\1\n" bytes "${bytes}")
      string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${bytes}")
      string(APPEND text "static const unsigned char file_${n}[] = {\n${bytes}};\n")
      string(APPEND table "    {\"${fighter}\", \"${file}\", file_${n}, sizeof file_${n}},\n")
      math(EXPR n "${n} + 1")
    endforeach()
  endforeach()
  string(APPEND text "const TemplateFile ${array}[] = {\n${table}    {0},\n};\n")
  set(out "${CMAKE_CURRENT_BINARY_DIR}/${array}.c")
  file(CONFIGURE OUTPUT "${out}" CONTENT "${text}" @ONLY)
  target_sources(${target} PRIVATE "${out}")
endfunction()

# The Randomizer: plans from seeds, the owner's image with a plan in it, and
# what happens during play.
add_library(randomizer STATIC randomizer/world.c randomizer/plan.c randomizer/image.c randomizer/compact.c
  randomizer/map.c randomizer/run.c randomizer/choices.c randomizer/hub.c
  randomizer/hud.c randomizer/moves.c randomizer/outfit.c
  randomizer/donor.c randomizer/toasty.c randomizer/voice.c
  soul/fighters.c soul/native.c soul/extract.c soul/poses.c soul/forms.c soul/act.c soul/character.c soul/roster.c soul/merge.c soul/starter.c soul/build.c soul/body.c soul/icons.c soul/sounds.c)
target_include_directories(randomizer PUBLIC randomizer soul)
az_templates(randomizer starter_files . starter)
az_templates(randomizer template_files fighters sektor reptile rayden cyber-smoke
  scorpion classic-sub-zero ermac smoke noob-saibot rain kitana jade mileena khameleon cyrax liu-kang kung-lao
  johnny-cage kano sonya jax nightwolf stryker sindel kabal sheeva shang-tsung baraka)
# What a multiworld needs of a run, without its connection.
target_sources(randomizer PRIVATE randomizer/lines.c randomizer/drawn.c archipelago/client.c archipelago/seat.c)
target_include_directories(randomizer PUBLIC archipelago)
target_link_libraries(randomizer PUBLIC rules game byward_soul)
if(UNIX)
  target_link_libraries(randomizer PRIVATE m)
endif()
byward_warnings(randomizer)

# Archipelago's connection and sessions. Its rules are with the Randomizer's.
if(AZ_APP)
  add_library(archipelago STATIC archipelago/link.c archipelago/lobby.c)
  target_link_libraries(archipelago PUBLIC randomizer byward_net byward_desktop)
  byward_warnings(archipelago)
endif()

# Private: needs the owner's image at run time. Never run in CI with media.
add_executable(wess_render tools/wess_render.c)
target_link_libraries(wess_render PRIVATE game)
byward_warnings(wess_render)

# az_program(<target> LIBRARIES <...> SOURCES <...> [TEST <name>])
# The programs for checks. Those without a test need the owner's image.
function(az_program target)
  cmake_parse_arguments(arg "" "TEST" "LIBRARIES;SOURCES" ${ARGN})
  add_executable(${target} ${arg_SOURCES})
  target_link_libraries(${target} PRIVATE ${arg_LIBRARIES})
  byward_warnings(${target})
  if("app_support" IN_LIST arg_LIBRARIES OR "byward_desktop" IN_LIST arg_LIBRARIES)
    byward_copy_sdl(${target})
  endif()
  if(arg_TEST)
    add_test(NAME ${arg_TEST} COMMAND ${target})
    byward_check(${arg_TEST} ${target})
  endif()
endfunction()
# az_script(<test> <script in tests/> <target>)
function(az_script name script target)
  add_test(NAME ${name} COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/${script}"
    $<TARGET_FILE:${target}>)
  byward_check(${name} ${target})
endfunction()

# Makes, checks and packs character packages from the command line.
az_program(soul SOURCES tools/soul.c LIBRARIES randomizer)

if(BUILD_TESTING)
  az_program(arena_test SOURCES tests/arena.c LIBRARIES game TEST arena)
  az_program(placement_test SOURCES tests/placement.c LIBRARIES rules)
  az_script(placements placements.py placement_test)
  az_program(randomizer_test SOURCES tests/randomizer.c LIBRARIES randomizer TEST randomizer)
  az_program(character_test SOURCES tests/character.c LIBRARIES randomizer)
  add_test(NAME characters COMMAND character_test "${CMAKE_CURRENT_BINARY_DIR}/characters")
  byward_check(characters character_test)
  add_test(NAME fighter COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fighter_test.py")
  byward_check(fighter)
  az_program(night_signal_test SOURCES tests/night_signal.c app/night_signal.c app/session.c LIBRARIES byward_core
    TEST night_signal)
  target_include_directories(night_signal_test PRIVATE app)
  az_program(process_test SOURCES tests/process.c LIBRARIES practice TEST process)
  az_program(player_test SOURCES tests/player.c LIBRARIES practice TEST player)
  set_tests_properties(player PROPERTIES TIMEOUT 15)
  az_program(encounter_test SOURCES tests/encounter.c LIBRARIES practice TEST encounter)
  set_tests_properties(encounter PROPERTIES TIMEOUT 15)
  az_program(media_test SOURCES tests/media.c LIBRARIES practice TEST media)
  az_program(temple_test SOURCES tests/temple.c LIBRARIES byward_core TEST temple)
  target_include_directories(temple_test PRIVATE practice game "${projected}" "${n64}/include")
  az_program(pulse_test SOURCES tests/pulse.c LIBRARIES game TEST pulse)
  az_program(bridge_test SOURCES tests/bridge.c LIBRARIES game TEST bridge)
  az_program(queue_test SOURCES tests/queue.c LIBRARIES game TEST queue)
  set_tests_properties(queue PROPERTIES TIMEOUT 15)

  # The engine's sound arithmetic against the matched bodies.
  az_project(tests/project_audio.py "${projected}/audio")
  az_program(audio_numerics_test SOURCES tests/audio_numerics.c LIBRARIES byward_audio TEST audio_numerics)
  target_include_directories(audio_numerics_test PRIVATE "${projected}/audio")

  # Supported-input contract: any image other than the clean one is refused.
  set(other "${CMAKE_CURRENT_BINARY_DIR}/not_the_image.z64")
  file(WRITE "${other}" "not a cartridge image\n")
  add_test(NAME wess_render_refuses_other_images COMMAND wess_render --rom "${other}" --verify)
  byward_check(wess_render_refuses_other_images wess_render)
  set_tests_properties(wess_render_refuses_other_images PROPERTIES
    PASS_REGULAR_EXPRESSION "is not the clean USA Rev. 0 big-endian image")
  # Output contract: an existing file, here the supplied image, is never replaced.
  add_test(NAME wess_render_refuses_existing_output COMMAND wess_render --rom "${other}" --event 1 --wav "${other}")
  byward_check(wess_render_refuses_existing_output wess_render)
  set_tests_properties(wess_render_refuses_existing_output PROPERTIES
    PASS_REGULAR_EXPRESSION "already exists; choose a new output file")

  # Private drivers, never installed or fed media in CI.
  az_program(player_trace SOURCES tests/poses.c LIBRARIES practice)
  az_program(stage_trace SOURCES tests/stage.c LIBRARIES game)
  az_program(stage_paths SOURCES tests/stage_paths.c LIBRARIES game)
  az_program(campaign_trace SOURCES tests/campaign.c LIBRARIES game)
  az_program(campaign_paths SOURCES tests/campaign_paths.c LIBRARIES game)
  az_program(probe SOURCES tests/probe.c LIBRARIES randomizer)
  az_program(capacity SOURCES tests/capacity.c LIBRARIES randomizer)
  az_program(takes SOURCES tests/takes.c LIBRARIES randomizer)
  az_program(randomizer_sweep SOURCES tests/randomizer_sweep.c LIBRARIES randomizer)
  az_program(voice_compare SOURCES tests/voice_compare.c LIBRARIES randomizer)
  az_program(live_sounds SOURCES tests/live_sounds.c LIBRARIES game)
  az_program(lift_compare SOURCES tests/lift_compare.c LIBRARIES game)
  az_program(lockstep SOURCES tests/lockstep.c LIBRARIES game)
endif()

if(NOT AZ_APP)
  return()
endif()

# ---- The application
# Native YAML reader. Only the parser and its support units, with the
# release pinned independently of the game and Archipelago.
include(FetchContent)
byward_archive(az_yaml
  URL https://codeload.github.com/yaml/libyaml/tar.gz/refs/tags/0.2.5
  URL_HASH SHA256=fa240dbf262be053f3898006d502d514936c818e422afdcf33921c63bed9bf2e
  SOURCE_SUBDIR no-upstream-targets)
FetchContent_MakeAvailable(az_yaml)
add_library(player_yaml STATIC ${az_yaml_SOURCE_DIR}/src/api.c ${az_yaml_SOURCE_DIR}/src/reader.c
  ${az_yaml_SOURCE_DIR}/src/parser.c ${az_yaml_SOURCE_DIR}/src/scanner.c)
target_include_directories(player_yaml PUBLIC ${az_yaml_SOURCE_DIR}/include)
target_compile_definitions(player_yaml PUBLIC YAML_DECLARE_STATIC PRIVATE YAML_VERSION_MAJOR=0 YAML_VERSION_MINOR=2
  YAML_VERSION_PATCH=5 YAML_VERSION_STRING="0.2.5" _CRT_SECURE_NO_WARNINGS)
if(NOT WIN32)
  target_compile_definitions(player_yaml PRIVATE _POSIX_C_SOURCE=200809L)
endif()
install(FILES "${az_yaml_SOURCE_DIR}/License" DESTINATION licenses RENAME LibYAML.txt)

add_custom_command(OUTPUT names.inc
  COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/archipelago/names.py" names.inc
  DEPENDS archipelago/names.py archipelago/world/mkmsz/data.py VERBATIM)
add_library(player_config STATIC archipelago/player_yaml.cpp archipelago/reader.cpp names.inc)
target_include_directories(player_config PUBLIC archipelago PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(player_config PRIVATE player_yaml)
byward_warnings(player_config)

add_library(app_support STATIC app/gallery.c app/preview.c app/clip.c app/incident.c app/session.c app/night_signal.c app/controls.c app/options.c app/settings.c
  app/frontend.c app/player_menu.c app/resources.c app/save_file.c app/typefaces.c app/decor.c app/chime.c)
target_include_directories(app_support PUBLIC app game)
target_link_libraries(app_support PUBLIC byward_desktop randomizer player_config)
# Shapes of the letters. Where they come from: assets/fonts/make.py.
byward_embed(app_support face_roman=assets/fonts/Roman.ttf face_italic=assets/fonts/Italic.ttf
  face_block=assets/fonts/Block.ttf face_plain=assets/fonts/Plain.ttf
  face_story=assets/fonts/Story.ttf face_clear=assets/fonts/Clear.ttf)
target_compile_definitions(app_support PRIVATE CLIP_RELEASE="${PROJECT_VERSION}")
byward_warnings(app_support)
target_link_libraries(wess_render PRIVATE byward_desktop)
target_compile_definitions(wess_render PRIVATE WESS_WITH_SDL)
byward_copy_sdl(wess_render)

# Private, like the drivers above.
if(BUILD_TESTING)
  az_program(text_looks SOURCES tests/text_looks.c LIBRARIES app_support)
endif()

# Icon files drawn from the official SVG by the same code as the window icon.
add_executable(make_icon tools/make_icon.c)
target_link_libraries(make_icon PRIVATE byward_desktop)
byward_embed(make_icon app_mark=assets/Absolute-Zero.svg)
byward_warnings(make_icon)
byward_copy_sdl(make_icon)

if(BUILD_TESTING)
  az_program(platform_test SOURCES tests/platform.c LIBRARIES app_support TEST platform)
  az_program(launch_test SOURCES tests/launch.c LIBRARIES app_support game)
  az_script(launch launch.py launch_test)
  az_script(icons icons.py make_icon)
  az_program(player_files SOURCES tests/player_files.cpp LIBRARIES player_config TEST player_files)
  az_program(frontend_test SOURCES tests/frontend.c app/rom.c LIBRARIES app_support game)
  az_script(frontend frontend.py frontend_test)
  az_program(shell_test SOURCES tests/shell.c app/shell.c randomizer/desk.c LIBRARIES app_support archipelago game)
  az_script(shell frontend.py shell_test)
  set_tests_properties(shell PROPERTIES TIMEOUT 240 COST 60)
  az_program(installed_test SOURCES tests/installed.c app/shell.c app/rom.c app/play.c randomizer/desk.c
             LIBRARIES app_support archipelago game)
  az_program(instant_test SOURCES tests/instant.c app/play.c LIBRARIES app_support game)
  az_program(sentinel_test SOURCES tests/sentinel.c app/play.c LIBRARIES app_support game)
  az_program(temple_live SOURCES tests/temple_live.c app/play.c LIBRARIES app_support game)
endif()

if(BUILD_TESTING)
  az_program(archipelago_test SOURCES tests/archipelago.c LIBRARIES archipelago app_support)
  add_test(NAME archipelago COMMAND archipelago_test "${CMAKE_CURRENT_BINARY_DIR}/sessions")
  byward_check(archipelago archipelago_test)
  # Needs a real Archipelago: archipelago/tests/multiworld.py.
  az_program(archipelago_bot SOURCES archipelago/tests/bot.c LIBRARIES archipelago app_support)
endif()

add_executable(absolute-zero app/main.c app/viewer.c app/shell.c app/rom.c app/play.c app/training.c app/draw.cpp
  app/stage_draw.cpp app/practice_draw.cpp app/night_signal_draw.cpp app/frontend_draw.cpp app/gallery_draw.cpp app/style.cpp app/diagnostics_draw.cpp
  randomizer/desk.c randomizer/hub_draw.cpp randomizer/hud_draw.cpp)
target_link_libraries(absolute-zero PRIVATE app_support archipelago game)
# The program carries its own artwork and fonts, so nothing has to be found
# at run time. The SVG file is used unmodified.
byward_embed(absolute-zero app_mark=assets/Absolute-Zero.svg)
# Always refresh the identity, even after a tracked edit or checkout in an existing build tree.
add_custom_target(az_build_version
  COMMAND "${Python3_EXECUTABLE}" "${version_tool}" --header "${CMAKE_CURRENT_BINARY_DIR}/az_version.h"
  BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/az_version.h" VERBATIM)
add_dependencies(absolute-zero az_build_version)
target_include_directories(absolute-zero PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
if(BUILD_TESTING)
  add_test(NAME version COMMAND absolute-zero --version)
  byward_check(version absolute-zero)
  set_tests_properties(version PROPERTIES PASS_REGULAR_EXPRESSION "Absolute Zero v[0-9]+\.[0-9]+\.[0-9]+.*revision")
endif()
byward_warnings(absolute-zero)
byward_copy_sdl(absolute-zero)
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
byward_install()
foreach(face Roman Italic Block Plain Story Clear)
  install(FILES assets/fonts/${face}-OFL.txt DESTINATION licenses RENAME Font-${face}.txt)
endforeach()
install(FILES RUN.md DESTINATION .)
