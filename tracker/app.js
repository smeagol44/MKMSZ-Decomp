"use strict";

const data = window.SNAPSHOT;
const $ = id => document.getElementById(id);
const esc = value => String(value).replace(/[&<>"']/g, ch => ({
  "&":"&amp;", "<":"&lt;", ">":"&gt;", '"':"&quot;", "'":"&#39;"
})[ch]);
const fmt = value => value == null ? "Unknown" : value.toLocaleString("en-US");
const percent = (n, total, digits = 2) => total ? (100 * n / total).toFixed(digits) + "%" : "—";
const ratio = row => row.size / row.total * 100;
const signed = (n, suffix = "") => n == null ? "—" : (n > 0 ? "+" : "") +
  (suffix ? n.toFixed(2) : fmt(n)) + suffix;
const total = (items, value = x => x) => items.reduce((acc, x) => acc + value(x), 0);
const home = "https://github.com/" + data.repo;
const link = (path, title) => `<a href="${home}/${esc(path)}">${esc(title)}</a>`;
const source = (path, title) => link(`blob/${data.sha}/${path}`, title || path);
const commit = sha => link("commit/" + sha, sha.slice(0, 8));
const pr = n => n ? link("pull/" + n, "#" + n) : "—";
const date = stamp => stamp ? stamp.slice(0, 16).replace("T", " ") + " UTC" : "Time unknown";
const dot = color => `<i class="dot" style="--color:${color}"></i>`;
const key = (color, title) => `<span class="key">${dot(color)}${esc(title)}</span>`;
const meter = (n, max, color = "var(--ice)") =>
  `<span class="meter"><i style="width:${max ? n / max * 100 : 0}%;background:${color}"></i></span>`;
const bar = (name, value, max, color) => `<div class="bar"><div class="row"><span>${name}</span>
  <b>${fmt(value)}</b></div>${meter(value, max, color)}</div>`;
const colors = {match:"#32c599", nonmatch:"#f4b85b", sdk:"#81a2cf", context:"#b7cbea", gap:"#465972"};
const labels = {match:"Matching C", nonmatch:"C fallback", sdk:"Catalogued SDK", context:"Maintained assembly", gap:"Unresolved / other"};
const scopes = data.scopes;
const title = id => scopes.find(s => s.id === id).title;
const coverage = data.coverage;
const historyRows = data.history.map((r, i, all) => {
  const last = all[i - 1];
  return {...r, ratio:ratio(r), delta:last ? {
    ratio:ratio(r) - ratio(last), size:r.size - last.size, count:r.count - last.count
  } : {}, changed:last && r.total !== last.total};
});

function modes(id, choices, render) {
  const node = $(id);
  node.className = "modes";
  node.innerHTML = Object.values(choices).map(s => `<button>${esc(s)}</button>`).join("");
  function select(i) {
    [...node.children].forEach((button, j) => button.setAttribute("aria-pressed", i === j));
    render(Object.keys(choices)[i]);
  }
  [...node.children].forEach((button, i) => button.onclick = () => select(i));
  select(0);
}

const icons = {
  gauge:"M3 18a10 10 0 1 1 18 0M12 14l5-6M10 14a2 2 0 1 0 4 0 2 2 0 1 0-4 0",
  bytes:"M3 7l9-4 9 4-9 4zM3 12l9 4 9-4M3 17l9 4 9-4",
  code:"M7 6l-6 6 6 6M17 6l6 6-6 6M14 3l-4 18",
  shield:"M12 2l8 3v7c0 5-5 8-8 10-3-2-8-5-8-10V5zM8 11l3 3 5-5",
  growth:"M2 18l7-7 4 4 9-10M15 5h7v7"
};
function caption(icon, name) {
  return `<div class="caption"><svg width="17" height="17" viewBox="0 0 24 24" fill="none" stroke="currentColor"
    stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="${icons[icon]}"/></svg>${name}</div>`;
}

// The SDK's reproduced count already excludes routines held as matching C.
// Use the independent census, never the unclaimed remainder, to exclude zeros.
function decompiled(snapshot) {
  const {coverage, sdk, census} = snapshot;
  if (!sdk) return null;
  const zeros = census.bytes.zero_candidate;
  const assembly = sdk.game.assembly;
  const external = sdk.sdk.reproduced;
  const total = coverage.total - assembly - zeros;
  const size = coverage.size + external;
  if (![zeros, assembly, external, total, size].every(n => Number.isSafeInteger(n) && n >= 0)
      || !total || size > total) return null;
  // A single outstanding word must never round up to completion.
  const label = size === total ? "100%" : percent(size,total) === "100.00%" ? "&gt;99.99%" : percent(size,total);
  return {size, total, label, assembly, zeros, external};
}

function overview() {
  const {count, size, total:bytes, maintained} = coverage;
  const progress = decompiled(data);
  const detail = progress ? [
    "Matching C + externally reproduced SDK routines, counted once.",
    fmt(size) + " + " + fmt(progress.external) + " bytes.",
    "Excludes " + fmt(progress.assembly) + " bytes of maintained assembly and " +
      fmt(progress.zeros) + " zero-filled bytes."
  ].join(" ") : "Decompilation evidence unavailable";
  const latest = historyRows.at(-1);
  const build = data.receipts?.build;
  const results = Object.values(build?.results || {});
  const identical = results.filter(v => v === "identical").length;
  const failed = results.includes("different");
  const missing = results.some(v => v == null || v === "not run");
  const kpi = $("kpis");
  $("meta").innerHTML = `<div><span class="tag">N64</span><strong>Mortal Kombat Mythologies: Sub-Zero</strong>
    <span>USA Rev. 0</span></div><div><span class="tag ${data.published ? "" : "warn"}">${data.published ? "Merged main" : "Proposed preview"}</span>
    <code>${commit(data.sha)}</code> <time>${date(data.generated)}</time></div>`;
  kpi.innerHTML = `
    <article class="three" id="coverage">
      ${caption("gauge","Decompiled")}
      <div class="gauge">
        <svg viewBox="0 0 160 80" aria-hidden="true">
          <path d="M10 74a70 70 0 0 1 140 0" stroke="#233d51" stroke-width="11" fill="none" stroke-linecap="round"/>
          <path d="M10 74a70 70 0 0 1 140 0" pathLength="100" stroke="#65d9fa" stroke-width="11" fill="none"
            stroke-dasharray="${progress ? ratio(progress) : 0} 100" stroke-linecap="${progress?.size ? 'round' : 'butt'}"/>
        </svg>
        <b>${progress?.label ?? "—"}</b>
      </div>
      <small><a href="#sdk" title="${detail}">${progress ?
        fmt(progress.size) + " / " + fmt(progress.total) + " eligible bytes" : "Evidence unavailable"}</a></small>
    </article>
    <article class="two" id="matching-c">${caption("bytes","Matching C")}
      <div class="value">${percent(size,bytes)}</div>
      ${meter(size,bytes,"var(--green)")}
      <small>${fmt(size)} / ${fmt(bytes)} CPU bytes</small>
    </article>
    <article class="two">${caption("code","Exact C functions")}
      <div class="value good">${fmt(count)} <span>/ ${fmt(maintained)}</span></div>
      ${meter(count,maintained,"var(--green)")}
      <small>${fmt(maintained-count)} fallbacks · ${fmt(data.composition.nonmatch)} B</small>
    </article>
    <article class="three" id="roms">${caption("shield","ROM comparisons")}
      ${build ? `<div class="value ${failed ? 'bad' : ''}">${missing && !identical ? '—' : identical} / 3 <span>${failed ? 'mismatch' : 'identical'}</span></div>
      <div class="build-icons">${Object.entries(build.results).map(([k,v]) =>
        `<span><b>${v === 'identical' ? '✓' : v === 'different' ? '×' : '?'}</b>${esc(k)}</span>`).join("")}</div>
      <small><a class="warn" href="#checks">Historical</a> · ${commit(build.revision)} · ${pr(build.pr)}</small>` : "<p>No verification receipt</p>"}
    </article>
    <article class="two">${caption("growth","Latest milestone")}
      <div class="value ${latest.delta.size < 0 ? 'bad' : 'good'}">${signed(latest.delta.size)} <span>B</span></div>
      <small>${signed(latest.delta.count)} exact · ${signed(latest.delta.ratio," pp")}</small>
      <small>${esc(latest.name)} · ${pr(latest.pr)}</small>
    </article>`;
}

function composition(mode) {
  const cpu = mode === "cpu";
  const entries = cpu ? Object.entries(data.composition).map(([k,n]) => [labels[k], n, colors[k]]) : [
    ["Mapped CPU", data.storage.cpu, "#66dafa"], ["Data & tables",data.storage.data,"#47dbab"],
    ["Resources",data.storage.resources,"#627fa8"], ["Header, boot & RSP",data.storage.boot,"#ad9bff"],
    ["Fill",data.storage.fill,"#f4b85b"], ["Unknown",data.storage.unknown,"#a9b6c8"]
  ];
  const sum = total(entries, r => r[1]);
  let edge = 0;
  const stops = entries.map(([,n,color]) => {
    const start = edge;
    edge += n / sum * 100;
    return `${color} ${start}% ${edge}%`;
  });
  $("donut").innerHTML = `<div class="ring" style="background:conic-gradient(${stops.join(",")})">
      <div><strong>${fmt(sum)}</strong><small>${cpu ? "CPU" : "ROM"} bytes</small></div></div>
    <div class="composition">${entries.map(([name,n,color]) =>
      `${key(color,name)}<b>${fmt(n)} B</b><small>${n && n/sum < 0.0001 ? "&lt;0.01%" : percent(n,sum)}</small>`).join("")}</div>`;
}

function trend() {
  const chart = $("plot");
  const rows = historyRows;
  let selected = rows.length - 1;
  let unit = "ratio";
  let points;
  $("milestone").innerHTML = `<div><select aria-label="Inspect milestone" id="history-select">${rows.map((r,i) =>
    `<option value="${i}">${esc(r.name)}</option>`).join("")}</select><span id="history-link"></span></div>
    <div id="deltas" aria-live="polite"></div>`;
  const choose = $("history-select");
  choose.onchange = () => inspect(+choose.value);

  function inspect(i) {
    selected = i;
    choose.value = i;
    const r = rows[i], d = r.delta;
    $("history-link").innerHTML = pr(r.pr);
    $("deltas").innerHTML = `<b>${percent(r.size,r.total)}</b>
      <span>${fmt(r.size)} / ${fmt(r.total)} B · ${fmt(r.count)} exact</span>
      ${i ? `<span class="${d.size < 0 ? 'bad' : 'good'}">${signed(d.size)} B · ${signed(d.count)} · ${signed(d.ratio," pp")}</span>` : "<span>Baseline</span>"}
      ${r.changed ? '<span class="warn">Denominator changed</span>' : ""}`;
    const [x,y] = points[i];
    $("marker").setAttribute("transform", `translate(${x} 0)`);
    $("point").setAttribute("cy",y);
    const tooltip = $("tooltip");
    tooltip.textContent = `${r.name}  ·  ${unit === "ratio" ? percent(r.size,r.total) : fmt(r[unit])}${r.pr ? "  ·  #" + r.pr : ""}`;
    tooltip.style.left = Math.max(0, Math.min(chart.clientWidth - tooltip.offsetWidth, x - tooltip.offsetWidth / 2)) + "px";
    tooltip.style.top = (y < 38 ? y + 13 : y - 36) + "px";
  }
  function draw() {
    const w = chart.clientWidth, h = chart.clientHeight;
    // A hidden chart can have zero width while capturing another section.
    // ResizeObserver redraws it when the axis margins fit again.
    if (w <= 62 || h <= 80) return;
    const left = unit === "size" ? 52 : 42, right = w - 10;
    const top = 12, bottom = h - 68;
    const maximum = Math.max(1, ...rows.map(r => r[unit]));
    const step = unit === "ratio" ? 5 : unit === "count" ? 100 : 10000;
    const ceiling = Math.ceil(maximum / 4 / step) * step * 4;
    const span = (right - left) / Math.max(1, rows.length - 1);
    const values = rows.map(r => r.delta[unit] || 0);
    const low = Math.min(0,...values), high = Math.max(0,...values);
    const scale = 30 / (high - low || 1), base = h - 24 + low * scale;
    const grid = Array.from({length:5}, (_,i) => {
      const y = bottom - (bottom-top)*i/4, n = ceiling*i/4;
      const tick = unit === "ratio" ? n + "%" : unit === "size" ? n/1000 + "k" : fmt(n);
      return `<path d="M${left} ${y}H${right}" stroke="#2b4055" stroke-dasharray="3 4"/>
        <text x="${left-9}" y="${y+4}" text-anchor="end">${tick}</text>`;
    });
    points = rows.map((r,i) => [left+i*span, bottom-r[unit]*(bottom-top)/ceiling]);
    const path = points.map(p => p.join(",")).join(" ");
    const labels = points.map(([x,y],i) => {
      const last = i === rows.length-1;
      const show = last || i === 0 || (i % Math.ceil(84/span) === 0 && x < right-78);
      const delta = values[i]*scale;
      return `<rect x="${x-span*.34}" y="${base-Math.max(0,delta)}" width="${span*.68}" height="${Math.abs(delta)}" fill="${delta<0?'#ff828a':'#38bd9c'}"/>
        ${show ? `<circle cx="${x}" cy="${y}" r="3" fill="#67dcff" stroke="#102234"/>
        <text x="${x}" y="${h-4}" text-anchor="${last?'end':i?'middle':'start'}">${rows[i].pr ? "#" + rows[i].pr : "M" + (i+1)}</text>` : ""}`;
    });
    chart.innerHTML = `<svg width="100%" height="100%" role="img" aria-label="Historical ${unit} and net change per milestone. Select a milestone below for values.">
      <defs><linearGradient id="shade" x2="0" y2="1"><stop stop-color="#38c9ff" stop-opacity=".26"/><stop offset="1" stop-color="#38c9ff" stop-opacity=".02"/></linearGradient></defs>
      ${grid.join("")}
      <polygon points="${left},${bottom} ${path} ${right},${bottom}" fill="url(#shade)"/>
      <polyline points="${path}" fill="none" stroke="#64d9fa" stroke-width="2.5" stroke-linejoin="round"/>
      <text x="${left-9}" y="${h-32}" text-anchor="end">Δ</text>
      <path d="M${left} ${base}H${right}" stroke="#34465b"/>${labels.join("")}
      <g id="marker"><path d="M0 ${top}V${h-22}" stroke="#94cbe6" stroke-dasharray="3 4"/>
      <circle id="point" r="5" fill="#66dafa" stroke="#142336" stroke-width="2"/></g></svg><div id="tooltip"></div>`;
    const pick = e => inspect(Math.min(rows.length-1, Math.max(0,Math.round((e.clientX-chart.getBoundingClientRect().left-left)/span))));
    chart.onpointermove = e => { if (e.pointerType === "mouse") pick(e); };
    chart.onclick = pick;
    inspect(selected);
  }
  modes("history-mode",{ratio:"Coverage",size:"Bytes",count:"Functions"}, v => {unit = v; draw();});
  new ResizeObserver(draw).observe(chart);
}

overview();
trend();
modes("mix-mode",{cpu:"CPU",rom:"Whole ROM"},composition);
function navState() {
  const active = [...document.querySelectorAll("main>section")].filter(s => s.getBoundingClientRect().top <= 80).at(-1);
  document.querySelectorAll("nav a").forEach(a => {
    if (a.hash === "#" + (active?.id || "overview")) a.setAttribute("aria-current","location");
    else a.removeAttribute("aria-current");
  });
}
window.addEventListener("scroll",navState,{passive:true});
navState();
