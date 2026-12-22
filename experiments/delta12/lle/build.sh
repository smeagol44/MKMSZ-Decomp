#!/bin/sh
# Build lle_task from pinned external checkouts. Nothing is vendored.
#   CXD4=/path/to/mupen64plus-rsp-cxd4 PRDP=/path/to/parallel-rdp-standalone \
#     sh experiments/delta12/lle/build.sh build/delta12/lle
# cxd4 is built in its plain (non-mupen64plus) plugin mode; include/ holds an
# empty stand-in for the one mupen64plus header it includes regardless.
# Tested with cxd4 2a4a3009 (CC0) and parallel-rdp-standalone 388d70f5 (MIT).
set -eu
OUT=${1:-build/delta12/lle}
HERE=$(cd "$(dirname "$0")" && pwd)
: "${CXD4:?set CXD4}" "${PRDP:?set PRDP}"
mkdir -p "$OUT/obj"
for f in module su vu/vu vu/multiply vu/add vu/select vu/logical vu/divide; do
  o="$OUT/obj/cxd4_$(echo "$f" | tr / _).o"
  cc -O2 -DARCH_MIN_SSE2 -DPLUGIN_API_VERSION=0x0102 -I"$HERE/include" -w -c "$CXD4/$f.c" -o "$o"
done
INC="-I$PRDP/parallel-rdp -I$PRDP/volk -I$PRDP/vulkan -I$PRDP/vulkan-headers/include -I$PRDP/util"
SRC="$(ls "$PRDP"/parallel-rdp/*.cpp)"
for f in buffer buffer_pool command_buffer command_pool context cookie descriptor_set device \
         event_manager fence fence_manager image indirect_layout memory_allocator pipeline_event \
         query_pool render_pass sampler semaphore semaphore_manager shader texture/texture_format; do
  SRC="$SRC $PRDP/vulkan/$f.cpp"
done
for f in arena_allocator logging thread_id aligned_alloc timer timeline_trace_file environment thread_name; do
  SRC="$SRC $PRDP/util/$f.cpp"
done
for s in $SRC; do
  o="$OUT/obj/prdp_$(basename "$(dirname "$s")")_$(basename "$s" .cpp).o"
  [ -f "$o" ] || c++ -O2 -std=c++14 $INC -w -c "$s" -o "$o"
done
cc -O2 $INC -c "$PRDP/volk/volk.c" -o "$OUT/obj/volk.o"
c++ -O2 -std=c++14 $INC -I"$CXD4" -c "$HERE/lle_task.cpp" -o "$OUT/obj/lle_task.o"
c++ "$OUT"/obj/*.o -o "$OUT/lle_task" -pthread -ldl
echo "$OUT/lle_task"
