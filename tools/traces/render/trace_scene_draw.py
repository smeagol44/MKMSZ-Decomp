"""Check scene and layer inputs, then exercise projection and emission in RAM."""
import argparse
from collections import Counter
from functools import lru_cache
from struct import pack, unpack_from

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_S3, UC_MIPS_REG_SP

from engine_contracts import ARGS, Probe, STACK, phys
from layout import read_rom, require, rows
from packages import decode
from scene_leaves import FRAME_SIZE, SCENES, check_scene
from traces.render.trace_texture_table import expected

# Each scene's tile table has the next file ID. None of the five auxiliary
# scenes requests a texture mode. The other twelve have these image banks.
BANKS = dict(zip("28 31 36 3D 44 4A 61 6B 70 76 7B 82".split(),
                 "2B 34 39 40 47 4D 64 6E 73 79 7E 85".split(), strict=True))
AUXILIARY = {"2E", "52", "56", "59", "68"}
LAYERS = {"26": ["2B"], "3B": ["39", "40"], "42": ["47"], "4F": ["4D"],
          "66": ["64"], "80": ["7E", "85"]}
MODES = {1: 1, 2: 0, 4: 3, 8: 2}
TEXTURES = 0x802E83F0
MODE, ALPHA = 0x8009F6F4, 0x8009F704


def projection_bounds(data, size, frames, tree, auxiliary):
    """Bound the stock geometry, including relative poses from 800382DC."""
    objects = range(24, 24 + 72 * size, 72)
    origins = [unpack_from(">3i", data, obj + 12) for obj in objects]
    initial = [unpack_from(">3i", data, obj + 44) for obj in objects]
    poses = [unpack_from(">3i", data, objects.stop + 32 * i + 20) for i in range(frames)]
    camera = unpack_from(">4i", data, tree + 8)
    start = max(abs(v) for point in initial for v in point)
    frame = max((abs(v) for point in poses for v in point), default=0)
    relative = 0
    if poses:
        for origin, axis in zip(zip(*origins), zip(*poses)):
            relative = max(relative, max(map(abs, origin)) + max(axis) - min(axis))
    # Sufficient caller domain, including the view rotation. Each row
    # multiplies three components by signed Q12 halfwords (magnitude <= 8).
    limit = 65536
    require(max(map(abs, camera)) <= limit, "tree extent")
    local = max(start, frame, relative)
    if auxiliary:
        # Scale of at most one, first rotation, then actor position.
        local = 24 * local + limit
    translation = 24 * (local + limit)
    require(translation <= 1 << 22, "translation envelope")
    return start, frame, relative, max(map(abs, camera)), translation


def faces(data, tiles, images, auxiliary):
    """Reconstruct the two independent sharing chains before testing any face."""
    check_scene(data)
    magic, size, total = unpack_from(">III", data)
    refs = []
    frames = meshes = colors = 0
    for i in range(size):
        obj = 24 + 72 * i
        frames += max(0, unpack_from(">h", data, obj + 0x3A)[0])
        count, source = unpack_from(">ii", data, obj)
        share, = unpack_from(">i", data, obj + 0x40)
        require(0 <= 4 * count < 32768, "deduplicated index upper bound")
        first, extra = meshes, colors
        if count and source != -1:
            require(0 <= source < i and count <= refs[source][2], "mesh reference")
            first = refs[source][0]
        else:
            meshes += count
        if share:
            extra = -share
        else:
            colors += count
        refs.append((first, extra, count))
    require(meshes == total, "face extent")
    start = 24 + 72 * size + FRAME_SIZE[magic] * frames
    base = start + total * 36
    entries, = unpack_from(">i", tiles)
    require(4 + 8 * entries <= len(tiles), "tile extent")
    visited = 0
    slots = Counter()
    for first, extra, count in refs:
        if count and extra < 0:
            index = -extra - 1
            require(0 <= index < size and count <= refs[index][2], "color reference")
            extra = refs[index][1]
            require(extra >= 0, "chained color reference")
        for j in range(count):
            tile, = unpack_from(">h", data, start + 36 * (first + j) + 6)
            require(0 <= tile - 0x800 < entries, "biased tile index")
            visited += 1
            if data[base + 16 * (extra + j) + 3] & 2:
                slot, = unpack_from(">h", tiles, 4 + 8 * (tile - 0x800) + 2)
                require(0 <= slot < 0x48C and slot in images, ("texture slot", slot))
                slots[slot] += 1
    require(FRAME_SIZE[magic] == 32, "pose layout")
    tree = base + 16 * colors
    return visited, slots, projection_bounds(data, size, frames, tree, auxiliary)


def files(rom):
    table = {r["id"]: r for r in rows("config/files.tsv")}

    def load(key):
        row = table[key]
        data = rom[int(row["start"], 16):int(row["end"], 16)]
        return decode(data)[0] if row["flag"] == "1" else data

    @lru_cache(None)
    def bank(key):
        calls, _ = expected(load(key), 0, 0)
        images = {args[3] for pc, _, _, args in calls if pc in (0x8001C058, 0x8001C1FC)}
        palettes = {args[2] for pc, _, _, args in calls if pc == 0x8001C6D0}
        return images, palettes

    scenes = {key for group in SCENES.values() for key in group.split()}
    require(scenes - BANKS.keys() == AUXILIARY, "auxiliary group")
    total, slots = 0, Counter()
    limits = []
    for key in sorted(scenes):
        images = bank(BANKS[key])[0] if key in BANKS else set()
        n, active, bounds = faces(load(key), load(f"{int(key, 16) + 1:02X}"),
                                  images, key in AUXILIARY)
        limits.append(bounds)
        total += n
        slots.update(active)
    print(len(scenes), "scenes,", total, "face references,", sum(slots.values()),
          "mode lookups, slot range", min(slots), max(slots))

    print("max |initial|, |frame|, relative bound, |tree|, translation bound",
          *map(max, zip(*limits)))

    counts = Counter()
    for key, banks in LAYERS.items():
        data = load(key)
        offsets = unpack_from(">17I", data)
        for pos, end in zip(offsets, (*offsets[1:], len(data))):
            require(pos >= 68 and pos % 4 == 0, "layer alignment")
            pos += 16
            while True:
                require(pos + 24 <= end, "missing layer terminator")
                if data[pos + 3]:
                    break
                flags, palette, slot = unpack_from(">Ihh", data, pos + 16)
                sel = flags & 15
                require(sel == 0 or sel in MODES, "unrecognized initial selector")
                for image_bank in banks:
                    images, palettes = bank(image_bank)
                    require(0 <= slot < 0x48C and slot in images, ("layer slot", key, slot))
                    if sel:
                        require(128 <= palette < 0x240 and palette in palettes,
                                ("palette clear", key, palette))
                counts[sel] += 1
                pos += 24
    print(len(LAYERS), "layer files, nonterminal pieces by selector", dict(sorted(counts.items())))


def f32(value):
    return unpack_from(">f", pack(">f", value))[0]


def project(vertex, matrix, offset, focal):
    coords = []
    for axis in range(3):
        value = 0
        for i in range(3):
            coeff = matrix[3 * axis + i] / 4096
            value = f32(value + f32(coeff * vertex[i]))
        coords.append(f32(value + offset[axis]))
    x, y, z = coords
    z = max(z, 1)
    factor = f32(focal / z)
    values = (x, y, z, f32(x * factor), f32(y * factor))
    require(all(-(2**31) <= v < 2**31 for v in values), "truncation range")
    return pack(">5H", *(int(v) & 0xFFFF for v in values))


def projection_cases(p):
    """Run the stock setup, transform and arena allocation without stubs."""
    transform, points, base = 0x80300000, 0x80301000, 0x80302000
    cursor = 0x80111ECC
    vertices = ((0, 0, 0), (2, -5, -4), (3, -3, 1), (-11, 5, 2),
                (37, -7, 3), (32767, 32767, 32767), (-32768, -32768, -32768))
    p.cpu.mem_write(phys(points), b"".join(pack(">3h", *v) for v in vertices))
    identity = (4096, 0, 0, 0, 4096, 0, 0, 0, 4096)
    mixed = (2048, -128, 2047, -341, 1024, 128, 0, 0, 2048)
    bound = 1 << 22
    cases = 0
    for matrix, offset in ((identity, (0, 0, 0)), (mixed, (-7, 11, 0)),
                           ((-32768,) * 9, (bound, -bound, -bound))):
        p.cpu.mem_write(phys(transform), pack(">9h2x3i", *matrix, *offset))
        p.run(0x800710F0, args=(transform,))
        p.run(0x80071088, args=(transform,))
        for focal in (200, 256, 400):
            p.run(0x80070804, args=(focal,))
            for count in (0, 1, len(vertices)):
                want = b"".join(project(v, matrix, offset, focal) for v in vertices[:count])
                p.put(cursor, base)
                p.fill(base, 128, 0xCD)
                got, _, _ = p.run(0x8001A3B0, args=(points, count))
                require(got == base + 8 and p.get(cursor) == got + ((len(want) + 7) & ~7),
                        "projected arena bounds")
                require(p.cpu.mem_read(phys(got), len(want)) == want, "projected components")
                require(p.reg(UC_MIPS_REG_SP) == STACK, "projection frame restore")
                cases += 1
    print(cases, "projection cases")


def layer_edges(p):
    """Leave the palette clear live. Stop sprite processing at the band builder."""
    actor, base, pal = 0x80301000, 0x80302000, 0x80303000
    for i in range(4):
        p.put(MODE + 4 * i, 0x100 + i)
        p.put(ALPHA + i, 0x40 + i, 1)
    p.put(actor + 0x98, base)
    p.put(0x80111EA8, base)
    p.put(0x802E73E0 + 4 * 175, pal)
    p.put(TEXTURES + 16 * 700 + 8, 32 << 16 | 24)
    for i in range(17):
        p.put(base + 4 * i, 68 + i * 64)
        p.put(base + 68 + i * 64 + 16 + 3, 1, 1)
    piece = base + 68 + 16
    p.put(piece + 3, 0, 1)
    p.put(piece + 20, (175 + 128) << 16 | 700)
    p.put(piece + 24 + 3, 1, 1)
    observed = []

    def capture(*unused):
        s = p.reg(ARGS[0])
        observed.append((p.get(s), p.get(s + 0x44), p.get(s + 0x42, 1)))

    hook = p.cpu.hook_add(UC_HOOK_CODE, capture, begin=0x8001E578, end=0x8001E578)
    cases = 0
    for x, y in ((-33, 0), (-32, 0), (320, 0), (321, 0),
                 (0, -25), (0, -24), (0, 240), (0, 241)):
        for sel in range(16):
            index = MODES.get(sel, 3)
            p.reg(UC_MIPS_REG_S3, 3)
            p.put(piece + 4, x & 0xFFFFFFFF)
            p.put(piece + 8, y & 0xFFFFFFFF)
            p.put(piece + 16, sel)
            p.put(pal, 0xCAFE, 2)
            observed.clear()
            p.run(0x8001A60C, args=(actor,), stubs={0x8001E578: 0})
            visible = -32 <= x <= 320 and -24 <= y <= 240
            mode = p.get(MODE + index * 4) if sel else 0x0C087008
            alpha = p.get(ALPHA + index, 1) if sel else 255
            want = ((x & 0xFFFF) << 16 | (y & 0xFFFF), mode, alpha)
            require(observed == ([want] if visible else []), ("layer output", x, y, sel))
            require(p.get(pal, 2) == (0 if visible and sel else 0xCAFE), "palette effect")
            require(p.reg(UC_MIPS_REG_SP) == STACK and p.reg(UC_MIPS_REG_S3) == 3, "restore")
            cases += 1
    p.cpu.hook_del(hook)
    print(cases, "layer edge and mode cases")


def clipped_edges(p):
    obj, face, extra = 0x80304000, 0x80304100, 0x80304200
    pts, tiles, node = 0x80304300, 0x80304400, 0x80304500
    cursor, counter, heads = 0x802C1BB8, 0x802E8234, 0x802D0E40
    p.cpu.mem_write(phys(obj), pack(">III", 1, face, extra))
    p.put(extra + 3, 2, 1)
    p.put(tiles + 6, 150, 2)
    p.put(TEXTURES + 16 * 150, 0x40, 2)
    for i in range(4):
        p.put(face + 8 * i, i, 2)
        p.put(pts + 10 * i + 4, 32, 2)
    cases = 0
    # Collapsed quads have exactly zero cross product. The alternate emitter
    # would reject them. Here only the inclusive screen bounds decide.
    for x, y in ((-161, 0), (-160, 0), (160, 0), (161, 0),
                 (0, -121), (0, -120), (0, 120), (0, 121)):
        for i in range(4):
            p.cpu.mem_write(phys(pts + 10 * i + 6), pack(">hh", x, y))
        for count in (998, 999):
            for tile_base in (tiles, 0):
                p.put(face + 6, 0x800 if tile_base else 150, 2)
                for shift in (1, 2, 4):
                    head = heads + 0x58 * (8 >> shift)
                    p.put(cursor, node)
                    p.put(counter, count)
                    p.put(head, 0)
                    p.fill(node, 0x58, 0xCD)
                    p.run(0x8001ACF4, args=(obj, shift, tile_base, pts))
                    visible = abs(x) <= 160 and abs(y) <= 120
                    queued = visible and count < 999
                    require(p.get(node + 0x48, 2) == 0 and p.get(node + 4) == tile_base, "header")
                    require(p.get(node + 0x50) == (p.get(MODE + 8) if visible else 0xCDCDCDCD),
                            "write before limit")
                    require(p.get(head) == (node if queued else 0) and
                            p.get(counter) == count + queued and
                            p.get(cursor) == node + queued * 0x58, "bucket insertion")
                    cases += 1
    print(cases, "clipped face edge, shift and queue cases")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    stock = read_rom(parser.parse_args().rom)
    files(stock)
    projection_cases(Probe(stock))
    layer_edges(Probe(stock))
    clipped_edges(Probe(stock))
