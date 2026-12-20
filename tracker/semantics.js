"use strict";

// Semantic classifications apply only to matching C. A gap or SDK tile never
// belongs to the unclassified group, even when its name looks like an address.
const levels = {established:"Established", partial:"Partial", unclassified:"Unclassified"};
const naming = {descriptive:"Descriptive", address:"Address-derived"};
const semanticColors = {established:"#42d9ac", partial:"#f8bd60", unclassified:"#8296bf", outside:"#304158"};
const semanticColor = b => semanticColors[b.semantic?.level || "outside"];

function semanticDetail(s) {
  if (!s) return "";
  const origin = {assigned:"Assigned name", original:"Verified original symbol"}[s.origin] ||
    naming[s.naming] + " name";
  return `<div class="keyline">${key(semanticColors[s.level],levels[s.level])}
    <span>${esc(origin)}</span><span>${esc(s.subsystem)}</span>
    ${s.evidence ? source(s.evidence,"Evidence ↗") : ""}</div>
    ${s.previous ? `<small>Previously <code>${esc(s.previous)}</code></small>` : ""}
    ${s.contract ? `<p>${esc(s.contract)}</p>` : ""}
    ${s.limits ? `<p><span class="warn">Limits</span> · ${esc(s.limits)}</p>` : ""}`;
}

function semanticOverview() {
  const {total:r, contracts:c} = data.semantics;
  const directory = (name, label) => link(`tree/${data.sha}/config/${name}`, label);
  const filter = (field, value, text) =>
    `<button class="link" data-filter="${field}" data-value="${esc(value)}"
      aria-label="Explore ${esc(text)} functions on the code map">${esc(text)}</button>`;

  $("semantic-summary").innerHTML = `<strong>Semantic recovery ↓</strong>
    <span><b>${fmt(r.descriptive)}</b> descriptive names</span>
    <span><b>${fmt(r.established)}</b> established functions</span>
    <span><b>${fmt(r.partial)}</b> partial</span>
    <span><b>${fmt(r.unclassified)}</b> unclassified</span>
    <span><b>${percent(r.established_bytes,r.size)}</b> of matching bytes established</span>`;

  $("names").innerHTML = `<h3>Function names</h3>
    <div class="stat">${fmt(r.count)} <small>matching functions</small></div>
    ${meter(r.descriptive,r.count)}
    <div class="composition">${Object.entries(naming).map(([k,label]) =>
      `${filter("naming",k,label)}<b>${fmt(r[k])}</b><small>${percent(r[k],r.count)}</small>`
    ).join("")}</div>
    <p>Names and understanding are independent. Select a name category or evidence level to explore it on the map.</p>
    <small>${source("docs/semantics.md","Review standard ↗")}</small>`;

  const bars = Object.keys(levels).map(k =>
    `<i style="width:${r.size ? r[k+"_bytes"]/r.size*100 : 0}%;background:${semanticColors[k]}"></i>`).join("");
  $("understanding").innerHTML = `<h3>Understanding</h3>
    <div class="stat">${fmt(r.size)} <small>matching bytes</small></div>
    <div class="meter">${bars}</div>
    <table aria-label="Evidence levels by functions and matching bytes">
      <thead><tr><th>Level</th><th>Functions</th><th>Bytes</th><th>Byte share</th></tr></thead>
      <tbody>${Object.entries(levels).map(([k,label]) =>
        `<tr><td><span class="key">${dot(semanticColors[k])}${filter("level",k,label)}</span></td>
          <td>${fmt(r[k])}</td><td>${fmt(r[k+"_bytes"])}</td><td>${percent(r[k+"_bytes"],r.size)}</td></tr>`
      ).join("")}</tbody></table>
    <details><summary>How to read the levels</summary>
      <p>Established entries explain purpose and behavior. Partial entries document operations with open questions.
      Unclassified functions have no ledger entry yet. Each function contributes its full byte extent to one level.</p>
      ${r.established + r.partial ? directory("semantics","Function evidence ↗") : ""}</details>`;

  $("contracts").innerHTML = `<h3>Shared contracts</h3>
    <div class="metrics">${Object.entries({type:"Types",field:"Fields",signature:"Function signatures"}).map(([k,label]) =>
      `<div class="row"><span>${label}</span><b>${fmt(c[k])}</b></div>`).join("")}</div>
    <p>Counts cover individually documented contracts. The total number to recover is unknown.</p>
    ${c.type + c.field + c.signature ? directory("contracts","Contract evidence ↗") : ""}`;
}

function recoveryTables() {
  function table(rows, mode, field) {
    const bytes = mode === "bytes";
    const heading = {scope:"Scope",subsystem:"Subsystem",revision:"Checkpoint"}[field];
    const unit = bytes ? "Total B" : "Total fn";
    const cell = (label, n, max, color) =>
      `<td data-label="${label}">${fmt(n)}${color ? meter(n,max,color) : ""}</td>`;
    return `<div class="scroll" tabindex="0" role="region" aria-label="Recovery by ${field} in ${mode}">
      <table><thead><tr><th>${heading}</th><th>Named fn</th><th>${unit}</th>
      ${Object.values(levels).map(label=>`<th>${label}</th>`).join("")}</tr></thead>
      <tbody>${rows.map(r => {
        const name = field === "scope" ? title(r.name) : r.name;
        const label = field === "revision" ? esc(name) :
          `<button class="link" data-filter="${field}" data-value="${esc(r.name)}">${esc(name)}</button>`;
        const max = bytes ? r.size : r.count;
        return `<tr><td>${label}</td>${cell("Named fn",r.descriptive,r.count,"var(--ice)")}${cell(unit,max)}
          ${Object.keys(levels).map(k=>cell(levels[k],r[k + (bytes?"_bytes":"")],max,semanticColors[k])).join("")}</tr>`;
      }).join("")}</tbody></table></div>`;
  }
  const units = {functions:"Functions",bytes:"Bytes"};
  modes("recovery-mode",units,mode => {
    const rows = data.semantics.history;
    const delta = k => signed(rows.at(-1)[k] - rows[0][k]);
    const change = rows.length > 1 ?
      `<h4>Change since ${esc(rows[0].name)}</h4>
      <div class="row changes">
        <div><b>${delta("descriptive")}</b> descriptive names</div>
        <div><b>${delta("established")}</b> established functions</div>
        <div><b>${delta("established_bytes")}</b> established bytes</div>
      </div>` : "";
    $("recovery").innerHTML = change +
      `<p>Latest checkpoint first. Naming always counts functions. Bars show each share within the row.</p>` +
      table(rows.slice().reverse(),mode,"revision") +
      `<p>${source("tracker/records/semantic-history.tsv","Checkpoint records ↗")}</p>`;
  });
  $("groups").innerHTML = `<div class="row"><small>Select a group to explore it.</small><div id="group-unit"></div></div>
    <div id="group-table"></div>`;
  let field = "scope", mode = "functions";
  function refresh() {
    const rows = field === "scope" ? data.semantics.scopes : data.semantics.subsystems;
    $("group-table").innerHTML = table(rows,mode,field) + (field === "subsystem" ?
      "<p>Subsystems include reviewed entries only. Unassigned covers the remaining matches.</p>" : "");
  }
  modes("group-mode",{scope:"Scope",subsystem:"Subsystem"},v=>{field=v; refresh();});
  modes("group-unit",units,v=>{mode=v; refresh();});
}

semanticOverview();
recoveryTables();
