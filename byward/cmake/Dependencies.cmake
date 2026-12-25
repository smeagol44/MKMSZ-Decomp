# The audited builds of the libraries behind byward_desktop.
include(FetchContent)
if(BYWARD_SYSTEM_SDL)
  find_package(SDL3 3.4 CONFIG REQUIRED GLOBAL)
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
  set(BYWARD_SDL_SOURCE "${sdl3_SOURCE_DIR}" CACHE INTERNAL "")
endif()

# ImGui has no upstream CMake project. Use its two matching SDL3 backends.
FetchContent_Declare(imgui
  URL https://codeload.github.com/ocornut/imgui/tar.gz/1ddd7ee13d12cf2663ca175141e38398fab39711
  URL_HASH SHA256=746b8d9c2e5c636cb539b5495db4085b58bf724ec6d3f91d4a2dd2e02780196f)
FetchContent_MakeAvailable(imgui)
set(BYWARD_IMGUI_SOURCE "${imgui_SOURCE_DIR}" CACHE INTERNAL "")
add_library(byward_imgui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlgpu3.cpp)
target_include_directories(byward_imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(byward_imgui PUBLIC SDL3::SDL3)

# Header-only SVG reader.
FetchContent_Declare(nanosvg
  URL https://codeload.github.com/memononen/nanosvg/tar.gz/239e102ec2c691f2902e20ace2ed36ee4a35cfe6
  URL_HASH SHA256=2bc68bdb518d7800252042e5cad50a0ab321596f0cbf49ef2a752926329063d2
  SOURCE_SUBDIR none)
FetchContent_MakeAvailable(nanosvg)
set(BYWARD_NANOSVG_SOURCE "${nanosvg_SOURCE_DIR}" CACHE INTERNAL "")

# TLS for byward_net, used under the Apache License 2.0. The release has its
# generated files in it, so its own build isn't needed.
FetchContent_Declare(mbedtls
  URL https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.8/mbedtls-3.6.8.tar.bz2
  URL_HASH SHA256=bc54b818e87f49c0b3281dd85d24adaede0e63b4e822e3fbd49c005a38b9595b
  SOURCE_SUBDIR none)
FetchContent_MakeAvailable(mbedtls)
set(BYWARD_MBEDTLS_SOURCE "${mbedtls_SOURCE_DIR}" CACHE INTERNAL "")
file(GLOB mbedtls_files "${mbedtls_SOURCE_DIR}/library/*.c")
add_library(byward_mbedtls STATIC ${mbedtls_files})
target_include_directories(byward_mbedtls SYSTEM PUBLIC "${mbedtls_SOURCE_DIR}/include" PRIVATE "${mbedtls_SOURCE_DIR}/library")
if(WIN32)
  target_link_libraries(byward_mbedtls PUBLIC ws2_32 bcrypt)
endif()
