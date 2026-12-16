"""Temporary ROM-free period-compiler pilot. Not an admission test."""
import hashlib
import json
import re
import tempfile
import unittest
from pathlib import Path

import native

ROOT = Path("experiments/task9")
TARGETS = {
    0x800009AC: (156, "4218486b4e704803c479876272c4dbf3c7c05cb57a3060c62a733212ebba79d5"),
    0x8001D754: (156, "fe954636b63eec898f9ae13057223ddc801b9e31fa16db2b3f7df8bd03f0c4e3"),
    0x800710F0: (256, "1289f49270b4aa5947f271ec59cad643854535420e99c6cc6e5eda57e565cee4"),
    0x8000BA60: (160, "0c74392059fc887e62695c655e776e4e9efc3b380dd994ff463d6fe093ca8933"),
    0x8006D204: (388, "6e48beb2779e24fbf88d2e18f004e83302010af101dc7d5dd0f20daef0b57a0a"),
}

def variants(addr, source):
    yield "base", source
    if addr == 0x800009AC:
        yield "ordinary-index", source.replace("volatile int D_80291C00", "int D_80291C00")
    if addr == 0x8001D754:
        yield "per-channel", source.replace(
            "        int r = p->v[i].r * scale;\n        int g = p->v[i].g * scale;\n        int b = p->v[i].b * scale;\n        p->v[i].r = r / 128;\n        p->v[i].g = g / 128;\n        p->v[i].b = b / 128;",
            "        p->v[i].r = (p->v[i].r * scale) / 128;\n        p->v[i].g = (p->v[i].g * scale) / 128;\n        p->v[i].b = (p->v[i].b * scale) / 128;")
    if addr == 0x800710F0:
        yield "store-short-first", source.replace(
            "            float scaled = value * (1.0f / 4096.0f);\n            field_802C1768.m[i][j] = value;",
            "            float scaled;\n            field_802C1768.m[i][j] = value;\n            scaled = value * (1.0f / 4096.0f);")
    if addr == 0x8000BA60:
        yield "common-predicate", source.replace(
            "    if (actor->render & 0x10) {\n        if ((actor->x >> 8) < base + row->entries[0].field0 + margin)\n            return 0;\n    } else {\n        if (base + row->entries[row->count - 1].field0 - margin < (actor->x >> 8))\n            return 0;\n    }\n    return 1;",
            "    int outside;\n    if (actor->render & 0x10)\n        outside = (actor->x >> 8) < base + row->entries[0].field0 + margin;\n    else\n        outside = base + row->entries[row->count - 1].field0 - margin < (actor->x >> 8);\n    return outside ? 0 : 1;")
    if addr == 0x8006D204:
        yield "signed-scale", source.replace(
            "((int)((unsigned)((int)((unsigned)(n) * 112u) >> 8) << 8))",
            "(((n) * 112 >> 8) * 256)")

class Task9Pilot(unittest.TestCase):
    def test_period_probes(self):
        native.OUT.mkdir(parents=True, exist_ok=True)
        rows = native.records()
        stock = Path("config/symbols.ld").read_text()
        defined = set(re.findall(r"^\s*(\w+)\s*=", stock, re.M))
        defined.update(r["name"] for r in rows if r["scope"] == "global")
        extra = "\n".join(line for line in (ROOT / "symbols.ld").read_text().splitlines()
                          if line.split()[0] not in defined) + "\n"
        failed = []
        for addr, (target_len, target_hash) in TARGETS.items():
            unit = f"task9_{addr:08x}"
            name = f"func_{addr:08X}"
            row = {"scope": "global", "name": name, "start": f"{addr:08X}"}
            symbols = native.symbols_for(row, rows) + extra
            for variant, text in variants(addr, (ROOT / (unit + ".c")).read_text()):
                with tempfile.TemporaryDirectory() as d:
                    path = Path(d) / (unit + ".c")
                    path.write_text(text)
                    result = {"entry": name, "variant": variant, "target_len": target_len}
                    try:
                        body = dict(native.compile_unit(unit, "-O2", path))[name]
                        got = native.link(name, body, addr, symbols, "-O2")
                        digest = hashlib.sha256(got).hexdigest()
                        result.update(length=len(got), sha256=digest,
                                      exact=(len(got) == target_len and digest == target_hash))
                    except Exception as exc:
                        result["error"] = str(exc)
                        failed.append((name, variant, str(exc)))
                    print("TASK9_PROBE " + json.dumps(result), flush=True)
        self.assertFalse(failed, failed)
