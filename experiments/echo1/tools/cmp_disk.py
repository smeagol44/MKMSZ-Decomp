#!/usr/bin/env python3
"""Compare SDL's disk-driver file with the post-mix copy. usage: cmp_disk.py <run_dir>"""
import os, sys
import numpy as np
d = sys.argv[1]
a = np.fromfile(os.path.join(d, "sdl_disk.raw"), np.float32)
b = np.fromfile(os.path.join(d, "out.f32"), np.float32)
n = min(len(a), len(b))
diff = np.nonzero(a[:n] != b[:n])[0]
if len(a) == len(b) and len(diff) == 0:
    print("identical")
else:
    first = int(diff[0]) // 8 if len(diff) else None
    print(f"DIFFERENT disk_frames={len(a)//8} postmix_frames={len(b)//8} "
          f"differing_values={len(diff)} first_differing_frame={first}")
