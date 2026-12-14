#!/usr/bin/env bash
# Compile only the offline analyzer, without media/runtime dependencies.
set -eu
out="$PWD/build/psx-analyze"
core=$(realpath "$2")
mkdir -p build
cd "$1/recompiler"
g++ -std=c++20 -O1 -Iinclude -Isrc -I../runtime/include -Ilib/fmt/include -Ilib/toml11 \
    -I"$core/include" "$core/src/mips_decoder.cpp" \
    src/{ps1_exe_parser,mips_decoder,function_analysis,analysis_db,bios_call_names,analysis_export,widescreen_scan,main_analyze}.cpp \
    lib/fmt/src/format.cc -o "$out"
