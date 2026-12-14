"""Optional local importer. No checkout or credentials needed for the default build."""
import json
import struct

from layout import BASE, DELTA, OUT, SHA, digest, layout, require, rows


def ingest(rom, repo):
    config = json.loads((repo / "config/mkmsz-usa-rev0.json").read_text())
    require(config["sha256"] == digest(rom) == SHA, "Ghidra target mismatch")

    def table(name):
        return rows(repo / "analysis" / (name + ".tsv"))

    scopes = {r["scope"]: r["sha256"] for r in table("scopes")}
    require(scopes["global"] == SHA, "bad global scope")
    code = {r.name: r for r in layout()[0] if r.role == "cpu"}
    names = {scope: {} for scope in code}
    verified = set()
    for ov in table("overlays"):
        scope = ov["scope"]
        a, e, base, i = (int(ov[k], 0) for k in
                         ("rom_start", "rom_end_exclusive", "runtime_base", "file_id"))
        require((a, e, 0) == struct.unpack_from(">III", rom, 0xA5010 + 12*i)
                and code[scope].start == a and base == BASE
                and scopes[scope] == ov["sha256"] == digest(rom[a:e]), scope)
        verified.add(scope)
    require(verified == set(code) - {"global"}, "missing overlay")
    guards = {(r["scope"], int(r["address"], 0)): bytes.fromhex(r["first16_be_hex"])
              for r in table("overlay_function_guards")}
    catalog = []
    for source in ("functions", "overlay_functions", "globals"):
        for row in table(source):
            scope = row.get("scope", "global")
            pc = int(row["address"], 0)
            if source != "globals":
                region = code[scope]
                a = region.start + pc - region.vma
                require(pc % 4 == 0 and region.start <= a < region.end
                        and pc not in names[scope], (scope, pc))
                if scope != "global":
                    require(guards.pop((scope, pc)) == rom[a:a+16], (scope, pc))
                names[scope][pc] = row["name"]
            else:
                require(0x80000000 <= pc < 0x80800000, pc)
            catalog.append(dict(row, scope=scope, source=source))
    require(not guards, "unused overlay entry guards")
    (OUT/"ghidra.json").write_text(json.dumps(catalog, indent=2)+"\n")
    print("Ghidra:", len(catalog), "records,", sum(map(len, names.values())), "function labels")
    return names
