#!/usr/bin/env bash
# Linux x86-64. The static cc1 also needs i386 execution or qemu-i386.
set -eu
mkdir -p .toolchain
cd .toolchain
fetch() {
    curl -fLsS --retry 3 "https://github.com/decompals/mips-$1/releases/download/main/$1-linux.tar.gz" -o "$1.tar.gz"
    echo "$2  $1.tar.gz" | sha256sum -c -
    tar -xzf "$1.tar.gz" "$3"
}
fetch gcc-2.7.2 ff3e299c1d952c0a5cb39f7790a208d0c547cf93986eb5607f820c935cedc288 cc1
fetch binutils-2.6 405a7ddb29a0b2eb472b167e8f15472223df1eff3093a5ff31d6e545d3a6c670 as
mkdir -p ido
curl -fLsS --retry 3 https://github.com/decompals/ido-static-recomp/releases/download/v1.5/ido-5.3-recomp-linux.tar.gz -o ido.tar.gz
echo "dfe8a66686299d004cef1494454d059db7a95b2a83f3ccfcaccada2c2505a0dc  ido.tar.gz" | sha256sum -c -
tar -xzf ido.tar.gz -C ido
