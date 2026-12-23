# Delta XIV graphics probes. Builds the media-free Aurora core and links
# research drivers against its stage library. Nothing here is installed,
# packaged or linked into native/.
#
# NATIVE_DIR selects the native tree: the merged one by default, or the
# patched copy that prepare.py writes for the Aurora V reference.
cmake_minimum_required(VERSION 3.24)
project(Delta14 LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(AURORA_APP OFF CACHE BOOL "" FORCE)
set(NATIVE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../native" CACHE PATH "Aurora native tree")
option(AURORA_V "NATIVE_DIR carries aurora-v.patch" OFF)
add_subdirectory("${NATIVE_DIR}" aurora)
add_executable(queue_probe queue_probe.c)
target_include_directories(queue_probe PRIVATE "${NATIVE_DIR}/temple" "${NATIVE_DIR}/player")
target_link_libraries(queue_probe PRIVATE stage)
if(AURORA_V)
  target_compile_definitions(queue_probe PRIVATE AURORA_V)
endif()
aurora_warnings(queue_probe)
