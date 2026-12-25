"""Rope-climb / ledge-hang proof builder v03 (standalone port of v02, 2026-12-25): Reptile, Rayden or
Cyber Smoke, randomizer off,
minimap on, max XP (20000 at each arena setup), with the approved poses:
* rope P28 (8 owner slots): v20 two-arm loop h1,m1,l1,l1,h2,m2,l2,l2; P29 (3 slots): m1,h1,h1;
* ledge S05: phase 1 C,C,C,R,R,C,L,L; loop C,R,R,C,L,L (v4b body, 3-degree wobble about the hand).
Frames are injected as an extra entropy group of the body build; companion stays transparent.
Anchors: rope x = gripping fist, feet 12 px lower than the stance (stock 128 vs 116);
ledge anchor = hand top + (-6, +5) as the stock S05 loop.
Frames come from rope_ledge_frames.py (same folder): the current v24 pipeline, so Rayden gets the
v23 head swap and every fighter the filled legs (v02 ROMs predate both).
Usage: python3 this.py CLEAN.z64 MKT.z64 OUT.z64 --fighter reptile|rayden|cyber-smoke
"""
import argparse, hashlib, sys
from pathlib import Path
import os, runpy
REPO = os.environ.get("MKMSZR_REPO", "/home/claude/MKMSZ-Randomizer")
sys.path.insert(0, os.path.join(REPO, "src"))
from mkmszr.config import RandomizerConfig
from mkmszr.patcher import patch_bytes
from mkmszr.rom import RomImage
from mkmszr.fighter_import import body_build as bb

ap = argparse.ArgumentParser()
ap.add_argument("clean"); ap.add_argument("mkt"); ap.add_argument("output")
ap.add_argument("--fighter", choices=("reptile", "rayden", "cyber-smoke"), required=True)
args = ap.parse_args()
os.environ.setdefault("MKT_ROM", args.mkt)
G = runpy.run_path(str(Path(__file__).with_name("rope_ledge_frames.py")), run_name="rope_ledge_frames")
NAME, FID = {"reptile": ("REPTILE", 19), "rayden": ("RAYDEN", 24), "cyber-smoke": ("SMOKE", 14)}[args.fighter]
G["setup"](NAME, FID)
d, P, rope, info = G["rope_frames"](NAME, FID)
ledge = {f["name"][-1]: f for f in G["ledge_frames"](NAME, FID)}

def frame_dict(f):
    raw, bad = G["to_indices"](f["im"], P)
    assert bad == 0, (f["name"], bad)
    w, h = f["im"].size; stride, eh = bb.align4(w), bb.align2(h)
    padded = bytearray(stride * eh)
    for y in range(h):
        padded[y * stride:y * stride + w] = raw[y * w:(y + 1) * w]
    padded = bytes(padded)
    return dict(w=w, h=h, x=f["x"], y=f["y"], stride=stride, eh=eh, padded=padded,
                blocks=bb.make_blocks(padded, stride, eh), codec="derived")

KEYS = {}
frames = {}
for j, f in enumerate(rope):
    k = ("ropeledge", j); KEYS[f"r{j}"] = k; frames[k] = frame_dict(f)
for j, lab in enumerate("CRL"):
    k = ("ropeledge", 6 + j); KEYS[lab] = k; frames[k] = frame_dict(ledge[lab])

P28 = ["r0", "r1", "r2", "r2", "r3", "r4", "r5", "r5"]
P29 = ["r1", "r0", "r0"]
S05_A = ["C", "C", "C", "R", "R", "C", "L", "L"]
S05_B = ["C", "R", "R", "C", "L", "L"]
WORDS = {}
WORDS.update({0x32C + 12 * k + 8: n for k, n in enumerate(P28)})
WORDS.update({0x394 + 12 * k + 8: n for k, n in enumerate(P29)})
WORDS.update({0x290 + 4 * k: n for k, n in enumerate(S05_A)})
WORDS.update({0x2B4 + 4 * k: n for k, n in enumerate(S05_B)})
SEEN = {}

def hook(body):
    for pos in WORDS:
        assert bb.be32(body.clean_file, pos) in body.stock_shape_set, hex(pos)
    # script shape around the edits is the stock one
    assert bb.be32(body.clean_file, 0x38C) == 1 and bb.be32(body.clean_file, 0x390) == 0x32C
    assert bb.be32(body.clean_file, 0x3B8) == 2 and bb.be32(body.clean_file, 0x2B0) == 0
    assert bb.be32(body.clean_file, 0x2CC) == 1 and bb.be32(body.clean_file, 0x2D0) == 0x2B4
    out = {pos: body.shape_map[KEYS[n]] for pos, n in WORDS.items()}
    SEEN["body"] = body; SEEN["words"] = out
    return out

_orig = bb.build_body
def build_body(desc, clean, mkt, extras, *a, **k):
    if not extras.frames and not extras.script_hooks:
        extras = bb.Extras(frames=frames, sets={"ropeledge": list(frames)}, key_order=["ropeledge"],
                           groups=[["ropeledge"]], script_hooks=[hook])
    return _orig(desc, clean, mkt, extras, *a, **k)
bb.build_body = build_body

clean = Path(args.clean).read_bytes(); mkt_b = Path(args.mkt).read_bytes()
assert hashlib.sha256(clean).hexdigest().startswith("9c18254a")
assert hashlib.sha256(mkt_b).hexdigest().startswith("30efdbe2")
cfg = RandomizerConfig(seed="rope-ledge-v03", fighter=args.fighter, edition_name=NAME,
                       randomizer=False, minimap=True)
base = patch_bytes(clean, cfg, fighter_donor=mkt_b)
rom = bytearray(base.data)
assert "body" in SEEN, "hook did not run"

# max XP: loader stub + lui/addiu/sw before its epilogue (as cryo-overdrive v04)
STUB_ROM, STUB_CAVE, CUR_XP, MAX_XP = 0x9AD84, 0x19C, 0x8011200C, 20000
hi = ((CUR_XP + 0x8000) >> 16) & 0xFFFF
tail = bytes.fromhex("8fbf001027bd001803e0000800000000")
cave = bytes(rom[STUB_ROM:STUB_ROM + STUB_CAVE])
stub_len = cave.find(tail) + len(tail)
assert len(tail) <= stub_len <= 0x50, "unexpected loader stub"
xp = bytes.fromhex(f"3c01{hi:04x}2408{MAX_XP:04x}ac28{CUR_XP & 0xFFFF:04x}")
new_stub = cave[:stub_len - len(tail)] + xp + tail
assert len(new_stub) <= 0x60
assert bytes(rom[STUB_ROM + stub_len:STUB_ROM + len(new_stub)]) == bytes(len(new_stub) - stub_len)
rom[STUB_ROM:STUB_ROM + len(new_stub)] = new_stub

img = RomImage.from_bytes(bytes(rom), require_clean=False)
crc1, crc2 = img.update_header_crc()
out = img.to_bytes()
Path(args.output).write_bytes(out)
body = SEEN["body"]
print(NAME, "lean", round(info["lean"], 1), "feet_off", info["feet_off"])
print("report", {k: (hex(v) if isinstance(v, int) and v > 9999 else v) for k, v in body.report.items() if k != "pattern_merge"})
print("words", {hex(p): hex(w) for p, w in sorted(SEEN["words"].items())})
print(f"CRC1/CRC2 {crc1:08X} / {crc2:08X}")
print("SHA-256", hashlib.sha256(out).hexdigest())

# ---- static checks on the written ROM
f87 = out[bb.FILE87_ROM:bb.FILE87_ROM + bb.FILE87_SIZE]
ng = len(body.groups)
for pos, n in WORDS.items():
    word = bb.be32(f87, pos); assert word == body.shape_map[KEYS[n]], hex(pos)
    dec, mid, w, h = bb.decode_type5(f87, word, ng)
    fr = body.frame_cache[KEYS[n]]
    assert (w, h, dec) == (fr["stride"], fr["eh"], fr["padded"]), hex(pos)
    sub = word + 8; xy = bb.be32(f87, sub + 8); wh = bb.be32(f87, sub + 4)
    assert (bb.s16(xy >> 16), bb.s16(xy & 0xFFFF)) == (fr['x'], fr['y']) and (wh >> 16, wh & 0xFFFF) == (fr['w'], fr['h']), (hex(pos), hex(xy), hex(wh))
comp = {bb.be32(f87, p + 4) for p in range(0x32C, 0x38C, 12)} | {bb.be32(f87, p + 4) for p in range(0x394, 0x3B8, 12)}
print("companion words", [hex(c) for c in comp])
assert out[STUB_ROM:STUB_ROM + len(new_stub)] == new_stub
print("static checks OK: 25 script words decode to the injected frames; stub has the XP store")
