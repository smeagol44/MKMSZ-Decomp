"""Construct the verified task prefix and IMEM load descriptors from the map."""

import struct

from layout import require


def graphics(regions):
    by_name = {r.name: r for r in regions}
    initial = by_name["rsp_gfx_initial"]
    data = by_name["rsp_gfx_data_window"]
    # Task transfer sizes are independent of individual overlay extents.
    task = struct.pack(
        ">8I", 1, 0, by_name["rsp_boot"].vma, 0, initial.vma, 4096, data.vma, 2048
    )
    descriptors = bytearray()
    end = initial.start
    for name, dest in (
        ("initial", 0x1080),
        ("0", 0x1000),
        ("1", 0x18C0),
        ("2", 0x18C0),
        ("3", 0x18C0),
    ):
        r = by_name["rsp_gfx_" + name]
        size = r.end - r.start
        require(r.start == end and size > 0 and dest + size <= 0x2000, r)
        descriptors.extend(struct.pack(">IHH", r.start - initial.start, size - 1, dest))
        end = r.end
    require(end == by_name["post_rsp"].start, "unclassified gap")
    return {"resident_data_1": (8, task), data.name: (0, bytes(descriptors))}
