#!/usr/bin/env python3
"""Convert a 320x240 RGBA5551 console framebuffer to PNG (Pillow) or PPM."""
import argparse
import struct
from pathlib import Path

W, H = 320, 240


def decode(data):
    """Return a list of (r, g, b) bytes for each pixel, expanding 5-bit channels."""
    pixels = []
    for (c,) in struct.iter_unpack(">H", data[: W * H * 2]):
        r, g, b = c >> 11 & 31, c >> 6 & 31, c >> 1 & 31
        pixels.append((r << 3 | r >> 2, g << 3 | g >> 2, b << 3 | b >> 2))
    return pixels


def save(pixels, path, scale=1):
    path = Path(path)
    try:
        from PIL import Image
        img = Image.new("RGB", (W, H))
        img.putdata(pixels)
        if scale > 1:
            img = img.resize((W * scale, H * scale), Image.NEAREST)
        img.save(path)
    except ImportError:
        path = path.with_suffix(".ppm")
        path.write_bytes(b"P6 %d %d 255\n" % (W, H) + bytes(v for p in pixels for v in p))
    return path


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("framebuffer", type=Path)
    ap.add_argument("image", type=Path)
    ap.add_argument("--scale", type=int, default=2)
    args = ap.parse_args()
    print(save(decode(args.framebuffer.read_bytes()), args.image, args.scale))


if __name__ == "__main__":
    main()
