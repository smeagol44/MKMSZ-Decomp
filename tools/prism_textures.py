"""Prism II: PS1 textures and palettes, and the mesh records that use them.

Private inputs, read only. Checks the formats below on every file and prints
counts. It never decodes or writes pixels or colors.

TXD, little endian. Texture count (u32), palette count (u32), then
  texture  u8 u, u8 v, u16 page, u8 width, u8 drawn width, u16 height,
           u16 id, u16 id again, indices, padding to 4 bytes
  palette  u16 colors, u16 id, colors x BGR555
  u32 area count, then seven u16 per area: id, width, height, u, v, page, 0
Page bit 15 marks four-bit indices, otherwise eight-bit. A 256-wide texture
stores its width as one halfword. TSQ is a u32 count, then per frame a u32
four-bit flag, u16 width, height, id, id and the indices, padded to 4 bytes.

Scene face, 36 bytes on both platforms: four corners of s16 x, y, z and a
halfword, then four bytes. On PS1 the first two halfwords hold a texture and
a palette number and the other eight bytes hold four texture coordinates.
"""

import argparse
import struct
from collections import Counter, namedtuple

from layout import require
from prism_assets import CHARACTERS, SCENES, Inputs
from prism_world import DESCRIPTORS

Texture = namedtuple("Texture", "id u v page wide drawn width height at")
Face = namedtuple("Face", "corners first second uv")


def align(offset):
    return (offset + 3) & ~3


def textures(data):
    """(textures, {palette id: colors}, reserved areas). Raises unless the file ends there."""
    count, palettes = struct.unpack_from("<2I", data)
    offset, out, colors = 8, [], {}
    for _ in range(count):
        u, v, page, width, height, ident, again = struct.unpack_from("<2B5H", data, offset)
        require(ident == again, (offset, ident, again))
        width, drawn = (width, width) if width <= 256 else (width & 0xFF, width >> 8)
        wide = not page >> 15
        out.append(Texture(ident, u, v, page & 0x7FFF, wide, drawn, width, height, offset + 12))
        offset = align(offset + 12 + (width * height if wide else (width * height + 1) // 2))
    for _ in range(palettes):
        size, ident = struct.unpack_from("<2H", data, offset)
        require(ident not in colors, ident)
        colors[ident] = size
        offset += 4 + 2 * size
    count, = struct.unpack_from("<I", data, offset)
    areas = [struct.unpack_from("<7H", data, offset + 4 + 14 * i) for i in range(count)]
    require(offset + 4 + 14 * count == len(data), (offset, count, len(data)))
    return out, colors, areas


def sequence(data):
    """Animated texture frames as (id, wide, width, height)."""
    count, = struct.unpack_from("<I", data)
    offset, out = 4, []
    for _ in range(count):
        narrow, width, height, ident, again = struct.unpack_from("<I4H", data, offset)
        require(ident == again and narrow < 2, (offset, narrow, ident, again))
        out.append((ident, not narrow, width, height))
        offset = align(offset + 12 + (width * height // 2 if narrow else width * height))
    require(offset == len(data), (offset, len(data)))
    return out


def faces(data, fmt):
    """Mesh faces. They follow the objects and one 32-byte record per animation step."""
    _, objects, count = struct.unpack_from(fmt + "3I", data)
    steps = (struct.unpack_from(fmt + "h", data, 0x18 + 0x48 * k + 0x3A)[0] for k in range(objects))
    start = 0x18 + 0x48 * objects + 32 * sum(max(0, n) for n in steps)
    out = []
    for k in range(count):
        o = start + 36 * k
        half = struct.unpack_from(fmt + "16h", data, o)
        out.append(Face((half[0:3], half[4:7], half[8:11], half[12:15]), half[3], half[7],
                        data[o + 22:o + 24] + data[o + 30:o + 36]))
    return out


def palette(data, fmt, offset):
    """A fighter palette: u32 count, then that many BGR555 colors. None if it cannot be one."""
    if offset + 4 > len(data):
        return None
    count, = struct.unpack_from(fmt + "I", data, offset)
    if not 0 < count <= 256 or offset + 4 + 2 * count > len(data):
        return None
    return struct.unpack_from(f"{fmt}{count}H", data, offset + 4)


def shapes(mesh):
    """Faces by their set of corners, ignoring winding and start corner."""
    return Counter(tuple(sorted(f.corners)) for f in mesh)


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--rom", required=True, help="clean N64 USA Rev. 0 image")
    parser.add_argument("--ps1", required=True, help="unpacked SLUS-00476 ZIP")
    args = parser.parse_args()
    inp = Inputs(args.rom, args.ps1)
    names = [i.filename for i in inp.zip.infolist()]
    total = Counter()
    banks = {}
    for name in names:
        if name.endswith(".TXD"):
            images, colors, areas = banks[name[:-4]] = textures(inp.ps1(name))
            total.update(files=1, textures=len(images), palettes=len(colors), areas=len(areas))
            total.update("eight-bit" if t.wide else "four-bit" for t in images)
    print("TXD files read to the last byte:", dict(total))
    total = Counter()
    for name in names:
        if name.endswith(".TSQ"):
            frames = sequence(inp.ps1(name))
            total.update(files=1, empty=not frames, frames=len(frames))
            bank = banks.get(name[:-4])
            if bank and frames:
                sizes = {t.id: (t.wide, t.width, t.height) for t in bank[0]}
                total["frames that fit their TXD texture"] += sum(sizes.get(f[0]) == f[1:] for f in frames)
    print("TSQ files read to the last byte:", dict(total))
    from ports import PS, load_ps
    n64, ps1, count = DESCRIPTORS
    a = struct.unpack_from(f">{count}I", inp.rom, n64 - 0x80000000 + 0xC00)
    b = struct.unpack_from(f"<{count}I", load_ps(args.ps1)[0], ps1 - PS)
    files = {k: (inp.n64(i), inp.ps1(k + ".BIN")) for k, i in CHARACTERS.items()}
    total, found = Counter(), {}
    for kind in range(count):
        for name, (n, p) in files.items():
            x, y = palette(n, ">", a[kind]), palette(p, "<", b[kind])
            # The bank is the one where both platforms hold a palette of one size and shape.
            if a[kind] and x and y and len(x) == len(y) > 8 and (
                    sum((c ^ d) & 0x7FFF == 0 for c, d in zip(x, y)) * 2 > len(x)):
                require(kind not in found, (kind, name, found.get(kind)))
                found[kind] = name
                total.update(colors=len(x), equal=sum(c == d for c, d in zip(x, y)))
                total["equal without the top bit"] += sum((c ^ d) & 0x7FFF == 0 for c, d in zip(x, y))
                if x != y:
                    total[name] += sum(c != d for c, d in zip(x, y))
    print("fighter palettes found in one bank on both platforms:", len(found), "of",
          sum(map(bool, a)), dict(total))
    print("stage meshes, faces N64 | PS1, then counts:")
    for stage, ident in SCENES.items():
        n64 = faces(inp.n64(ident), ">")
        lvl = inp.ps1(f"LEVELS/{stage}/{stage}.LVL")
        ps1 = faces(lvl, "<")
        images, colors, _ = banks[f"LEVELS/{stage}/{stage}"]
        sizes = {t.id: t for t in images}
        used, tints = {f.first for f in ps1}, {f.second for f in ps1}
        require((len(used), len(tints)) == struct.unpack_from("<2I", lvl, 12), stage)
        inside = depth = 0
        for f in ps1:
            t = sizes[f.first]
            inside += max(f.uv[0::2]) < t.width and max(f.uv[1::2]) < t.height
            depth += (colors[f.second + 0x80] > 16) == t.wide
        common = sum((shapes(n64) & shapes(ps1)).values())
        print(f"  {stage:8s} {len(n64)} | {len(ps1)}: same corners {common}, PS1 textures {len(used)}, "
              f"palettes {len(tints)}, coordinates inside the texture {inside}, "
              f"palette size fits {depth}")


if __name__ == "__main__":
    main()
