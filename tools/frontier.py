"""Enumerate bounded candidates and quarantine ambiguous extents, by bank."""

import csv
import struct
import argparse
from collections import Counter
from pathlib import Path
from layout import OUT, layout, rows, read_rom, require, digest


def identity(r):
    return r["scope"], r["entry"]


def shape(body):
    return digest(
        bytes(w >> 26 or 64 + (w & 63) for w, in struct.iter_unpack(">I", body))
    )


def slice_at(rom, regions, r):
    scope, start = identity(r)
    reg = regions[scope]
    pc = int(start, 16)
    a = reg.start + pc - reg.vma
    b = a + int(r["bytes"])
    require(
        reg.role == "cpu" and reg.start <= a < b <= reg.end and a % 4 == b % 4 == 0,
        identity(r),
    )
    return rom[a:b]


def classify(r, indirect):
    pc = int(r["entry"], 16)
    n = int(r["bytes"])
    why = r["evidence"].split(",")
    if "system" in why or "context_asm" in why:
        return "system"
    if "match" in why:
        return "maintained"
    if int(r["shared_bytes"]):
        return "shared"
    if int(r["open_edges"]) != indirect:
        return "open"
    if n < 8 or r["ranges"] != f"{pc:08X}-{pc+n:08X}":
        return "fragmented"
    if r["class"] in ("address", "after_return"):
        return r["class"]
    return "bounded"


def write(path, fields, data):
    with path.open("w") as f:
        w = csv.writer(f, delimiter="\t", lineterminator="\n")
        w.writerow(fields.split())
        w.writerows(data)


def plan(rom):
    regions = {r.name: r for r in layout()[0]}
    old = rows("config/queue_task2.tsv")
    entries = rows(OUT / "entries.tsv")
    indirect = Counter(
        identity(e) for e in rows(OUT / "flow.tsv") if e["kind"] == "jalr"
    )
    used = {identity(r) for r in old}
    prior = {shape(slice_at(rom, regions, r)) for r in old}
    for r in rows("config/functions.tsv"):
        r = dict(r, entry=r["start"], bytes=int(r["end"], 16) - int(r["start"], 16))
        prior.add(shape(slice_at(rom, regions, r)))
        used.add(identity(r))
    result = []
    for r in entries:
        key = identity(r)
        reason = classify(r, indirect[key])
        fold = "-"
        if reason in ("bounded", "address", "after_return"):
            family = shape(slice_at(rom, regions, r))
            if key in used or family in prior or "sdk_signature" in r["evidence"]:
                fold = "prior"
            elif reason != "bounded":
                fold = "exploratory"
            else:
                fold = "fresh" if int(family[-8:], 16) % 3 == 1 else "dev"
        result.append((*key, r["bytes"], reason, fold))
    write(OUT / "frontier.tsv", "scope entry bytes tier split", result)
    print(Counter((r[3], r[4]) for r in result))
    return result


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    plan(read_rom(p.parse_args().rom))
