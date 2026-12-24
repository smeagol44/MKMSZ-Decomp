find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(n64 "${CMAKE_CURRENT_SOURCE_DIR}/../../src/n64")
# Configure-time projection makes the exact dependency set available to
# Visual Studio, GNU Make and Ninja without globbing the production tree.
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/project.py" "${generated}"
                COMMAND_ERROR_IS_FATAL ANY)
file(STRINGS "${generated}/sources.txt" inputs)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/project.py" "${n64}/include/fighter_image.h" "${n64}/include/palette_slots.h"
    "${n64}/../../config/functions.tsv" "${n64}/resident/render/fighter_decoder.c" ${inputs})
add_library(recovered STATIC media.c engine.c temple.c process.c)
target_include_directories(recovered PUBLIC . PRIVATE "${generated}" "${n64}/include")
aurora_warnings(recovered)
if(BUILD_TESTING)
  add_executable(process_test ../tests/process.c)
  target_link_libraries(process_test PRIVATE recovered)
  add_test(NAME process COMMAND process_test)
  # Private differential driver, never installed or fed media in CI.
  add_executable(player_trace ../tests/poses.c)
  target_link_libraries(player_trace PRIVATE recovered)
  aurora_warnings(player_trace)
  add_executable(player_test ../tests/player.c)
  target_link_libraries(player_test PRIVATE recovered)
  add_test(NAME player COMMAND player_test)
  set_tests_properties(player PROPERTIES TIMEOUT 15)
  add_executable(media_test ../tests/media.c)
  target_link_libraries(media_test PRIVATE recovered)
  add_test(NAME media COMMAND media_test)
  add_executable(temple_test ../tests/temple.c)
  target_include_directories(temple_test PRIVATE . "${generated}" "${n64}/include")
  add_test(NAME temple COMMAND temple_test)
endif()
