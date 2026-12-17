#!/usr/bin/env python3
"""Local-only PS-X EXE analysis. No executable, database or output goes into Git."""
import argparse
import csv
import hashlib
import json
import os
import struct
import subprocess
import tomllib
import zipfile
from contextlib import contextmanager
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT = HERE / "manifest.json"

def digest(data):
    return hashlib.sha256(data).hexdigest()

def number(value):
    return int(value, 0) if isinstance(value, str) else int(value)

def header(data):
    if len(data) < 0x800 or data[:8] != b"PS-X EXE":
        raise ValueError("not a PS-X EXE")
    pc, gp, base, size, da, ds, ba, bs, sp, ss = struct.unpack_from("<10I", data, 0x10)
    if size != len(data) - 0x800 or not base <= pc < base + size:
        raise ValueError("invalid payload size or entry")
    return dict(entry=pc, gp=gp, base=base, payload=size, data_base=da,
                data_size=ds, bss_base=ba, bss_size=bs, stack=sp, stack_size=ss)

def checked(data, item):
    if len(data) != item["size"] or digest(data) != item["sha256"]:
        raise ValueError("identity mismatch: " + item["file"])
    return data

def records(manifest):
    return [manifest["exe"], *manifest["overlays"]]

def track_files(stream, manifest, items):
    """Extract only authenticated Mode 2 Form 1 ranges; hash the whole track."""
    h = hashlib.sha256()
    pos = 0
    found = {}
    for item in sorted(items, key=lambda x: x["lba"]):
        target = item["lba"] * 2352
        if target < pos:
            raise ValueError("overlapping track ranges")
        while pos < target:
            chunk = stream.read(min(target - pos, 1024 * 1024))
            if not chunk:
                raise ValueError("truncated track")
            h.update(chunk)
            pos += len(chunk)
        data = bytearray()
        for _ in range((item["size"] + 2047) // 2048):
            sec = stream.read(2352)
            if (len(sec) != 2352 or sec[:12] != b"\0"+b"\xff"*10+b"\0"
                    or sec[15] != 2 or sec[16:20] != sec[20:24] or sec[18] & 0x20):
                raise ValueError("expected Mode 2 Form 1 sector")
            pos += 2352
            h.update(sec)
            data.extend(sec[24:2072])
        found[item["file"]] = checked(bytes(data[:item["size"]]), item)
    while chunk := stream.read(1024 * 1024):
        pos += len(chunk)
        h.update(chunk)
    if pos != manifest["track"]["size"] or h.hexdigest() != manifest["track"]["sha256"]:
        raise ValueError("track identity mismatch")
    return found

def source_files(source, manifest, items):
    if source.is_dir():
        return {i["file"]: checked((source / i["file"]).read_bytes(), i) for i in items}
    if source.suffix.lower() == ".zip":
        with zipfile.ZipFile(source) as z:
            names = z.namelist()
            if manifest["exe"]["file"] in names:
                return {i["file"]: checked(z.read(i["file"]), i) for i in items}
            bins = [n for n in names if n.lower().endswith(".bin")]
            if len(bins) != 1:
                raise ValueError("expected root EXE or single BIN in ZIP")
            with z.open(bins[0]) as stream:
                return track_files(stream, manifest, items)
    if source.suffix.lower() == ".bin":
        with source.open("rb") as stream:
            return track_files(stream, manifest, items)
    if len(items) != 1:
        raise ValueError("EXE alone can only prepare resident scope")
    return {items[0]["file"]: checked(source.read_bytes(), items[0])}

def secure_work(work):
    work = work.resolve()
    checkout = HERE.parents[1]
    if work.is_relative_to(checkout) and not work.is_relative_to(checkout / "build"):
        raise ValueError("keep private work outside the checkout or in ignored build/")
    work.mkdir(parents=True, exist_ok=True)
    return work

def choose(manifest, scope):
    if scope == "resident":
        return None
    return next(i for i in manifest["overlays"] if i["scope"] == scope)

def prepare(args, manifest):
    work = secure_work(args.work)
    items = records(manifest) if args.scope == "all" else [manifest["exe"]]
    if args.scope not in ("all", "resident"):
        items.append(choose(manifest, args.scope))
    data = source_files(args.source, manifest, items)
    exe = manifest["exe"]
    hdr = header(data[exe["file"]])
    for key in ("entry", "base", "payload", "stack"):
        if hdr[key] != number(exe[key]):
            raise ValueError("header mismatch: " + key)
    for name, blob in data.items():
        path = work / "input" / name
        path.parent.mkdir(parents=True, exist_ok=True)
        if not path.resolve().is_relative_to(work):
            raise ValueError("input path escapes work directory")
        if path.exists():
            if path.read_bytes()!=blob:
                raise ValueError("refuse to overwrite different existing input: "+str(path))
        else:
            path.write_bytes(blob)
    print(json.dumps({"header": hdr, "validated": list(data)}, indent=2))

def analyze(args, manifest):
    work = secure_work(args.work)
    exe = manifest["exe"]
    path = work / "input" / exe["file"]
    checked(path.read_bytes(), exe)
    # Project per scope. Refuse accidental replacement / stale state.
    project_dir = work / "projects"
    project_dir.mkdir(exist_ok=True)
    if (project_dir / (args.scope+".gpr")).exists() or (project_dir / (args.scope+".rep")).exists():
        raise ValueError("scope project exists: use fresh work or query existing project")
    stage = choose(manifest, args.scope)
    script_args = []
    if stage:
        ov = work / "input" / stage["file"]
        checked(ov.read_bytes(), stage)
        script_args = ["-scriptPath", str(HERE), "-preScript", "MkmszStage.java",
                       args.scope, str(ov), stage["base"], str(stage["table_bytes"]),
                       exe["gp_runtime"], *stage["entries"]]
    gh = Path(os.environ["GHIDRA_INSTALL_DIR"]) / "support" / "analyzeHeadless"
    log = work / (args.scope + ".log")
    cmd = [str(gh), str(project_dir), args.scope, "-import", str(path),
           "-loader", "PsxLoader", "-analysisTimeoutPerFile", str(args.timeout),
           "-max-cpu", str(args.cpus), *script_args]
    with log.open("w") as f:
        subprocess.run(cmd, stdout=f, stderr=subprocess.STDOUT, check=True)
    logs = log.read_text(errors="replace")
    if ("REPORT: Analysis succeeded" not in logs
            or "Using Loader: PSX Executables Loader" not in logs or "ERROR" in "\n".join(
            line for line in logs.splitlines() if "MkmszStage" in line)
            or (stage and ("STAGE_MAPPED "+args.scope) not in logs)):
        raise RuntimeError("analysis did not finish successfully: " + str(log))
    # Attestation only after successful analysis; never store generated code here.
    (work / (args.scope + ".identity.json")).write_text(json.dumps({
        "exe_sha256": exe["sha256"], "scope": args.scope,
        "overlay_sha256": stage["sha256"] if stage else None
    })+"\n")
    print("Analysis saved:", args.scope, log)

@contextmanager
def open_program(work, scope, manifest):
    import pyghidra
    pyghidra.start(install_dir=Path(os.environ["GHIDRA_INSTALL_DIR"]))
    exe = manifest["exe"]
    stage = choose(manifest, scope)
    expected = {"exe_sha256": exe["sha256"], "scope": scope,
                "overlay_sha256": stage["sha256"] if stage else None}
    if json.loads((work / (scope + ".identity.json")).read_text()) != expected:
        raise ValueError("project identity mismatch")
    with pyghidra.open_project(work / "projects", scope) as project:
        with pyghidra.program_context(project, "/" + exe["file"]) as program:
            if (str(program.getExecutableSHA256()) != exe["sha256"]
                    or str(program.getLanguageID()) != "PSX:LE:32:default"
                    or str(program.getExecutableFormat()) != "PSX Executables Loader"):
                raise ValueError("program executable digest mismatch")
            if stage:
                base = program.getAddressFactory().getDefaultAddressSpace().getAddress(number(stage["base"]))
                block = program.getMemory().getBlock(base)
                if not block or not str(block.getName()).startswith("stage_"+scope):
                    raise ValueError("stage mapping missing")
                import jpype
                buf = jpype.JArray(jpype.JByte)(stage["size"])
                count = program.getMemory().getBytes(base, buf)
                if stage["table_bytes"] and block.isExecute():
                    raise ValueError("leading table unexpectedly executable")
                if count != len(buf) or digest(bytes(buf)) != stage["sha256"]:
                    raise ValueError("stage bytes mismatch")
            yield program

def address(program, value):
    return program.getAddressFactory().getDefaultAddressSpace().getAddress(value)

def fmt(a):
    return f"0x{a.getOffset():08X}"

def owner(a, scope, manifest):
    v = a.getOffset()
    exe = manifest["exe"]
    if number(exe["base"]) <= v < number(exe["base"]) + exe["payload"]:
        return "resident"
    stage = choose(manifest, scope)
    if stage and number(stage["base"]) <= v < number(stage["base"]) + stage["size"]:
        return scope
    return "unscoped"

def identity(a, scope, manifest):
    image = owner(a, scope, manifest)
    item = manifest["exe"] if image == "resident" else choose(manifest, scope) if image == scope else None
    offset = a.getOffset() - number(item["base"]) + (0x800 if image == "resident" else 0) if item else None
    return {"platform":"PS1", "revision":manifest["revision"], "image":image,
            "va":fmt(a), "file_offset":offset}

def ref_record(r, scope, manifest):
    return {"from":identity(r.getFromAddress(),scope,manifest),
            "to":identity(r.getToAddress(),scope,manifest),
            "type":str(r.getReferenceType()), "source":str(r.getSource())}

def describe_function(p, f, scope, manifest, full=True, timeout=45):
    from ghidra.app.decompiler import DecompInterface
    import pyghidra
    ep = f.getEntryPoint()
    body = f.getBody()
    refs = p.getReferenceManager()
    outgoing = []
    insns = []
    for ins in p.getListing().getInstructions(body, True):
        if full:
            insns.append({"va":fmt(ins.getAddress()),"text":str(ins)})
        for r in refs.getReferencesFrom(ins.getAddress()):
            if full or r.getReferenceType().isCall():
                outgoing.append(ref_record(r,scope,manifest))
    incoming = [ref_record(r,scope,manifest) for r in refs.getReferencesTo(ep)]
    result = {"identity":identity(ep,scope,manifest), "name":str(f.getName()),
              "name_source":str(f.getSymbol().getSource()),
              "signature":str(f.getSignature()),"signature_source":str(f.getSignatureSource()),
              "parameters":[{"name":str(x.getName()),"type":str(x.getDataType()),
                             "storage":str(x.getVariableStorage())} for x in f.getParameters()],
              "return_type":str(f.getReturnType()),
              "body_bytes":body.getNumAddresses(),
              "body_ranges":[[fmt(r.getMinAddress()),fmt(r.getMaxAddress())] for r in body.getAddressRanges()],
              "incoming_entry_refs":incoming, "outgoing_body_refs":outgoing,
              "calls":[r for r in outgoing if "CALL" in r["type"]],
              "callers":[r for r in incoming if "CALL" in r["type"]]}
    if full:
        result["disassembly"] = insns
        dec = DecompInterface()
        try:
            if not dec.openProgram(p):
                raise RuntimeError("decompiler failed to open")
            d = dec.decompileFunction(f,timeout,pyghidra.task_monitor(timeout+5))
            ok = bool(d.decompileCompleted()) and d.getDecompiledFunction() is not None
            result["decompile"] = {"complete":ok,"diagnostic":str(d.getErrorMessage() or ""),
                                   "c":str(d.getDecompiledFunction().getC()) if ok else None}
        finally:
            dec.dispose()
    return result

def lookup(p, va, scope, manifest, full=True, timeout=45):
    a = address(p, va)
    # Explicit scope is mandatory, and must own the requested address.
    if owner(a, scope, manifest) != scope:
        raise ValueError("address not owned by requested image")
    stage = choose(manifest, scope)
    location = identity(a,scope,manifest)
    raw = {"address":location, "instruction":str(p.getListing().getInstructionAt(a) or ""),
           "refs_to":[ref_record(r,scope,manifest) for r in p.getReferenceManager().getReferencesTo(a)]}
    if stage and location["file_offset"] < stage["table_bytes"]:
        return {"status":"data_table",**raw}
    fm = p.getFunctionManager()
    f = fm.getFunctionAt(a)
    if f:
        return {"status":"exact_entry","function":describe_function(p,f,scope,manifest,full,timeout)}
    f = fm.getFunctionContaining(a)
    if f:
        return {"status":"interior","containing_entry":identity(f.getEntryPoint(),scope,manifest),**raw}
    return {"status":"undefined",**raw}

def info(p, scope, manifest):
    return {"platform":"PS1","revision":manifest["revision"],"scope":scope,
            "language":str(p.getLanguageID()),"compiler":str(p.getCompilerSpec().getCompilerSpecID()),
            "format":str(p.getExecutableFormat()), "sha256":str(p.getExecutableSHA256()),
            "blocks":[{"name":str(b.getName()),"start":fmt(b.getStart()),"end_inclusive":fmt(b.getEnd()),
                       "initialized":bool(b.isInitialized()),"execute":bool(b.isExecute())}
                      for b in p.getMemory().getBlocks()],
            "reported_runtime_layout":manifest["exe"],
            "loader_psyq_version":str(p.getOptions("Program Information").getString("PsyQ Version","unknown")),
            "sdk_note":"Loader signature-set selection, not proof of original compiler or complete SDK identity.",
            "scope_function_count":sum(owner(f.getEntryPoint(),scope,manifest)==scope
                                    for f in p.getFunctionManager().getFunctions(True))}

def audit(p, args, manifest):
    # Independent evidence remains tagged; existing Ghidra analysis is never overwritten.
    rows = []
    with args.panel.open() as f:
        for r in csv.DictReader(f,delimiter="\t"):
            scope = "resident" if r["scope"].lower()=="global" else r["scope"].lower().removeprefix("overlay_")
            if scope != args.scope:
                continue
            va = int(r["ps1"],16)
            hit = lookup(p,va,scope,manifest,False)
            fn = hit.get("function")
            rows.append({"n64":r["n64"],"ps1":r["ps1"],"evidence":r["rank"],
                         "status":hit["status"],"ghidra_body_bytes":fn["body_bytes"] if fn else None,
                         "first_return_window_bytes":int(r["p_words"])*4})
    return {"scope":args.scope,"panel_sha256":digest(args.panel.read_bytes()),"rows":rows,"exact_entries":sum(r["status"]=="exact_entry" for r in rows)}

def graph(p, args, manifest):
    from collections import deque
    scope = args.scope
    if not 0 <= args.depth <= 8 or not 1 <= args.max_nodes <= 1000:
        raise ValueError("graph depth 0..8 and max-nodes 1..1000 required")
    start = address(p,args.address)
    if owner(start,scope,manifest)!=scope:
        raise ValueError("graph root is outside selected image")
    queue=deque([(start,0)])
    seen=set()
    nodes=[]
    edges=[]
    fm=p.getFunctionManager()
    while queue and len(nodes)<args.max_nodes:
        a,depth=queue.popleft()
        if a in seen: continue
        seen.add(a)
        f=fm.getFunctionAt(a)
        image=owner(a,scope,manifest)
        nodes.append({"identity":identity(a,scope,manifest),"depth":depth,
                      "status":"exact_entry" if f else "unresolved",
                      "name":str(f.getName()) if f else None})
        if not f: continue
        for edge in describe_function(p,f,scope,manifest,False)["calls"]:
            edges.append({"caller":identity(a,scope,manifest),**edge})
            if depth<args.depth and edge["to"]["image"]!="unscoped":
                queue.append((address(p,number(edge["to"]["va"])),depth+1))
    return {"snapshot":scope,"nodes":nodes,"edges":edges,
            "truncated":bool(queue),"depth":args.depth,
            "note":"Direct Ghidra call references only. Stage-context edges from resident code may be infeasible at runtime."}

def seed_verified(p,args,manifest):
    # This operation is explicit and mutates only the private Ghidra database.
    import pyghidra
    from ghidra.program.flatapi import FlatProgramAPI
    panel_bytes=args.panel.read_bytes()
    if digest(panel_bytes)!=manifest["references"]["panel_sha256"]:
        raise ValueError("panel digest mismatch; only the reviewed Task 1 panel is accepted")
    rows=[]
    api=FlatProgramAPI(p,pyghidra.task_monitor(90))
    fm=p.getFunctionManager()
    with pyghidra.transaction(p,"Task 1 oracle entry hints"):
        for r in csv.DictReader(panel_bytes.decode().splitlines(),delimiter="\t"):
            if r["scope"]!="global" or r["rank"]!="oracle":
                continue
            a=address(p,int(r["ps1"],16))
            if owner(a,"resident",manifest)!="resident" or a.getOffset()%4:
                raise ValueError("oracle hint outside resident range")
            if fm.getFunctionAt(a): status="already_entry"
            elif fm.getFunctionContaining(a): status="interior_preserved"
            elif p.getListing().getDefinedDataContaining(a): status="defined_data_preserved"
            elif not api.disassemble(a) and not p.getListing().getInstructionAt(a): status="disassembly_failed"
            else:
                f=api.createFunction(a,None)
                status="seeded_entry" if f and f.getEntryPoint()==a else "creation_failed"
            rows.append({"ps1":fmt(a),"n64":r["n64"],"result":status,
                         "evidence":"Task 1 oracle entry; body and signature still inferred"})
    # Saving new entry objects is intentional. No full auto-analysis repeat here.
    p.getDomainFile().save(pyghidra.task_monitor(60))
    return rows

def external_metadata(args, manifest):
    # Read local MythologyKombat annotations without adopting guessed names.
    doc = tomllib.loads((args.myth / "symbols.toml").read_text())
    va = args.address
    matches = [dict(r) for r in doc.get("func",[]) if number(r["pc"])==va]
    seeds = (args.myth / "seeds" / "ghidra_funcs.txt").read_text().splitlines()
    return {"scope":"resident","address":f"0x{va:08X}","external_symbols":matches,
            "external_seed":any(line.strip().lower()==hex(va) for line in seeds),
            "note":"External annotations only; not original symbols or independently verified signatures."}

def wiki_metadata(manifest, va=None):
    """Read pinned Wiki landmarks without opening or modifying Ghidra."""
    evidence = json.loads((HERE / "wiki-landmarks.json").read_text())
    expected = {"platform":manifest["platform"], "revision":manifest["revision"],
                "exe_sha256":manifest["exe"]["sha256"]}
    if evidence["target"] != expected:
        raise ValueError("Wiki target identity mismatch")
    exe = manifest["exe"]
    base, end = number(exe["base"]), number(exe["base"]) + exe["payload"]
    bss_start, bss_end = number(exe["bss_start"]), number(exe["bss_end"])
    if va is not None and not 0 <= va <= 0xffffffff:
        raise ValueError("Wiki query requires a 32-bit PS1 virtual address")
    matches = []
    for row in evidence["landmarks"]:
        start = number(row["va"])
        # An unsized anchor is a single address, not an inferred extent.
        size = row.get("size", 1)
        if va is not None and not start <= va < start + size:
            continue
        file_backed = base <= start and start + size <= end
        in_bss = bss_start <= start < bss_end
        storage = ("file_backed_startup_cleared" if in_bss else "resident_payload") if file_backed else (
            "runtime_ram" if end <= start < bss_end else "unscoped")
        matches.append({**row, "image":"resident" if file_backed else None,
                        "file_offset":start-base+0x800 if file_backed else None,
                        "storage":storage, "query_offset":va-start if va is not None else None})
    return {"target":expected, "source_revision":evidence["source_revision"],
            "sources":evidence["sources"], "note":evidence["note"],
            "address":f"0x{va:08X}" if va is not None else None,
            "landmarks":matches}

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--manifest",type=Path,default=DEFAULT)
    p.add_argument("--work",type=Path,required=True)
    sub = p.add_subparsers(dest="cmd",required=True)
    scopes = ["resident","bridge","earth","fire","fortress","prison","temple","water","wind"]
    q=sub.add_parser("prepare"); q.add_argument("source",type=Path); q.add_argument("--scope",choices=["all",*scopes],default="all")
    q=sub.add_parser("analyze"); q.add_argument("scope",choices=scopes); q.add_argument("--timeout",type=int,default=600); q.add_argument("--cpus",type=int,default=4)
    for label in ("query","info","audit","graph","seed-verified"):
        q=sub.add_parser(label); q.add_argument("scope",choices=["resident"] if label=="seed-verified" else scopes)
        if label=="query":
            q.add_argument("address",type=number,nargs="+"); q.add_argument("--timeout",type=int,default=45); q.add_argument("--metadata-only",action="store_true")
        if label in ("audit","seed-verified"): q.add_argument("panel",type=Path)
        if label=="graph":
            q.add_argument("address",type=number); q.add_argument("--depth",type=int,default=2); q.add_argument("--max-nodes",type=int,default=64)
    q=sub.add_parser("external"); q.add_argument("myth",type=Path); q.add_argument("address",type=number)
    q=sub.add_parser("wiki",help="Read canonical Wiki landmarks (no Ghidra project needed)"); q.add_argument("address",type=number,nargs="?")
    args=p.parse_args()
    manifest=json.loads(args.manifest.read_text())
    if args.cmd=="prepare": prepare(args,manifest)
    elif args.cmd=="analyze": analyze(args,manifest)
    elif args.cmd=="external": print(json.dumps(external_metadata(args,manifest),indent=2))
    elif args.cmd=="wiki": print(json.dumps(wiki_metadata(manifest,args.address),indent=2))
    else:
        with open_program(args.work.resolve(),args.scope,manifest) as program:
            if args.cmd=="query":
                result=[lookup(program,v,args.scope,manifest,not args.metadata_only,args.timeout) for v in args.address]
            elif args.cmd=="info": result=info(program,args.scope,manifest)
            elif args.cmd=="graph": result=graph(program,args,manifest)
            elif args.cmd=="seed-verified": result=seed_verified(program,args,manifest)
            else: result=audit(program,args,manifest)
        print(json.dumps(result,indent=2))

if __name__=="__main__":
    main()
