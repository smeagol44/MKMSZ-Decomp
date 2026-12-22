#!/bin/sh
# Build lus_task against a pinned libultraship checkout (MIT). Nothing is vendored.
#   LUS=/path/to/libultraship SDL3_PREFIX=/path/to/sdl3/install \
#     sh experiments/delta12/lus/build.sh build/delta12/lus
# Tested with libultraship 759b1340, SDL 3 built from the commit native/ pins
# (4efb4a0d), GCC 13.3 and Ubuntu 24.04 packages libzip-dev zipcmp zipmerge
# ziptool nlohmann-json3-dev libtinyxml2-dev libspdlog-dev libfmt-dev libgl-dev.
# libultraship's configure downloads stb_image.h without a hash check; behind
# a proxy that refuses it, the file is left empty and the build fails later.
# Set STB_IMAGE to a stb_image.h (for example /usr/include/stb/stb_image.h from
# libstb-dev) to supply it.
set -eu
OUT=${1:-build/delta12/lus}
HERE=$(cd "$(dirname "$0")" && pwd)
: "${LUS:?set LUS}" "${SDL3_PREFIX:?set SDL3_PREFIX}"
B="$OUT/lus-build"
cmake -S "$LUS" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$SDL3_PREFIX" \
  -DNON_PORTABLE=ON >/dev/null
if [ -n "${STB_IMAGE:-}" ]; then cp "$STB_IMAGE" "$B/_deps/stb/stb_image.h"; fi
cmake --build "$B" --parallel "${JOBS:-4}"
DEFS=$(awk '/libultraship.dir\/fast\/interpreter.cpp.o:/{f=1} f&&/DEFINES/{sub(/^  DEFINES = /,""); print; exit}' "$B/build.ninja")
eval c++ -O2 -std=gnu++20 -w $DEFS \
  -I"$B/src" -I"$LUS/src" -I"$LUS/include" -I"$B/_deps/imgui-src" -I"$B/_deps/imgui-src/backends" \
  -I"$B/_deps/stb" -I"$B/_deps/threadpool-src/include" -I"$SDL3_PREFIX/include" \
  -I"$B/_deps/prism-src" -I"$B/_deps/prism-src/lib" -I"$B/_deps/prism-src/src" \
  "$HERE/lus_task.cpp" -o "$OUT/lus_task" \
  "$B/src/libultraship.a" "$B/libImGui.a" "$B/_deps/prism-build/libprism.a" "$B/libmonocypher.a" "$B/libstb.a" \
  -L"$SDL3_PREFIX/lib" -Wl,-rpath,"$SDL3_PREFIX/lib" -lSDL3 -lGL -lzip -ltinyxml2 -lspdlog -lfmt -lpthread -ldl
mkdir -p "$OUT/shaders/shaders/opengl"
cp "$LUS/src/fast/shaders/opengl/default.shader.glsl" "$OUT/shaders/shaders/opengl/"
echo "$OUT/lus_task (shader folder archive: $OUT/shaders)"
