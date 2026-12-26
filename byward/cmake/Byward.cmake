# Functions for the engine's own build and for the games on top of it.
set(BYWARD_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." CACHE INTERNAL "The engine's folder")

# Cache only upstream archives. FetchContent still validates URL_HASH
# before extraction into each new build tree.
set(BYWARD_DOWNLOAD_DIR "$ENV{BYWARD_DOWNLOAD_DIR}" CACHE PATH "Directory for hash-checked upstream archives")
function(byward_archive name)
  set(download "")
  if(BYWARD_DOWNLOAD_DIR)
    file(TO_CMAKE_PATH "${BYWARD_DOWNLOAD_DIR}" root)
    set(download DOWNLOAD_DIR "${root}/${name}")
  endif()
  FetchContent_Declare(${name} ${ARGN} ${download})
endfunction()

# Opt-in development targets. Run the registered CTest (including its
# arguments, timeout and pass criteria) after building just its prerequisites.
# The default build and unfiltered CTest stay independent of these shortcuts.
function(byward_check name)
  # A CTest name need not be a portable target name or a literal regex.
  if(NOT name MATCHES "^[a-zA-Z0-9_-]+$")
    return()
  endif()
  add_custom_target(check-${name}
    COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${CMAKE_CURRENT_BINARY_DIR}"
            -C "$<CONFIG>" --no-tests=error --output-on-failure -R "^${name}$"
    DEPENDS ${ARGN} USES_TERMINAL VERBATIM)
endfunction()

function(byward_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /fp:precise)
    target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off)
  endif()
endfunction()

# byward_embed(<target> <name>=<file>...)
# Adds the files to the target as constants `const Asset <name>`.
function(byward_embed target)
  set(text "#include <byward/asset.h>\n")
  foreach(entry IN LISTS ARGN)
    string(REPLACE "=" ";" entry "${entry}")
    list(GET entry 0 name)
    list(GET entry 1 file)
    get_filename_component(file "${file}" ABSOLUTE)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${file}")
    file(READ "${file}" bytes HEX)
    string(REGEX REPLACE "(................................)" "\\1\n" bytes "${bytes}")
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${bytes}")
    string(APPEND text "static const unsigned char ${name}_bytes[] = {\n${bytes}};\n"
      "extern const Asset ${name};\nconst Asset ${name} = {${name}_bytes, sizeof ${name}_bytes};\n")
  endforeach()
  set(out "${CMAKE_CURRENT_BINARY_DIR}/${target}_embedded.c")
  file(CONFIGURE OUTPUT "${out}" CONTENT "${text}" @ONLY)
  target_sources(${target} PRIVATE "${out}")
endfunction()

# A program that uses byward_desktop finds SDL next to itself on Windows.
function(byward_copy_sdl target)
  if(WIN32)
    add_custom_command(TARGET ${target} POST_BUILD COMMAND ${CMAKE_COMMAND}
      -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:${target}>)
  endif()
endfunction()

# What a package of a byward_desktop program must contain besides it: the
# pinned SDL and the licences of the libraries inside the engine.
function(byward_install)
  if(NOT BYWARD_SYSTEM_SDL)
    if(WIN32)
      install(FILES $<TARGET_FILE:SDL3::SDL3> DESTINATION .)
    else()
      install(FILES $<TARGET_FILE:SDL3::SDL3> DESTINATION . RENAME libSDL3.so.0)
    endif()
    install(FILES "${BYWARD_SDL_SOURCE}/LICENSE.txt" DESTINATION licenses RENAME SDL.txt)
  endif()
  install(FILES "${BYWARD_IMGUI_SOURCE}/LICENSE.txt" DESTINATION licenses RENAME ImGui.txt)
  install(FILES "${BYWARD_NANOSVG_SOURCE}/LICENSE.txt" DESTINATION licenses RENAME NanoSVG.txt)
  install(FILES "${BYWARD_MBEDTLS_SOURCE}/LICENSE" DESTINATION licenses RENAME MbedTLS.txt)
endfunction()

# ---- Recovered C as native code (byward/lift/README.md)

# AUTO lifts when pycparser and a GCC-style preprocessor are available and
# otherwise leaves every function to the interpreter.
set(BYWARD_LIFT AUTO CACHE STRING "Run lifted recovered C natively: AUTO, ON or OFF")
set_property(CACHE BYWARD_LIFT PROPERTY STRINGS AUTO ON OFF)
# Steam Runtime 3 uses Python 3.9. Generate with the build host's Python
# from the same checkout, then compile that source inside the pinned SDK.
set(BYWARD_LIFT_SOURCE "" CACHE FILEPATH "Fresh lift.py output of the game for an older SDK")

# Sets BYWARD_LIFTER, and with it the interpreter and preprocessor to use.
macro(byward_find_lifter)
  if(NOT DEFINED BYWARD_LIFTER)
    set(BYWARD_LIFTER OFF)
    if(NOT BYWARD_LIFT STREQUAL "OFF")
      # The lifter preprocesses with the C compiler itself, or the clang next to clang-cl.
      set(BYWARD_LIFT_CPP "")
      if(NOT MSVC AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        set(BYWARD_LIFT_CPP "${CMAKE_C_COMPILER}")
      elseif(CMAKE_C_COMPILER_ID STREQUAL "Clang")
        get_filename_component(byward_dir "${CMAKE_C_COMPILER}" DIRECTORY)
        if(EXISTS "${byward_dir}/clang${CMAKE_EXECUTABLE_SUFFIX}")
          set(BYWARD_LIFT_CPP "${byward_dir}/clang${CMAKE_EXECUTABLE_SUFFIX}")
        endif()
      endif()
      find_package(Python3 3.9 COMPONENTS Interpreter)
      set(byward_probe 1)
      if(Python3_FOUND AND Python3_VERSION VERSION_GREATER_EQUAL 3.10)
        execute_process(COMMAND "${Python3_EXECUTABLE}" -c "import pycparser"
          RESULT_VARIABLE byward_probe OUTPUT_QUIET ERROR_QUIET)
      endif()
      if(byward_probe EQUAL 0 AND BYWARD_LIFT_CPP)
        set(BYWARD_LIFTER ON)
        set(BYWARD_LIFT_PYTHON "${Python3_EXECUTABLE}")
      elseif(BYWARD_LIFT STREQUAL "ON" AND NOT BYWARD_LIFT_SOURCE)
        message(FATAL_ERROR "BYWARD_LIFT=ON needs Python 3.10 with pycparser "
                            "(pip install -r byward/lift/requirements.txt) and a GCC or Clang driver")
      endif()
    endif()
  endif()
endmacro()

# Generated code relies on wrapping 32-bit arithmetic and separate float
# operations, like the MIPS code it replaces.
if(MSVC)
  set(BYWARD_LIFT_FLAGS /w)
  if(CMAKE_C_COMPILER_ID STREQUAL "Clang")
    list(APPEND BYWARD_LIFT_FLAGS /clang:-fwrapv /clang:-ffp-contract=off)
  endif()
else()
  # A game can be one unit of 250,000 lines. GCC needs minutes for it at -O3.
  set(BYWARD_LIFT_FLAGS -w -fwrapv -ffp-contract=off -O1)
endif()

# byward_generate(<folder> TREE <matching tree> RULES <folder> [REPORT])
# Writes <folder>/lifted.c, and with REPORT lift-report.tsv, during the build.
function(byward_generate out)
  cmake_parse_arguments(arg "REPORT" "TREE;RULES" "" ${ARGN})
  file(GLOB_RECURSE inputs CONFIGURE_DEPENDS "${arg_TREE}/src/n64/*.c" "${arg_TREE}/src/n64/*.h")
  file(GLOB rules CONFIGURE_DEPENDS "${arg_RULES}/*.tsv" "${arg_RULES}/assembly/*.c" "${arg_TREE}/config/overlay_*.ld")
  file(GLOB tables CONFIGURE_DEPENDS "${arg_TREE}/config/functions.tsv" "${arg_TREE}/config/symbols.ld"
       "${arg_TREE}/config/lift_holds.tsv" "${arg_TREE}/config/ido_bss.tsv")
  list(APPEND rules ${tables})
  # File removals and newly discovered inputs with old mtimes must also
  # invalidate the rule. Ninja can retain consumers when the bytes agree.
  file(CONFIGURE OUTPUT "${out}/lift-inputs.txt" CONTENT "${inputs};${rules}" @ONLY)
  set(destination "${out}")
  set(sync "")
  if(CMAKE_GENERATOR MATCHES "Ninja")
    set(destination "${out}/generated")
    set(sync COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${destination}/lifted.c" "${out}/lifted.c")
  endif()
  set(files "${out}/lifted.c")
  set(options --cpp "${BYWARD_LIFT_CPP}" --cache "${out}/parsed")
  if(arg_REPORT)
    list(APPEND files "${out}/lift-report.tsv")
    list(APPEND options --report "${out}/lift-report.tsv")
  endif()
  add_custom_command(OUTPUT ${files}
    COMMAND "${BYWARD_LIFT_PYTHON}" "${BYWARD_ROOT}/lift/lift.py" "${arg_TREE}" "${arg_RULES}" "${destination}" ${options}
    ${sync}
    DEPENDS "${out}/lift-inputs.txt" "${BYWARD_ROOT}/lift/lift.py" ${inputs} ${rules}
    COMMENT "Lifting matching N64 C for native execution" VERBATIM)
endfunction()

# byward_lift(<target> TREE <matching tree> RULES <folder>)
# A library with the `lift_module` that the game's MachineHost names. Empty,
# if nothing can lift here and BYWARD_LIFT allows that.
function(byward_lift target)
  cmake_parse_arguments(arg "" "TREE;RULES" "" ${ARGN})
  byward_find_lifter()
  set(lifted "${CMAKE_CURRENT_BINARY_DIR}/lifted.c")
  if(BYWARD_LIFT_SOURCE AND NOT BYWARD_LIFT STREQUAL "OFF")
    if(NOT EXISTS "${BYWARD_LIFT_SOURCE}")
      message(FATAL_ERROR "Missing lifted source for SDK build")
    endif()
    set(lifted "${BYWARD_LIFT_SOURCE}")
  elseif(BYWARD_LIFTER)
    byward_generate("${CMAKE_CURRENT_BINARY_DIR}" TREE "${arg_TREE}" RULES "${arg_RULES}" REPORT)
  else()
    message(STATUS "Nothing is lifted: the interpreter runs every function")
    set(lifted "${CMAKE_CURRENT_BINARY_DIR}/lift-disabled.c")
    file(CONFIGURE OUTPUT "${lifted}" CONTENT "#include <byward/lift.h>\nconst LiftModule lift_module = {0};\n")
  endif()
  add_library(${target} STATIC "${lifted}")
  target_link_libraries(${target} PUBLIC byward_core)
  target_compile_options(${target} PRIVATE ${BYWARD_LIFT_FLAGS})
endfunction()
