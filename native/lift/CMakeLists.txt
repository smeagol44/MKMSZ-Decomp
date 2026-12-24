# Lifted recovered C for the Temple stage (see README.md). Kept apart from
# temple/CMakeLists.txt; the sources join the stage library from here.
set(root "${CMAKE_CURRENT_SOURCE_DIR}/../..")
set(temple "${CMAKE_CURRENT_SOURCE_DIR}/../temple")
set(lifted "${CMAKE_CURRENT_BINARY_DIR}/lifted.c")

# AUTO lifts when pycparser and a GCC-style preprocessor are available and
# otherwise builds an empty table, leaving every function to the interpreter.
set(AURORA_LIFT AUTO CACHE STRING "Run lifted recovered C natively in Temple: AUTO, ON or OFF")
set_property(CACHE AURORA_LIFT PROPERTY STRINGS AUTO ON OFF)
# Steam Runtime 3 uses Python 3.9. Generate with the build host's Python
# from the same checkout, then compile that source inside the pinned SDK.
set(AURORA_LIFT_SOURCE "" CACHE FILEPATH "Fresh lift.py output for an older SDK")
set(lift_enabled OFF)
if(AURORA_LIFT_SOURCE AND NOT AURORA_LIFT STREQUAL "OFF")
  if(NOT EXISTS "${AURORA_LIFT_SOURCE}")
    message(FATAL_ERROR "Missing lifted source for SDK build")
  endif()
  set(lifted "${AURORA_LIFT_SOURCE}")
elseif(NOT AURORA_LIFT STREQUAL "OFF")
  # The lifter preprocesses with the C compiler itself, or the clang next to clang-cl.
  set(lift_cpp "")
  if(NOT MSVC AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    set(lift_cpp "${CMAKE_C_COMPILER}")
  elseif(CMAKE_C_COMPILER_ID STREQUAL "Clang")
    get_filename_component(lift_dir "${CMAKE_C_COMPILER}" DIRECTORY)
    if(EXISTS "${lift_dir}/clang${CMAKE_EXECUTABLE_SUFFIX}")
      set(lift_cpp "${lift_dir}/clang${CMAKE_EXECUTABLE_SUFFIX}")
    endif()
  endif()
  find_package(Python3 3.10 COMPONENTS Interpreter)
  set(lift_probe 1)
  if(Python3_FOUND)
    execute_process(COMMAND "${Python3_EXECUTABLE}" -c "import pycparser"
      RESULT_VARIABLE lift_probe OUTPUT_QUIET ERROR_QUIET)
  endif()
  if(lift_probe EQUAL 0 AND lift_cpp)
    set(lift_enabled ON)
  elseif(AURORA_LIFT STREQUAL "ON")
    message(FATAL_ERROR "AURORA_LIFT=ON needs Python 3.10 with pycparser "
                        "(pip install -r native/lift/requirements.txt) and a GCC or Clang driver")
  else()
    message(STATUS "Lifting unavailable: Temple keeps every function on the interpreter")
  endif()
endif()

if(lift_enabled)
  file(GLOB_RECURSE lift_inputs CONFIGURE_DEPENDS "${root}/src/n64/*.c" "${root}/src/n64/*.h")
  file(GLOB lift_assembly CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assembly/*.c")
  file(GLOB overlay_symbols CONFIGURE_DEPENDS "${root}/config/overlay_*.ld")
  add_custom_command(OUTPUT "${lifted}" lift-report.tsv
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/lift.py" "${root}"
            "${CMAKE_CURRENT_BINARY_DIR}" --report "${CMAKE_CURRENT_BINARY_DIR}/lift-report.tsv"
            --cpp "${lift_cpp}" --cache "${CMAKE_CURRENT_BINARY_DIR}/parsed"
    DEPENDS lift.py assembly.tsv layouts.tsv leftovers.tsv pauses.tsv ${lift_assembly} ${lift_inputs} "${root}/config/functions.tsv" "${root}/config/symbols.ld"
            "${root}/config/lift_holds.tsv" derive/held.tsv
            ${overlay_symbols}
    COMMENT "Lifting matching N64 C for native execution" VERBATIM)
  # A custom command drives only targets in its own directory.
  add_custom_target(lift_source DEPENDS "${lifted}")
  add_dependencies(stage lift_source)
elseif(NOT AURORA_LIFT_SOURCE OR AURORA_LIFT STREQUAL "OFF")
  file(WRITE "${lifted}" "#include \"lift_runtime.h\"\n"
    "const LiftEntry lift_table[] = {{0, 0, 0, 0, 0, 0, 0, 0, \"\"}};\nconst unsigned lift_count_total = 0u;\n"
    "const LiftPause lift_pauses[] = {{0, 0}};\nconst unsigned lift_pause_total = 0u;\n"
    "const LiftLeftover lift_leftovers[] = {{0, 0, 0, 0, 0, \"\"}};\nconst unsigned lift_leftover_total = 0u;\n")
endif()

target_sources(stage PRIVATE "${temple}/lift.c" "${lifted}")
# Generated code relies on wrapping 32-bit arithmetic and separate float
# operations, like the MIPS code it replaces.
if(MSVC)
  set(lift_flags /w)
  if(CMAKE_C_COMPILER_ID STREQUAL "Clang")
    list(APPEND lift_flags /clang:-fwrapv /clang:-ffp-contract=off)
  endif()
else()
  set(lift_flags -w -fwrapv -ffp-contract=off)
endif()
# One generated unit of 150,000 lines. GCC needs minutes for it at -O3.
if(NOT MSVC)
  list(APPEND lift_flags -O1)
endif()
set_source_files_properties("${lifted}" DIRECTORY "${temple}" PROPERTIES COMPILE_OPTIONS "${lift_flags}")

if(BUILD_TESTING)
  add_executable(lift_compare ../tests/lift_compare.c)
  target_link_libraries(lift_compare PRIVATE stage)
  aurora_warnings(lift_compare)
  # Private paired machines over whole memory. Needs the owner's image.
  add_executable(lockstep ../tests/lockstep.c)
  target_link_libraries(lockstep PRIVATE stage)
  aurora_warnings(lockstep)
  if(lift_enabled)
    set(fixture "${CMAKE_CURRENT_SOURCE_DIR}/../tests/lift_fixture")
    add_custom_command(OUTPUT fixture/lifted.c
      COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/lift.py" "${fixture}"
              "${CMAKE_CURRENT_BINARY_DIR}/fixture" --cpp "${lift_cpp}"
      DEPENDS lift.py "${fixture}/config/functions.tsv" "${fixture}/config/symbols.ld"
              "${fixture}/src/n64/include/fixture.h" "${fixture}/src/n64/resident/fixture.c"
              "${fixture}/src/n64/resident/fixture_ido.c" "${fixture}/native/lift/leftovers.tsv"
              "${fixture}/src/n64/overlays/temple/fixture_temple.c"
              "${fixture}/src/n64/overlays/wind/fixture_wind.c" VERBATIM)
    add_executable(lift_fixture ../tests/lift_fixture.c "${temple}/lift.c" "${temple}/machine.c"
      "${temple}/context.c" "${temple}/../core/fiber.c" fixture/lifted.c)
    set_source_files_properties(fixture/lifted.c PROPERTIES HEADER_FILE_ONLY ON)
    target_include_directories(lift_fixture PRIVATE "${temple}" ../core ../player ../audio "${CMAKE_CURRENT_BINARY_DIR}/fixture")
    set_source_files_properties(../tests/lift_fixture.c PROPERTIES COMPILE_OPTIONS "${lift_flags}")
    if(NOT WIN32)
      target_link_libraries(lift_fixture PRIVATE m)
    endif()
    add_test(NAME lift_fixture COMMAND lift_fixture)
  endif()
endif()
