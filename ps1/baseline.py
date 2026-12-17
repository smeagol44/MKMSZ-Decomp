"""Run from repository root. All generated game material stays under build/."""

import argparse
import hashlib
import struct
import subprocess
import sys
import tomllib
import zipfile
import zlib
from pathlib import Path

from assemble import generate, assemble

sys.path.insert(0, str(Path("tools").resolve()))
from layout import require
from ports import PS_SHA

OUT = Path("build/ps1")
TRACK = "71d0e9785d7326e14b3b3745c739a355c79ddb8b64922b520571b59e465b7054"


def files(track):
    def read(lba, length):
        chunks = []
        for i in range((length + 2047) // 2048):
            track.seek((lba + i) * 2352 + 16)
            block = track.read(2056)
            require(len(block) == 2056 and not block[2] & 32, (lba, i))
            chunks.append(block[8:])
        return b"".join(chunks)[:length]

    def extent(record):
        return struct.unpack_from("<I", record, 2)[0], struct.unpack_from("<I", record, 10)[0]

    def walk(record, prefix):
        data = read(*extent(record))
        pos = 0
        while pos < len(data):
            size = data[pos]
            if not size:
                pos += 2048 - pos % 2048
                continue
            row = data[pos : pos + size]
            pos += size
            if row[33] in (0, 1):
                continue
            name = prefix + row[33 : 33 + row[32]].decode("ascii").split(";")[0]
            if row[25] & 2:
                yield from walk(row, name + "/")
            else:
                yield name, extent(row)

    pvd = read(16, 2048)
    require(pvd[:7] == b"\x01CD001\x01", "PVD")
    return dict(walk(pvd[156:], "")), read


def verify(track, archive, myth):
    known = tomllib.loads((myth / "game.toml").read_text())["prepare_disc"]
    hashes = [hashlib.new(k) for k in ("md5", "sha1", "sha256")]
    crc = 0
    while block := track.read(1 << 20):
        for h in hashes:
            h.update(block)
        crc = zlib.crc32(block, crc)
    require(track.tell() in known["known_sizes"] and hashes[2].hexdigest() == TRACK, "track")
    for key, value in zip(
        ("md5", "sha1", "crc32"), [hashes[0].hexdigest(), hashes[1].hexdigest(), f"{crc:08x}"]
    ):
        require(value in known["known_" + key], key)
    index, read = files(track)
    require(index["SLUS_004.76"] == (23, 821248), "boot extent")
    demo, size = index["OVERLAYS/BRDGDEMO.BIN"]
    require(size == 2048 and index["OVERLAYS/BRIDGE.OVR"][0] == demo + 1, "adjacency")
    print(len(index), "files, bridge demo LBA", demo)
    with zipfile.ZipFile(archive) as z:
        checked = 0
        for info in z.infolist():
            if not info.is_dir() and info.filename != "MOVIES/filelist.txt":
                require(read(*index[info.filename]) == z.read(info), info.filename)
                checked += 1
        print(checked, "unpacked files identical")
    for name, pair in sorted(index.items()):
        if name.endswith(".OVR"):
            print(name, *pair)
    return read(*index["SLUS_004.76"])


def rebuild(raw):
    require(hashlib.sha256(raw).hexdigest() == PS_SHA, "boot hash")
    require(
        struct.unpack_from("<10I", raw, 16)
        == (0x80090E70, 0, 0x80010000, 0xC8000, 0, 0, 0, 0, 0x801FFFF0, 0),
        "header",
    )
    require(not any(raw[0xC8340:]), "BSS overlap")
    source = OUT / "boot.s"
    generate(raw, source)
    rebuilt = assemble(source)
    require(raw == rebuilt, "assembly mismatch")
    exe = OUT / "boot.rebuilt"
    exe.write_bytes(rebuilt)
    print("EXE verified", PS_SHA)
    return exe


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--exe-only", action="store_true", help="use only the unpacked ZIP")
    parser.add_argument("bin", type=Path, nargs="?")
    parser.add_argument("unpacked", type=Path)
    parser.add_argument("myth", type=Path, nargs="?")
    parser.add_argument("--cue", type=Path)
    parser.add_argument("--save-track", action="store_true")
    args = parser.parse_args()
    if args.exe_only:
        if args.bin or args.myth or args.cue or args.save_track:
            parser.error("--exe-only takes only the unpacked ZIP")
        OUT.mkdir(parents=True, exist_ok=True)
        with zipfile.ZipFile(args.unpacked) as archive:
            rebuild(archive.read("SLUS_004.76"))
        return
    if not args.bin or not args.myth:
        parser.error("full-track mode requires BIN, unpacked ZIP and MythologyKombat checkout")
    if args.cue:
        cue = [s.strip() for s in args.cue.read_text().splitlines() if s.strip()]
        name = tomllib.loads((args.myth / "game.toml").read_text())["prepare_disc"]["bin_name"]
        require(cue == [f'FILE "{name}" BINARY', "TRACK 01 MODE2/2352", "INDEX 01 00:00:00"], "cue")
    OUT.mkdir(parents=True, exist_ok=True)
    with args.bin.open("rb") as track:
        raw = verify(track, args.unpacked, args.myth)
        exe = rebuild(raw)
        encoder = OUT / "sectors"
        subprocess.run(
            ["g++", "-std=c++17", "-O3", "-Wall", "-Wextra", "ps1/sectors.cpp", "-o", encoder],
            check=True,
        )
        track.seek(0)
        with subprocess.Popen([encoder, exe], stdin=track, stdout=subprocess.PIPE) as proc:
            digest = hashlib.sha256()
            with (
                (OUT / "track.bin").open("xb") if args.save_track else open("/dev/null", "wb")
            ) as dst:
                while block := proc.stdout.read(1 << 20):
                    digest.update(block)
                    dst.write(block)
            require(proc.wait() == 0 and digest.hexdigest() == TRACK, "disc mismatch")
        print("BIN verified", TRACK)


if __name__ == "__main__":
    main()
