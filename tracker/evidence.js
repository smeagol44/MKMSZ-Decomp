"use strict";

const receipt = data.receipts;
const panel = (name, content, width="four", id="") =>
  `<article class="${width}" id="${id}"><h3>${esc(name)}</h3>${content}</article>`;
const unknown = "<p>Evidence unavailable for this snapshot.</p>";
const metrics = rows => `<div class="metrics">${rows.map(([k,v]) =>
  `<div class="row"><span>${k}</span><b>${v}</b></div>`).join("")}</div>`;
const tableOf = (columns, rows) => `<div class="scroll" tabindex="0"><table>
  <thead><tr>${columns.map(k=>`<th scope="col">${k}</th>`).join("")}</tr></thead>
  <tbody>${rows.map(row=>`<tr>${row.map(cell=>`<td>${cell}</td>`).join("")}</tr>`).join("")}</tbody></table></div>`;
const fold = (label,html) => `<details><summary>${esc(label)}</summary>${html}</details>`;
const stat = (n,unit) => `<div class="stat">${fmt(n)} <small>${esc(unit)}</small></div>`;
const note = (name,body,ref) => `<div class="note"><b>${esc(name)}</b><p>${esc(body)}</p>${ref}</div>`;
const historical = r => `<p><span class="warn">Historical</span> · ${commit(r.revision)} · ${source(r.report,"Report")}</p>`;

function rootEvidence() {
  const c = data.census;
  const classes = {confirmed:"Confirmed", direct_or_documented:"Direct or documented",
    address:"Address-derived", after_return:"Post-return"};
  const series = Object.entries(classes).map(([k,v],i) =>
    [v,c.entries[k] || 0,["#47dbab","#66dafa","#8499ca","#f5bb60"][i]]);
  const n = total(series,r=>r[1]);
  return stat(n,"candidate roots") +
    `<div class="stack">${series.map(([,v,col])=>`<i style="background:${col};width:${v/n*100}%"></i>`).join("")}</div>` +
    metrics(series.map(([k,v,col])=>[key(col,k),fmt(v)]).concat([
      ["Linked roots",fmt(c.linked_roots)],["Reviewed extents",fmt(c.reviewed_functions)],
      ["Reviewed bytes",fmt(c.reviewed_bytes)]])) +
    fold("Static flow and uncertainty", metrics([["Strong",fmt(c.strong)],["Through direct",fmt(c.direct)],
      ["Including weak flow",fmt(c.flow_bytes)],["Linked bytes",fmt(c.linked_bytes)],
      ["Matching outside flow",fmt(c.matching_outside_flow)]]) +
      tableOf(["Exclusive byte class","Bytes"],Object.entries(c.bytes).map(([k,v])=>[esc(k.replaceAll("_"," ")),fmt(v)]))) +
    `<p>${source("config/census.json","Static census")} · Entry evidence does not establish a whole-game function count.</p>`;
}

function inventoryPanel() {
  const s = data.inventory, q = data.constraints;
  return stat(s.units,"maintained C units") +
    metrics([["Definitions in manifest",fmt(coverage.maintained)],["C files / headers",fmt(s.files)+" / "+fmt(s.headers)],
      ["Single-function units",fmt(s.single)]]) +
    `<p>See <a href="#semantics">naming and understanding</a> for exact functions.</p>` +
    (q ? `<h4>${source("docs/register-constraints.md","Compiler constraints")}</h4>
      <p>${q.count} functions · ${fmt(q.size)} B · ${percent(q.size,coverage.size)} of matching bytes by whole function.</p>
      ${Object.entries(q.reasons).map(([k,n])=>bar(esc(k),n,q.count,"var(--sdk)")).join("")}` : unknown);
}

function auditPanel() {
  if (!receipt) return unknown;
  const a = receipt.audit;
  return historical(a) + `<p>${esc(a.method)}</p>` +
    metrics(Object.entries(a.findings).map(([k,v])=>[esc(k),fmt(v)])) +
    `<p>Review categories can overlap. Host syntax checks covered ${fmt(a.units)} units.</p>` +
    tableOf(["Host probe","-m32","-m64"],Object.entries(a.host).map(([k,ns])=>[esc(k),...ns.map(fmt)])) +
    `<p>Diagnostic sites are deduplicated. ${link("blob/"+a.revision+"/tools/portability.py","Probe flags")} · No linking or runtime test.</p>`;
}

function portabilityPanel() {
  const rows = data.portability;
  if (!rows) return unknown;
  const last = rows[rows.length-1];
  const shown = rows.slice(-6).reverse();
  return `<p>${source("docs/campaigns/delta/delta4.md","Delta IV")} measured ${rows.length} milestones with one method (${esc(last.method)} · ${esc(last.compiler)}).
    Each value is a count of rejected units, distinct sites or layout types. These are compiler diagnostics only.
    No native build, link or runtime test is implied.</p>` +
    tableOf(["Milestone","Units","-m64 rejected","Layout only","-m32 objects","Register bindings","Types differing at -m64"],
      shown.map(r=>[`${esc(r.milestone)} ${pr(r.pr)}`,fmt(r.units),fmt(r.rejected_64),fmt(r.layout_only_64),
        fmt(r.objects_rejected_32),fmt(r.register_binding_units),`${fmt(r.layout_m64_different)} of ${fmt(r.layout_types)}`])) +
    `<p>Layout only: units whose every error is a struct layout assertion. -m32 objects: units that fail when compiled to a host object.
    Layouts are compared with the pinned GCC 2.7.2 target compiler. Every type that differs at -m64 contains a pointer. ${source("tracker/records/portability-history.tsv","Ledger")}</p>`;
}

function nativePanel() {
  const rows = data.native_readiness;
  if (!rows) return unknown;
  const last = rows[rows.length-1];
  const shown = rows.slice(-6).reverse();
  const cell = (r,level) => `${fmt(r[level+"_32"])} / ${fmt(r[level+"_64"])}`;
  return `<p>${source("docs/campaigns/delta/delta8.md","Delta VIII")} places every C unit on separate levels at -m32 / -m64
    (${esc(last.method)} · ${esc(last.compiler)}). Units at a level, not a percentage of a port.</p>` +
    tableOf(["Milestone","Units","Compile as-is","Host profile","Link-closed","Linked","Clean","Behavior-verified"],
      shown.map(r=>[`${esc(r.milestone)} ${pr(r.pr)}`,fmt(r.units),cell(r,"compile_as_is"),cell(r,"compile_host"),
        cell(r,"link_closed"),cell(r,"linked"),cell(r,"link_closed_clean"),cell(r,"behavior_verified")])) +
    metrics([["Core cycle",`${fmt(last.core_units)} units · ${fmt(last.core_bytes)} B`],
      ["It needs",`${fmt(last.core_missing_code)} functions · ${fmt(last.core_missing_sdk)} libultra · ${fmt(last.core_missing_c)} C99 units`],
      ["Cross-unit declaration mismatches",fmt(last.lto_mismatches_64)],
      ["Records differing at -m64",fmt(last.layout_divergent_64)]]) +
    `<p>Host profile: register bindings and barrier clobbers removed, layout assertions isolated, in a temporary copy only.
    Link-closed: every transitive reference resolves to compiled C, target data or the host runtime; GNU ld then links the set
    with data placeholders. Nothing is executed except the behavior fixtures. Clean: no pointer-width, alignment,
    layout or platform flag. ${source("tracker/records/native-readiness.tsv","Ledger")}</p>`;
}

function dependencyPanel() {
  const rows = data.dependency_core;
  if (!rows) return unknown;
  const last = rows[rows.length-1];
  const shown = rows.slice(-6).reverse();
  return `<p>${source("docs/campaigns/delta/delta9.md","Delta IX")} measures the dependency core per function and sorts
    every blocker into reverse engineering, portability (platform layer, compiler runtime, generated prototypes) or a
    measurement artifact (${esc(last.method)} · ${esc(last.compiler)}). Exact functions at -m64 unless marked, not a percentage of a port.</p>` +
    tableOf(["Milestone","Unit core","Function core","Link-closed","Platform layer","Portability ceiling","Game code referenced"],
      shown.map(r=>[`${esc(r.milestone)} ${pr(r.pr)}`,`${fmt(r.unit_core_units)} units`,`${fmt(r.function_core_functions)} fns`,
        fmt(r.closed_v2_64),fmt(r.closed_platform_64),fmt(r.closed_ceiling_64),`${fmt(r.reverse_total)} fns · ${fmt(r.reverse_total_bytes)} B`])) +
    metrics([["Unit core needs",`${fmt(last.unit_core_reverse)} game functions · ${fmt(last.unit_core_platform)} platform · ${fmt(last.unit_core_runtime)} runtime · ${fmt(last.unit_core_c99)} C99`],
      ["Function core needs",`${fmt(last.function_core_reverse)} game functions · ${fmt(last.function_core_platform)} platform routines`],
      ["Compile, host profile v2",`${fmt(last.compile_v2_32)} / ${fmt(last.compile_v2_64)} units`],
      ["Declaration hazards",`${fmt(last.decl_hazard_32)} / ${fmt(last.decl_hazard_64)} of ${fmt(last.decl_disagreements)} names`],
      ["Layout use at -m64, record / member",`${fmt(last.layout_record_units_64)} / ${fmt(last.layout_member_units_64)} units`],
      ["Full-tree link -m32 / -m64",`${last.full_link_32 ? "links" : "fails"} / ${last.full_link_64 ? "links" : "fails"}`]]) +
    `<p>Platform layer: libultra, the C library, interrupt and context routines, including routines identified by structure in the user's ROM.
    Portability ceiling: the platform layer and the compiler runtime helpers. Host profile v2 adds prototypes generated from each callee's
    definition. Gains for reverse engineering are upper bounds. Nothing is executed. ${source("tracker/records/dependency-core.tsv","Ledger")}</p>`;
}

function foundationsPanel() {
  const rows = data.platform_foundations;
  if (!rows) return unknown;
  const last = rows[rows.length-1];
  const shown = rows.slice(-6).reverse();
  return `<p>${source("docs/campaigns/delta/delta10.md","Delta X")} turns the readiness findings into host tools and runs them
    (${esc(last.method)} · ${esc(last.compiler)}). Counts of host ABIs, units, functions or calls, not a percentage of a port.</p>` +
    tableOf(["Milestone","ABIs with o32 sizes and offsets (and alignment)","Compile, assertions in force","Link-closed: none / layer / ceiling","Declaration hazards v2 → v3","WebAssembly call mismatches"],
      shown.map(r=>[`${esc(r.milestone)} ${pr(r.pr)}`,`${fmt(r.abis_target_layout)} (${fmt(r.abis_strict_layout)}) of ${fmt(r.abis)}`,
        `${fmt(r.compile_assert_32)} / ${fmt(r.compile_assert_64)} units`,
        `${fmt(r.closed_none_64)} / ${fmt(r.closed_compat_64)} / ${fmt(r.closed_ceiling_64)}`,
        `${fmt(r.decl_hazard_v2_64)} → ${fmt(r.decl_hazard_v3_64)}`,`${fmt(r.wasm_mismatch_v2)} → ${fmt(r.wasm_mismatch_v3)}`])) +
    metrics([["Compatibility layer",`${fmt(last.compat_keys)} platform keys · ${fmt(last.compat_symbols_linked)} labels linked · ${fmt(last.platform_placeholders_left)} placeholders left`],
      ["Records moving at 64 bits",`${fmt(last.records_moved_64)} · accessors for ${fmt(last.record_types)} records, ${fmt(last.record_members)} members`],
      ["Executed on",`${fmt(last.exec_configs)} ABIs, WebAssembly included · production probe ${fmt(last.exec_production_lines)} lines`],
      ["Division helpers",`${fmt(last.arith_inputs)} inputs · ${fmt(last.arith_inexact)} quotients where the target is inexact`]]) +
    `<p>ABIs measured with Clang record layouts: the first figure counts the same sizes and member offsets as o32, the one in
    brackets also the same alignment. Compile with assertions in force: the smallest count over ABIs whose sizes and offsets equal o32, then x86-64.
    A link binds unresolved platform symbols to placeholders; it is not executable game compatibility. Layer: the compatibility layer's
    services; ceiling: every platform routine and runtime helper. Host profile v3 rewrites declarations only where callers keep passing what they
    passed. Nothing here is gameplay evidence. ${source("tracker/records/platform-foundations.tsv","Ledger")}</p>`;
}

const reasons = {
  clone:"Unchecked controller clone store", "clone+sound":"Clone store and first sound message",
  capacity:"Controller capacity after isolation", successor:"List successor after a failed clone",
  "replacement-actor":"Actor capacity on replacement",
  shift:"Selector shift width unproved", allocation:"Allocation failure path",
  "incoming-s3":"Incoming s3 value", "incoming-fp":"Incoming fp value",
  "dispatch-bound":"Dispatch index bounds", "texture-index":"Texture index bounds",
  ownership:"Ownership review", reserved:"Reserved for coordination", entry:"Entry evidence"
};
function holdPanel() {
  if (data.holds === null) return unknown;
  const holds = data.holds.slice().sort((a,b)=>(b.size || 0)-(a.size || 0));
  const row = h => {
    const ref = h.report === "PR89" ? pr(89) : source(h.path,h.report);
    return [`${esc(title(h.scope))} <code>${esc(h.address)}</code>`,esc(reasons[h.reason] || h.reason),
      h.size == null ? "—" : fmt(h.size),ref];
  };
  const columns = ["Scope / entry","Review reason","Known B","Evidence"];
  return `<p>${holds.length} scoped notes from ${source("tools/gap_audit.py","the gap audit")} still fall in unresolved ranges.
    This list includes reservations and excludes promoted entries. A missing size means no reviewed figure here.</p>` +
    tableOf(columns,holds.slice(0,6).map(row)) +
    (holds.length>6 ? fold("Other review notes ("+(holds.length-6)+")",tableOf(columns,holds.slice(6).map(row))) : "") +
    `<p>${source("docs/campaigns/omega/06/omega6.md","Omega VI trials")} reproduced three isolated matches with unresolved contracts.
    The 802EEF98 range omits a detached 24-byte tail. ${source("docs/campaigns/omega/02/omega2-parameters.md","The selector review")} documented two further exclusions.
    ${source("docs/campaigns/omega/10/omega10.md","Omega X")} reports exclusive flow sizes here, including two Fire trials with 36 more emitted bytes apiece.
    Holds receive no matching credit.</p>`;
}

function checksPanel() {
  const c = data.checks;
  let html = `<p><span class="good">Snapshot checks passed</span> · partition, digest keys, census totals, milestone tip and README graphics.</p>
    <p>${c.duplicate_sdk} repeated SDK records reconciled. ${c.local_sdk} local SDK overlap counted once. Compiled digest preservation requires a private build.</p>`;
  if (!receipt) return html + unknown;
  const b = receipt.build, r = receipt.suite;
  return html + `<h4>N64 · ${esc(b.method)}</h4>
    <p><span class="warn">Historical</span> · ${commit(b.revision)} · ${pr(b.pr)} · ${date(b.observed)}</p>` +
    metrics(Object.entries(b.results).map(([k,v])=>[esc(k),v === "different" ? '<span class="bad">Different</span>' : esc(v || "Unknown")])) +
    `<p>${b.checks.map(esc).join(". ")}.</p>` +
    fold("Recorded tests · " + fmt(r.passed) + " passed",
      `<p><span class="warn">Historical</span> · ${commit(r.revision)} · ${link("actions/runs/"+r.run,"Check run")} · ${date(r.observed)}</p>` +
      `<p>${esc(r.method)}</p>` +
      metrics(["passed","failed","skipped","errors"].map(k=>[k,fmt(r[k])]))) +
    `<p>Current private-media runs are unreported. CI and independent technical review are separate.</p>`;
}

function subsystem() {
  const p = data.pickup, s = data.switches;
  return (p ? `<h4>Pickup entry panel</h4>${stat(p.count+" / "+p.total,"exact")}
    ${meter(p.size,p.bytes,matchColor)}
    <p>${fmt(p.size)} / ${fmt(p.bytes)} B · ${source("docs/campaigns/tasks/task5.md","Panel definition")}. Includes the record callbacks and six related entries. Transitive dependencies are excluded.</p>` : unknown) +
    (s ? `<h4>Data ownership</h4>${metrics([["File directory IDs",fmt(s.files)],["Switch vectors",fmt(s.tables)],["Vector bytes",fmt(s.size)]])}
      <p>${source("config/switches.tsv","Reviewed vectors")} and the ${source("config/files.tsv","file directory")} sit outside the matching numerator.</p>` : unknown);
}

function sdkPanel() {
  if (!data.sdk) return unknown;
  const g = data.sdk.game, s = data.sdk.sdk;
  const d = decompiled(data);
  const summary = d ? `<p><strong>Decompiled</strong> · ${fmt(coverage.size)} matching C bytes +
    ${fmt(d.external)} external SDK bytes = ${fmt(d.size)} / ${fmt(d.total)} eligible bytes.
    Excludes ${fmt(d.assembly)} bytes of maintained assembly and ${fmt(d.zeros)} zero-filled bytes.
    ${source("docs/campaigns/omega/18/omega18.md#zeros","Zero-byte audit")}</p>` : "";
  return summary + `<p>Two separate measurements of the mapped CPU bytes. The library is linked from
    ${source("config/sdk_objects.tsv",fmt(s.objects)+" external objects")} and compared with the game. It never adds matching C.</p>` +
    tableOf(["Part","Bytes","Measured","Rest"],[
      ["Game code",fmt(g.bytes),`${fmt(g.matching_c)} matching C · ${percent(g.matching_c,g.bytes)}`,`${fmt(g.assembly)} maintained assembly · ${fmt(g.zeros)} zeros`],
      ["SDK library, whole range",fmt(s.bytes),`${fmt(s.routines)} reproduced from external sources`,`${fmt(s.padding)} padding, also linked`],
      ["SDK routines without local C",fmt(s.identified),`${fmt(s.reproduced)} reproduced · ${percent(s.reproduced,s.identified)}`,`${fmt(s.identified-s.reproduced)} open`]]) +
    `<p>${fmt(s.overlap_functions)} library routines (${fmt(s.overlap)} bytes) also exist as local C. They stay in the matching total above.
    ${fmt(s.revised)} objects need small ${source("tools/sdk_revision.py","revision edits")}. ${source("docs/campaigns/omega/18/omega18.md","Method and limits")}</p>`;
}

$("health").innerHTML =
  panel("Census evidence",rootEvidence()) +
  panel("Source inventory",inventoryPanel()) +
  panel("Pickup & data",subsystem()) +
  panel("Game code and SDK",sdkPanel(),"eight","sdk") +
  panel("Verification",checksPanel(),"four","checks") +
  panel("Holds and reservations",holdPanel(),"twelve");

function research() {
  const pairs = data.pairs;
  if (!pairs) return unknown;
  const matrix = Object.entries(pairs.matrix);
  const original = total(matrix,([,r])=>r.panel), oracle = total(matrix,([,r])=>r.oracles);
  const expansion = total(matrix,([,r])=>total(Object.values(r.tiers)));
  const rows = matrix.map(([k,r])=>[esc(title(k)),r.oracles,r.panel-r.oracles,r.tiers.anchor_supported||0,
    r.tiers.context_supported||0,r.tiers.structural||0,r.tiers.exploratory||0]);
  return stat(original,"original pairs") +
    `<p>${oracle} oracle-backed · ${original-oracle} candidate windows. ${source("ps1/panel.tsv","Task 1 panel")}</p>
    <p>${expansion} additional ${source("ps1/task3/expansion.tsv","Task 3 proposals")}. Anchors use known callees. Context links are inferred. Structural similarity alone is provisional.</p>` +
    fold("Evidence by N64 scope",tableOf(["Scope","Oracle","Window","Anchor","Context","Structural","Exploratory"],rows)) +
    `<p>${source("ps1/task3/README.md","Task 3 method")} · Historical rankings do not prove matching code or shared ABI.</p>`;
}

function backlog() {
  if (!data.pairs) return unknown;
  const held = new Set((data.holds || []).map(r=>r.scope+"/"+r.address));
  const leads = data.pairs.leads.map(r=>({...r, blocked:r.held || held.has(r.scope+"/"+r.address)}));
  const open = leads.filter(r=>!r.blocked);
  const cells = leads.map(r=>[
    `${esc(title(r.scope))} <code>${esc(r.address)}</code>`,`${esc(r.bank)} <code>${esc(r.ps1)}</code>`,
    esc(r.tier.replaceAll("_"," ")),fmt(r.size),r.blocked ? '<span class="warn">Review hold</span>' : data.holds ? "Candidate" : "Unassessed"
  ]);
  return `<p>${leads.length} historical pairs still fit entirely inside unresolved ranges.
    ${data.holds ? `${open.length} have no listed hold (${fmt(total(open,r=>r.size))} candidate bytes).` : "Current hold list unavailable."}
    This is a screening list. Trial sizes and holds can overlap other research panels.</p>` +
    tableOf(["N64 entry","PS1 entry","Evidence","Bytes","Disposition"],cells.slice(0,5)) +
    (cells.length>5 ? fold("Remaining pairs ("+(cells.length-5)+")",tableOf(["N64 entry","PS1 entry","Evidence","Bytes","Disposition"],cells.slice(5))) : "") +
    `<p>${source("ps1/task3/large-backlog.tsv","Ranked entries")} · ${source("ps1/task3/held-backlog.tsv","Historical holds")} · No promotion credit.</p>`;
}

function baseline() {
  if (!receipt) return unknown;
  const r = receipt.regression;
  return historical(r) + `<h4>SLUS-00476 · USA</h4>` +
    metrics([["EXE bytes identical",fmt(r.exe)],["Track sectors re-encoded",fmt(r.sectors)],
             ["Unpacked files compared",fmt(r.files)],["Stage overlays analyzed",fmt(r.overlays)]]) +
    `<p>The rebuilt EXE was substituted into the original track. Sector re-encoding preserved its filesystem. New disc authoring remains unverified.</p>
     <p>${source("ps1/README.md","EXE and track method")} · ${source("ps1/ghidra/README.md","Ghidra analysis")}</p>`;
}
function templeExecution(r) {
  if (!r) return unknown;
  const saved = r.baseline - r.interpreted;
  const campaign = r.method.startsWith("campaign");
  const lifted = campaign || r.method !== "temple-v1";
  const whole = r.method === "campaign-v2" || r.method === "temple-v3";
  const native = r.bridge_functions + (lifted ? r.lifted_functions : 0);
  const unique = native + r.interpreted_functions - r.mixed_functions;
  const calls = r.bridge_calls + (lifted ? r.lifted_calls : 0);
  const entries = calls + r.interpreted_entries;
  return `<p>${whole ? "Prometheus II" : campaign ? "Aurora V" : lifted ? "Prometheus I" : "Aurora IV"} · ${fmt(r.steps)} input steps · measured at ${commit(r.revision)}</p>` +
    `<div class="stat">${percent(saved,r.baseline)} <small>fewer MIPS instructions interpreted</small></div>` +
    `<p>All runs produced identical sampled stage and fighter traces. Only native execution ${whole ? "of recovered C, threads and small assembly routines" : "of recovered C"} changed.</p>` +
    (lifted ? `<p>${fmt(r.lifted_compared)} lifted calls were rerun on the original instructions and compared: ${fmt(r.lifted_mismatches)} differences.${whole ? ` Another ${fmt(r.lifted_switched)} reached a thread switch and ran once.` : ""}</p>` : "") +
    metrics([["Interpreter only",fmt(r.baseline)],["With recovered C",fmt(r.interpreted)],
      ["Instructions avoided",fmt(saved)],["Inside matching C ranges",r.interpreted ? percent(r.matched_fetches,r.interpreted) : fmt(0)]]) +
    `<h4>Matched function calls</h4>` +
    `<div class="stack"><i style="background:#47dbab;width:${percent(calls,entries)}"></i><i style="background:#8499ca;width:${percent(r.interpreted_entries,entries)}"></i></div>` +
    metrics([[key("#47dbab","Recovered C"),fmt(calls)+" · "+percent(calls,entries)],
      [key("#8499ca","Interpreted entries"),fmt(r.interpreted_entries)+" · "+percent(r.interpreted_entries,entries)],
      ["Distinct functions using C",fmt(native)+" / "+fmt(unique)],
      ["Seen on both paths",fmt(r.mixed_functions)]]) +
    (lifted ? metrics([["Lifted at build",fmt(r.lifted_available)],[campaign ? "Bound across banks" : "Bound in Temple",fmt(r.lifted_live)],
      ["Executed natively",fmt(r.lifted_functions)],["Hand bridge",fmt(r.bridge_functions)]]) : "") +
    (whole ? metrics([["Assembly routines in C",fmt(r.assembly_functions)],["Calls to them",fmt(r.assembly_calls)]]) : "") +
    (whole ? `<h4>Fast mode, optional</h4><p>Everything runs natively, and words that an unrelated earlier thread left behind take values recorded on this route. Other routes can differ from the original, so it is not the default. ${fmt(r.fast.lifted_compared)} calls compared: ${fmt(r.fast.lifted_mismatches)} differences.</p>` +
      metrics([["Instructions interpreted",fmt(r.fast.interpreted)],["Fewer than interpreter only",percent(r.baseline-r.fast.interpreted,r.baseline)],
        ["Executed natively",fmt(r.fast.lifted_functions)],["Matched functions interpreted",fmt(r.fast.interpreted_functions)]]) : "") +
    `<p>Counts cover ${campaign ? "the reference simulation through Prison entry with isolated sound randomness" : "the Temple simulation"}. ${lifted ? "Recovered C calls include calls made from other native C. " : ""}Neither metric measures CPU time or whole-game completion.</p>` +
    (r.top.length ? fold("Top five interpreted functions", tableOf(["Function","Address","Fetches","Share"],
      r.top.map(t=>[esc(t.name),esc(t.scope)+" "+esc(t.start),fmt(t.fetches),percent(t.fetches,r.interpreted)]))) : "") +
    (whole && r.unrecovered.length ? fold("Interpreted code without recovered C", tableOf(["Address","Fetches","Share"],
      r.unrecovered.map(t=>[esc(t.scope)+" "+esc(t.start)+"–"+esc(t.end),fmt(t.fetches),percent(t.fetches,r.interpreted)]))) : "") +
    `<p>${source("tools/temple_execution.py","Replay tool")} · ${source(campaign ? "tracker/records/campaign-execution.json" : "tracker/records/temple-execution.json","Measurement")} · ${source("tracker/README.md#temple-execution","Method")}${lifted ? " · " + source("native/lift/README.md","Lifter") : ""}</p>`;
}

const pc = `<p class="warn">Aurora IV · Temple</p>
  <p>A local USA Rev. 0 image powers the stage from the opening jump to the Wind transition. Recovered C and interpreted game instructions share the original scheduler. Native rendering and WESS output run separately.</p>
  <p>The reference input reached the exit at step 4,381. Five retry starts also matched the lab on sampled state. Solo and duel remain separate practice modes.</p>
  <p>Test controls, sound and latency on devices. Windows now prefers Vulkan. The Direct3D 12 duel crash remains unresolved.</p>
  <p>${source("docs/campaigns/aurora/aurora4.md","Temple report")} · ${source("native/README.md","Build")} · ${source("native/RUN.md","Device checklist")}</p>`;
const behavior = receipt ? receipt.behavior.map(([name,target,body,method,path])=>
  note(name+" · "+target,body,source(path,method))).join("") : unknown;
const midway = receipt ? receipt.midway.map(([name,status,body,path])=>
  note(name,body,source(path,status+" · Omega VIII"))).join("") : unknown;
$("platforms").innerHTML =
  panel("PS1 reconstruction",baseline()) +
  panel("N64 ↔ PS1 evidence",research()) +
  panel("Native PC experiments",pc) +
  panel("Cross-platform candidates",backlog(),"eight") +
  panel("Midway comparisons",midway) +
  panel("Behavioral evidence",behavior,"six") +
  panel("ABI and host portability",auditPanel(),"six") +
  panel("Host portability diagnostics",portabilityPanel(),"six") +
  panel("Campaign execution",templeExecution(data.campaign_execution),"twelve","campaign-execution") +
  panel("Temple execution",templeExecution(data.temple_execution),"twelve","temple-execution") +
  panel("Native readiness",nativePanel(),"twelve") +
  panel("Native dependency core",dependencyPanel(),"twelve") +
  panel("Host platform foundations",foundationsPanel(),"twelve");

function campaigns() {
  const groups = new Map();
  for (const r of historyRows.slice(1)) {
    const name = r.name.match(/^(Task \d+|Omega(?: [IVX]+)?)(?=\s|[A-Z]|$)/)?.[1] || r.name;
    const group = name === "Omega" ? "Omega I" : name;
    if (!groups.has(group)) groups.set(group,{count:0,size:0,ratio:0,batches:0});
    const row = groups.get(group);
    for (const field of ["count","size","ratio"]) row[field] += r.delta[field];
    row.batches++;
  }
  return tableOf(["Campaign","Rows","Exact Δ","Byte Δ","Δ pp","B / net fn"],
    [...groups.entries()].reverse().map(([k,v]) => [
      esc(k),v.batches,signed(v.count),signed(v.size),v.ratio.toFixed(2),v.count>0 ? fmt(Math.round(v.size/v.count)) : "—"
    ])) + `<p>Each recorded delta belongs to one campaign. Lettered Task batches are grouped by number. The first milestone is a baseline. Rows follow ledger order.</p>`;
}
function activity() {
  const a = data.activity;
  const recent = tableOf(["Milestone","PR","Exact Δ","Byte Δ","Δ pp"],historyRows.slice(-10).reverse().map(r=>
    [esc(r.name),pr(r.pr),signed(r.delta.count),signed(r.delta.size),signed(r.delta.ratio," pp")]));
  return recent + `<h4>Repository activity</h4>` + (a ? `<p>${date(a.observed)} · Up to 100 open PRs</p>
    <p>${a.prs.map(p=>pr(p.number)+(p.draft?" draft":"")).join(" · ") || "No open PRs observed"}</p>
    <p>Media-free CI · ${a.runs.map(r=>link("actions/runs/"+r.id,r.result)).join(" · ") || "No run observed for this SHA"}</p>` :
    `<p>PR queue and CI snapshot unavailable. ${link("pulls","Open PRs")} · ${link("actions","Workflow runs")}</p>`) +
    `<p>Review decisions are not inferred from workflow results.</p>`;
}
$("work").innerHTML = panel("Campaign comparison",campaigns(),"six") + panel("Recent milestones",activity(),"six");

const missing = ["constraints","switches","pickup","holds","pairs","sdk","receipts","portability","native_readiness","dependency_core","platform_foundations","campaign_execution","temple_execution","activity"].filter(k=>data[k]===null);
$("sources").innerHTML = `<div class="row"><h3>Evidence and freshness</h3>
  <small>Schema ${data.schema_version} · Generator ${esc(data.generator_version)}</small></div>
  <p>${data.published ? "Merged main" : "Proposed snapshot based on"} ${commit(data.sha)} · Commit ${date(data.committed)} · Generated ${date(data.generated)}.
  ${missing.length ? "Unavailable here: "+missing.map(esc).join(", ")+"." : ""}</p>
  <p>Only production matches count toward mapped CPU bytes. Assembly, fallback C and unresolved ranges remain uncredited.
  Overlay addresses repeat across stages. The same address belongs to a different interval in each scope.
  Historical tests apply only to their documented inputs. An unknown value or dash does not imply zero.</p>
  <p>Full-system parity, a complete data denominator and research attribution remain unmeasured. Only host portability diagnostics and the native readiness ladder have repeated same-method series.
  This snapshot contains no effort estimates or combined platform score.</p>
  <div class="keyline">${[
    ["config/functions.tsv","C manifest"],["config/layout.tsv","ROM layout"],["config/overlays.tsv","Overlays"],
    ["config/sdk.tsv","SDK"],["config/sdk_external.tsv","External SDK"],["config/sdk_overlap.tsv","SDK overlap"],["config/context.tsv","Context"],
    ["docs/progress-history.tsv","Milestones"],["tools/progress_treemap.py","Partition"],["tracker/records/evidence.json","Receipts"],
    ["docs/semantics.md","Semantic evidence"],["tracker/records/semantic-history.tsv","Semantic history"],
    ["docs/tracker.md","Maintenance"],["tracker/README.md","Data contract"]
  ].map(([p,label])=>source(p,label)).join("")}</div>`;
