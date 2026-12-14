"""Read-only comparison of two independent machine-code images (no host port required)."""
import argparse
import json
import struct
import subprocess
import tomllib
import zipfile
from collections import Counter
from pathlib import Path

import rabbitizer as rz
from rapidfuzz import process
from rapidfuzz.distance import Levenshtein

from layout import DELTA, OUT, audit_code, digest, layout, read_rom, require, rows

EXE = "SLUS_004.76"
PS_SHA = "45a937ac7785af328ae90cba37924b7b7c423ef01c28c116f193e1c1c0d0f1cd"
PS = 0x80010000
OVR = 0x80130FF8
ENTRY = 0x80090E70
JR = 0x03E00008


def words(data, endian):
    return struct.unpack(f"{endian}{len(data)//4}I", data[:len(data)//4*4])


def jal_targets(seq):
    return {0x80000000 | ((w & 0x3FFFFFF) << 2) for w in seq if w >> 26 == 3}


def load_ps(path):
    with zipfile.ZipFile(path) as z:
        require(b"cdrom:\\SLUS_004.76" in z.read("SYSTEM.CNF"), "wrong boot path")
        raw = z.read(EXE)
        require(digest(raw) == PS_SHA and raw.startswith(b"PS-X EXE"), "wrong EXE")
        require(struct.unpack_from("<4I", raw, 16) == (ENTRY, 0, PS, len(raw)-2048), "header")
        require(struct.unpack_from("<I", raw, 48)[0] == 0x801FFFF0, "stack")
        ov = {p: z.read(p) for p in z.namelist() if p.endswith(".OVR")}
    payload = raw[2048:]
    markers = [i for i in range(0, len(payload)-7, 4)
               if payload[i:i+2] == b"Ps" and payload[i+6:i+8] == b"\x40\x00"]
    require(len(markers) == 11, "unexpected PsyQ marker count")
    return payload, ov


def profile(root, exe, overlays):
    """Consume public project metadata locally. Don't promote its guesses to names."""
    cfg = tomllib.loads((root/"game.toml").read_text())["game"]
    require(cfg["id"] == "SLUS-00476" and int(cfg["load_address"], 0) == PS
            and int(cfg["entry_pc"], 0) == ENTRY and int(cfg["text_size"], 0) == len(exe),
            "game.toml")
    aot = json.loads((root/"aot/overlays.json").read_text())
    checked = 0
    for check in aot["checks"]:
        if check["method"] == "adjacent_files":
            continue  # no sectors in the unpacked ZIP
        require(check["method"] == "words" and check["file"] == EXE
                and int(check["base"], 0) == PS and int(check["file_offset"], 0) == 2048, check)
        for address, value in check["values"].items():
            require(struct.unpack_from("<I", exe, int(address, 0)-PS)[0] == int(value, 0), address)
            checked += 1
    require(checked == 21, checked)
    images = {}
    for group in aot["images"]:
        require(group["method"] == "fixed_address_extents", "unknown image")
        item, = group["extents"]
        raw = overlays[item["file"]]
        require(int(item["load_addr"], 0) == OVR and item["size"] == len(raw)
                and item["sha256"] == digest(raw), item["file"])
        start = 0
        for exclude in item.get("excluded_ranges", []):
            lo, hi = [int(exclude[k], 0) - OVR for k in ("start", "end")]
            require(lo == 0 and hi < len(raw) and digest(raw[lo:hi]) == exclude["sha256"],
                    "bad leading table")
            start = hi
        entries = {int(x, 0) for x in item["entries"]}
        require(all(OVR+start <= pc < OVR+len(raw) and not pc%4 for pc in entries), entries)
        images[item["file"]] = (start, entries)
    require(len(images) == len(overlays) == 8, "overlay count")
    seed = {int(line.split("#")[0], 0) for line in (root/"seeds/ghidra_funcs.txt").read_text().splitlines()
            if line.split("#")[0].strip()}
    auto = {x for x in jal_targets(words(exe, "<")) if PS <= x < PS+len(exe)} | {ENTRY}
    symbols = tomllib.loads((root/"symbols.toml").read_text())["func"]
    print("MythologyKombat EXE words", checked, "overlay digests", len(images),
          "seeds", len(seed), "JAL+entry shared", len(seed & auto), "extra", sorted(map(hex, seed-auto)),
          "symbol status", dict(Counter(x["status"] for x in symbols)))
    return seed, images


def candidates(seq, base, seeds):
    # Windows end at the first jr ra + delay slot. These are search units, not a function map.
    starts = seeds | jal_targets(seq) | {base}
    for i, w in enumerate(seq):
        if w == JR:
            starts.add(base + 4*i + 8)
        if w >> 16 == 0x27BD and w & 0x8000:
            starts.add(base + 4*i)
    result = {}
    for pc in sorted(starts):
        if not base <= pc < base+len(seq)*4 or pc % 4:
            continue
        i = (pc-base)//4
        if not seq[i]:
            continue
        try:
            last = seq.index(JR, i, i+512)
        except ValueError:
            continue
        if last+1 >= len(seq):
            continue
        body = seq[i:last+2]
        if any(not rz.Instruction(x).isValid() for x in body):
            continue
        tokens = []
        for w in body:
            if w == 0:
                continue
            op = w >> 26
            # Fold likely branches and ignore rewritten addresses and register allocation.
            token = (64+(w&63) if op == 0 else op-16 if 20 <= op <= 23 else op)
            if op == 9 and (w>>21)&31 == 0:  # literal load
                token = 128 + (w & 0xFFFF)
            tokens.append(chr(token))
        if len(tokens) >= 9:
            result[pc] = "".join(tokens)
    return result


def rank(left, right):
    def best(seq, others):
        return process.extract(seq, others, scorer=Levenshtein.normalized_similarity, limit=2)
    for a, s in left.items():
        if len(right) < 2 or len(left) < 2:
            continue
        (t, score, b), (_, runner, _) = best(s, right)
        if score < .80 or score - runner < .04:
            continue
        (_, _, back), (_, reverse, _) = best(t, left)
        if a == back and score - reverse >= .04:
            yield a, b, round(score, 4), round(score-max(reverse, runner), 4)


def pickup_checks(rom, exe):
    # Compare individual control transfers, including targets, not just mnemonic shapes.
    for i, item in enumerate((1, 6, 3, 2, 4, 5)):
        n = 0x800388FC + 48*i - DELTA
        p = 0x800547CC + 48*i - PS
        a, b = words(rom[n:n+48], ">"), words(exe[p:p+48], "<")
        require(a[3] == 0x24040000 | item and a[4] == 0x2404003B and a[7] == 0x24060040, i)
        require([j for j in range(12) if a[j] != b[j]] == [2, 6], i)
        for j, na, pa in [(2, 0x80075448, 0x8004C0B0), (6, 0x80064C18, 0x800846E4)]:
            require(jal_targets([a[j]]) == {na} and jal_targets([b[j]]) == {pa}, i)


def verify_loaders(rom, exe, overlays):
    nsites = audit_code(rom, layout()[0])
    ps = words(exe, "<")
    sites = []
    for i in range(len(ps)-18):
        if ps[i] != 0x0C021875 or not 0x24040087 <= ps[i-1] <= 0x2404008E:
            continue
        file_id = ps[i-1] & 255
        require(ps[i+10:i+18] == (0x3C108001, 0x8E105134, 0x0C02186F, ps[i-1],
                                    ps[i+1], 0x00403021, 0x0C027CC7, 0x02002021),
                f"unrecognized read/copy pair {i}")
        scope = next(x for x in rows("config/overlays.tsv") if int(x["id"], 16) == file_id+20)
        name = scope["scope"].split("_")[1].upper()
        size = ps[(0x80013264-PS)//4+file_id]
        require(size == len(overlays[f"OVERLAYS/{name}.OVR"]), name)
        sites.append((name, file_id, PS+i*4, nsites[file_id+20]+DELTA))
    require(len(sites) == 9 and len(set(x[0] for x in sites)) == 8, "stage coverage")
    (OUT/"stage_loads.tsv").write_text("stage\tps1_id\tps1_read\tn64_load\n" + "".join(
        f"{s}\t{i:02X}\t{p:08X}\t{n:08X}\n" for s,i,p,n in sites))


def benchmark(pairs):
    expected = rows("config/wiki_pairs.tsv")
    found = dict((n, p) for n, p, _, _ in pairs)
    counts = Counter()
    for row in expected:
        pc = found.get(int(row["n64"], 16))
        category = "absent" if pc is None else "agrees" if pc == int(row["ps1"], 16) else "conflict"
        counts[category] += 1
        row.update(result=category, candidate=hex(pc) if pc else None)
    (OUT/"wiki_pairs.json").write_text(json.dumps(expected, indent=2)+"\n")
    print("Wiki reference pairs", len(expected), dict(counts))


def analyze(rom, archive, root, analyzer=None):
    OUT.mkdir(exist_ok=True)
    exe, overlays = load_ps(archive)
    seeds, extents = profile(root, exe, overlays)
    verify_loaders(rom, exe, overlays)
    detected = None
    if analyzer:
        path = OUT/EXE
        with zipfile.ZipFile(archive) as z:
            path.write_bytes(z.read(EXE))
        subprocess.run([analyzer, path, "--out", OUT/"psx", "--seeds", root/"seeds/ghidra_funcs.txt",
                        "--emit-tsv", OUT/"psx.tsv", "--quiet"], check=True)
        detected = {int(row["addr"], 0): int(row["size"]) for row in rows(OUT/"psx.tsv")
                    if row["confidence"] != "data"}
        print(len(detected), "PSXRecomp starts after excluding data")
        seeds |= detected.keys()
    pickup_checks(rom, exe)
    print("6/6 pickup callbacks agree after byte order and two checked call mappings")
    report = ["scope\tn64\tps1\tsimilarity\tmargin"]
    for r in layout()[0]:
        if r.role != "cpu":
            continue
        if r.name == "global":
            # Restrict PS1 comparison to the game range before the SDK startup cluster.
            ps_start, end = 0x80015EC0, 0x80090E68
            ps_code, extra = exe[ps_start-PS:end-PS], seeds
        else:
            path = "OVERLAYS/" + r.name.removeprefix("overlay_").upper() + ".OVR"
            offset, extra = extents[path]
            ps_start, ps_code = OVR+offset, overlays[path][offset:]
        n = candidates(words(rom[r.start:r.end], ">"), r.vma, set())
        p = candidates(words(ps_code, "<"), ps_start, extra)
        if detected is not None and r.name == "global":
            p = {pc: seq for pc, seq in p.items() if pc in detected}
        pairs = list(rank(n, p))
        if r.name == "global":
            benchmark(pairs)
        print(r.name, len(n), len(p), len(pairs))
        report.extend(f"{r.name}\t{a:08X}\t{b:08X}\t{s:.4f}\t{m:.4f}" for a,b,s,m in pairs)
    (OUT/"candidates.tsv").write_text("\n".join(report)+"\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("archive")
    parser.add_argument("mythology", type=Path)
    parser.add_argument("--analyzer", type=Path)
    args = parser.parse_args()
    analyze(read_rom(args.rom), args.archive, args.mythology, args.analyzer)
