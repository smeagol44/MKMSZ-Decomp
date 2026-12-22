#!/bin/sh
# Build rt64_task against a pinned RT64 checkout (MIT). Nothing is vendored.
#   RT64=/path/to/rt64 sh experiments/delta12/rt64/build.sh build/delta12/rt64
# Tested with rt64 d9817c68 (submodules recursive), GCC 13.3, CMake 3.28, Ninja,
# and Ubuntu 24.04 packages libsdl2-dev libx11-dev libxrandr-dev libgtk-3-dev.
# Running needs an X server (Xvfb is enough) and a Vulkan driver (Mesa llvmpipe
# works for function, not for performance).
set -eu
OUT=${1:-build/delta12/rt64}
HERE=$(cd "$(dirname "$0")" && pwd)
: "${RT64:?set RT64 to an RT64 checkout with submodules}"
B="$OUT/rt64-build"
cmake -S "$RT64" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=Release -DRT64_STATIC=ON >/dev/null
cmake --build "$B" --parallel "${JOBS:-4}"
S="$RT64/src"
c++ -O2 -std=gnu++17 -DFFX_GCC -DHLSL_CPU -DIMGUI_IMPL_VULKAN_NO_PROTOTYPES \
  -I"$S" -I"$S/contrib" -I"$S/contrib/plume" -I"$S/contrib/imgui" -I"$S/contrib/hlslpp/include" \
  -I"$S/contrib/mupen64plus-core/src/api" -I"$S/contrib/nativefiledialog-extended/src/include" \
  -I"$B/src" -I"$S/contrib/re-spirv/external/SPIRV-Headers/include" -I"$S/contrib/zstd/lib" \
  -I"$S/contrib/plume/contrib/volk" -I"$S/contrib/plume/contrib/Vulkan-Headers/include" \
  -I"$S/contrib/plume/contrib/VulkanMemoryAllocator/include" -isystem /usr/include/SDL2 \
  "$HERE/rt64_task.cpp" -o "$OUT/rt64_task" \
  "$B/rt64.a" "$B/src/contrib/plume/libplume.a" "$B/src/contrib/re-spirv/libre-spirv.a" \
  "$B/src/contrib/nativefiledialog-extended/src/libnfd.a" "$B/src/contrib/zstd/build/cmake/lib/libzstd.a" \
  -lSDL2 -lX11 -lXrandr $(pkg-config --libs gtk+-3.0) -lpthread -ldl
echo "$OUT/rt64_task"
