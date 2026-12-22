find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(n64 "${CMAKE_CURRENT_SOURCE_DIR}/../../src/n64")
add_custom_command(
  OUTPUT "${generated}/decoder.inc"
  COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/project.py" "${generated}"
  DEPENDS project.py "${n64}/include/fighter_image.h"
          "${n64}/../../config/functions.tsv" "${n64}/resident/render/fighter_decoder.c"
  VERBATIM)
add_library(recovered STATIC media.c "${generated}/decoder.inc")
target_include_directories(recovered PUBLIC . PRIVATE "${generated}")
aurora_warnings(recovered)
if(BUILD_TESTING)
  add_executable(media_test ../tests/media.c)
  target_link_libraries(media_test PRIVATE recovered)
  add_test(NAME media COMMAND media_test)
endif()
