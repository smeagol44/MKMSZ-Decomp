"""Check the stock 80002588 -> 80019C24 tree layout and shift domain in memory."""
import argparse
from struct import unpack_from

from layout import read_rom, require, rows
from packages import decode

# Constant first-input file IDs at the 15 direct calls to 80002588.
SCENES = {
    "stage_start": "61 31 52 7B 82 70 76 4A 36 3D",
    "stage_start_boss_rooms": "3D 28 59 2E",
    "stage_start_fortress": "44 6B 68",
    "scene_load_auxiliary_model": "56",
}
FRAME_SIZE = {0xAABBCCDD: 32, 0xAABBCCDE: 18}


def check_scene(scene):
    magic, objects, faces = unpack_from(">III", scene)
    frames = extras = 0
    # The shared mesh and shared color indices are independent.
    for i in range(objects):
        obj = 24 + 72 * i
        frames += max(0, unpack_from(">h", scene, obj + 0x3A)[0])
        if not unpack_from(">I", scene, obj + 0x40)[0]:
            extras += unpack_from(">I", scene, obj)[0]
    tree = 24 + 72 * objects + FRAME_SIZE[magic] * frames + 36 * faces + 16 * extras
    depth, _, left, bottom, right, top = unpack_from(">6i", scene, tree)
    require(tree % 4 == 0, "unaligned tree")
    require(1 <= depth < 32, "depth or depth - 1 outside the MIPS shift domain")
    # Each midpoint remains inside its interval, so no later difference grows.
    for span in (right - left, top - bottom):
        require(0 <= span < 2**31, "inverted or overflowing interval")
    table = tree + 24
    indices = table + 4 * (1 << depth)
    require(indices <= len(scene), "truncated leaf table")
    refs = largest = 0
    for pos in range(table, indices, 4):
        packed = unpack_from(">I", scene, pos)[0]
        count = packed >> 24
        if not count:  # Some empty leaves carry an out-of-range offset.
            continue
        start = indices + 2 * (packed & 0xFFFFFF)
        require(start + 2 * count <= len(scene), "truncated object list")
        ids = unpack_from(f">{count}h", scene, start)
        require(min(ids) >= 0 and max(ids) < objects, "invalid object index")
        refs += count
        largest = max(largest, count)
    return depth, refs, largest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    pending = {file_id for group in SCENES.values() for file_id in group.split()}
    print("file depth references max_count")
    for row in rows("config/files.tsv"):
        file_id = row["id"]
        if file_id not in pending:
            continue
        data = rom[int(row["start"], 16):int(row["end"], 16)]
        if row["flag"] == "1":
            data = decode(data)[0]
        print(file_id, *check_scene(data))
        pending.remove(file_id)
    require(not pending, f"missing scenes {sorted(pending)}")


if __name__ == "__main__":
    main()
