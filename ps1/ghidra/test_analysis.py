"""Original synthetic fixtures. No user inputs required by the unit or smoke tests."""
import argparse
import hashlib
import io
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

import psx_analysis as a

def fixture(root):
    # SPDX-License-Identifier: CC0-1.0 -- original MIPS instructions for test only.
    base, stage = 0x80010000, 0x80130FF8
    payload = bytearray(0x800)
    entry = [0x27bdfff0, 0xafbf000c, 0x0c004010, 0,
             0x8fbf000c, 0, 0x27bd0010, 0x03e00008, 0]
    leaf = [0x24820007, 0x03e00008, 0]
    struct.pack_into("<9I", payload, 0, *entry)
    struct.pack_into("<3I", payload, 0x40, *leaf)
    hdr = bytearray(0x800)
    hdr[:8] = b"PS-X EXE"
    struct.pack_into("<10I", hdr, 0x10, base, 0, base, len(payload), 0, 0, 0, 0, 0x801ffff0, 0)
    region = b"Sony Computer Entertainment Inc. for North America area"
    hdr[0x4c:0x4c+len(region)] = region
    data = bytes(hdr + payload)
    inp = root / "fixture"
    inp.mkdir()
    def write(file, data, **kw):
        (inp/file).parent.mkdir(parents=True, exist_ok=True)
        (inp/file).write_bytes(data)
        return dict(file=file,size=len(data),sha256=a.digest(data),**kw)
    e = write("fixture.exe",data,base=hex(base),payload=len(payload),entry=hex(base),
              stack="0x801FFFF0",gp_runtime="0x0",lba=0)
    overlays = []
    for name, imm in (("bridge",7),("earth",9)):
        # A leading data word is not an entry; two banks have distinct bytes at same VA.
        code = struct.pack("<4I",stage+4,0x24820000|imm,0x03e00008,0)
        overlays.append(write(f"{name}.ovr",code,scope=name,base=hex(stage),
                              table_bytes=4,entries=[hex(stage+4)],lba=2+len(overlays)))
    m = dict(exe=e,overlays=overlays,revision="SYNTHETIC",platform="PS1")
    man = root/"fixture.json"; man.write_text(json.dumps(m))
    return inp,man,m

class Unit(unittest.TestCase):
    def test_header_and_digest_gate(self):
        with tempfile.TemporaryDirectory() as tmp:
            inp,_,m=fixture(Path(tmp))
            e=m["exe"]; raw=(inp/e["file"]).read_bytes()
            self.assertEqual(a.header(raw)["entry"],0x80010000)
            self.assertEqual(a.checked(raw,e),raw)
            with self.assertRaises(ValueError): a.checked(raw[:-1]+b"\xff",e)
            with self.assertRaises(ValueError): a.header(raw[:-1])
            with self.assertRaises(ValueError): a.source_files(inp/e["file"],m,a.records(m))
    def test_wiki_landmarks(self):
        m=json.loads(a.DEFAULT.read_text())
        result=a.wiki_metadata(m,0x80010000)
        self.assertEqual(result["landmarks"][0]["kind"],"data_anchor")
        self.assertEqual(result["landmarks"][0]["file_offset"],0x800)
        row=a.wiki_metadata(m,0x80012F2C)["landmarks"][0]
        self.assertEqual(row["query_offset"],4)
        self.assertEqual(row["size"],207*4)
        self.assertEqual(a.wiki_metadata(m,0x80013264)["landmarks"][0]["va"],"0x80013264")
        row=a.wiki_metadata(m,0x800D8150)["landmarks"][0]
        self.assertIsNone(row["file_offset"])
        self.assertEqual(row["storage"],"runtime_ram")
        row=a.wiki_metadata(m,0x800D7DC4)["landmarks"][0]
        self.assertEqual(row["storage"],"file_backed_startup_cleared")
        self.assertEqual(a.wiki_metadata(m,0x80049530)["landmarks"][0]["evidence"],"wiki_candidate")
        self.assertEqual(a.wiki_metadata(m,0x80130FF8)["landmarks"],[])
        self.assertEqual(len(a.wiki_metadata(m)["landmarks"]),63)
        with self.assertRaises(ValueError): a.wiki_metadata(m,-1)
        with self.assertRaises(ValueError): a.wiki_metadata({**m,"revision":"SYNTHETIC"})
    def test_track_read_and_reject(self):
        # Tiny Mode 2 Form 1 synthetic sectors; no ECC claim or need for a disc.
        raw=bytes((n%251 for n in range(2049)))
        item=dict(file="demo",size=len(raw),sha256=a.digest(raw),lba=1)
        def sec(data):
            return b"\0"+b"\xff"*10+b"\0"+b"\0\0\0\x02"+b"\0"*8+data.ljust(2048,b"\0")+b"\0"*280
        track=sec(b"x")+sec(raw[:2048])+sec(raw[2048:])
        m={"track":{"size":len(track),"sha256":a.digest(track)}}
        self.assertEqual(a.track_files(io.BytesIO(track),m,[item])["demo"],raw)
        forged=track[:-1]+b"\x01"
        with self.assertRaises(ValueError): a.track_files(io.BytesIO(forged),m,[item])
        with self.assertRaises(ValueError): a.track_files(io.BytesIO(track[:-1]),m,[item])

def smoke():
    with tempfile.TemporaryDirectory(prefix="psx-ghidra-fixture-") as tmp:
        root=Path(tmp)
        inp,man,m=fixture(root)
        work=root/"work"
        cmd=[sys.executable,str(a.HERE/"psx_analysis.py"),"--manifest",str(man),"--work",str(work)]
        def run(*args):
            return subprocess.check_output([*cmd,*map(str,args)],text=True)
        run("prepare",inp)
        for scope in ("resident","bridge","earth"):
            run("analyze",scope,"--timeout",120,"--cpus",2)
        result=json.loads(run("query","resident","0x80010000","0x80010040"))
        assert all(x["status"]=="exact_entry" for x in result), result
        assert all(x["function"]["decompile"]["complete"] for x in result)
        assert any(e["to"]["va"]=="0x80010040" for e in result[0]["function"]["calls"])
        assert any(e["from"]["va"]=="0x80010008" for e in result[1]["function"]["callers"])
        stage_results=[]
        for scope in ("bridge","earth"):
            meta=json.loads(run("info",scope))
            assert any(b["name"]=="stage_"+scope+"_table" and not b["execute"] for b in meta["blocks"])
            q=json.loads(run("query",scope,"0x80130ffc"))[0]
            assert q["status"]=="exact_entry" and q["function"]["decompile"]["complete"]
            assert q["function"]["identity"]["image"]==scope
            assert q["function"]["identity"]["file_offset"]==4
            stage_results.append(q["function"]["disassembly"])
        assert stage_results[0] != stage_results[1]
        print("Synthetic headless + PyGhidra smoke passed (two banks at identical VA).")

if __name__=="__main__":
    if "--smoke" in sys.argv:
        smoke()
    else:
        unittest.main()
