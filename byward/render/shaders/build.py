#!/usr/bin/env python3
"""Compile scene.hlsl into compiled.h, for Vulkan (SPIR-V) and Direct3D 12
(DXBC, shader model 5.1). Needs glslang, spirv-val and vkd3d-compiler 1.17 or
later on the path, as Fedora 44 packages them. The build itself doesn't need
them, it takes compiled.h as committed.

  build.py           write compiled.h
  build.py --check   fail if compiled.h belongs to another scene.hlsl
"""
from pathlib import Path
import hashlib
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
source, header = here / "scene.hlsl", here / "compiled.h"
# entry point, stage, uniform buffers. In the order of the enum in scene.cpp.
SHADERS = (("quad_vertex", "vert", 1), ("quad_pixel", "frag", 1), ("scale_vertex", "vert", 0), ("scale_pixel", "frag", 1))
stamp = "// scene.hlsl " + hashlib.sha256(source.read_bytes().replace(b"\r\n", b"\n")).hexdigest()

if sys.argv[1:] == ["--check"]:
    if stamp not in header.read_text().splitlines():
        sys.exit("compiled.h is out of date, run byward/render/shaders/build.py")
    print("compiled.h belongs to scene.hlsl")
    sys.exit()


def array(name, data):
    rows = [", ".join(f"0x{b:02x}" for b in data[i:i + 24]) for i in range(0, len(data), 24)]
    return f"alignas(4) const unsigned char {name}[] = {{\n    " + ",\n    ".join(rows) + "};\n"


out = ["// Written by build.py. Don't edit.\n", stamp + "\n", "#pragma once\n#include <cstddef>\n\n",
       "struct CompiledShader {\n    const char *entry;\n    const unsigned char *spirv, *dxbc;\n"
       "    std::size_t spirv_size, dxbc_size;\n    unsigned pixel, uniforms;\n};\n\nnamespace {\n"]
table = []
with tempfile.TemporaryDirectory() as folder:
    for entry, stage, uniforms in SHADERS:
        spirv, dxbc = Path(folder, entry + ".spv"), Path(folder, entry + ".dxbc")
        subprocess.run(["glslang", "-D", "-V", "-Os", "-S", stage, "-e", entry, "--target-env", "vulkan1.0", "-o", spirv, source],
                       check=True, stdout=subprocess.DEVNULL)
        subprocess.run(["spirv-val", "--target-env", "vulkan1.0", spirv], check=True)
        profile = ("vs" if stage == "vert" else "ps") + "_5_1"
        subprocess.run(["vkd3d-compiler", "-x", "hlsl", "-b", "dxbc-tpf", "-p", profile, "-e", entry, "-o", dxbc, source], check=True)
        out += [array(entry + "_spirv", spirv.read_bytes()), array(entry + "_dxbc", dxbc.read_bytes())]
        table.append(f'    {{"{entry}", {entry}_spirv, {entry}_dxbc, sizeof {entry}_spirv, sizeof {entry}_dxbc, '
                     f'{int(stage == "frag")}, {uniforms}}}')
out += ["const CompiledShader scene_shaders[] = {\n", ",\n".join(table), "};\n}\n"]
header.write_text("".join(out))
print(f"{header.name}: {header.stat().st_size} bytes")
