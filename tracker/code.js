"use strict";

const hex = n => n.toString(16).toUpperCase().padStart(8,"0");
const blocks = scopes.flatMap(s => s.tiles.map(t => ({...t, level:t.semantic?.level, scope:s.id, area:s.title, size:t.end-t.start})));
const routines = blocks.filter(b => b.status !== "gap");
const maintained = routines.filter(b => b.unit);
const exact = maintained.filter(b => b.status === "match");
const matchColor = "var(--green)";
const interval = b => `<code>${hex(b.start)}–${hex(b.end)}</code>`;
const file = b => source("src/" + b.unit + ".c", b.unit);
const bySize = (a,b) => b.size - a.size;
const metricChoices = {count:"Count",size:"Bytes"};
const measure = (items, mode) => mode === "count" ? items.length : total(items, b => b.size);
const selectOptions = (id, items) => items.forEach(([value,name]) => $(id).add(new Option(name,value)));

function ranking() {
  const by = $("rank-by").value;
  const remaining = coverage.total - coverage.size;
  const sorted = scopes.map(s => ({...s, left:s.size-s.matched, ratio:s.matched/s.size}))
    .sort((a,b) => by === "title" ? a.title.localeCompare(b.title) : b[by]-a[by]);
  $("leaders").innerHTML = sorted.map(s =>
    `<button data-scope="${esc(s.id)}" class="rank-row" aria-label="Zoom to ${esc(s.title)}">
      <span class="row"><span>${esc(s.title)} <small>· ${fmt(s.count)}/${fmt(s.maintained)} exact</small></span>
        <b>${percent(s.matched,s.size)}</b></span>${meter(s.matched,s.size,matchColor)}
      <small class="row"><span>${fmt(s.matched)} B matched</span>
        <span>${fmt(s.left)} B other · ${percent(s.left,remaining,1)}</span></small></button>`
  ).join("") + "<small>Last column shows share of bytes outside matching C.</small>";
  highlightRank();
}
function highlightRank() {
  document.querySelectorAll(".rank-row").forEach(row => row.classList.toggle("active", row.dataset.scope === $("scope").value));
}

function explorer() {
  const pageSize = 10;
  let sort = "size", direction = -1, page = 0;
  let scope = null, hits = [], selected = null, plotted = [];
  const map = $("map");
  const query = $("query");
  const columnNames = {name:"Name", area:"Scope", level:"Understanding", start:"VMA range", size:"Bytes", unit:"Unit",compiler:"Compiler",status:"Status"};
  selectOptions("scope",scopes.map(s => [s.id,s.title]));
  selectOptions("status",Object.entries(labels));
  selectOptions("compiler",[...new Set(maintained.map(t => t.compiler))].sort().map(name => [name,name.toUpperCase()]));
  selectOptions("naming",Object.entries(naming));
  selectOptions("level",Object.entries(levels));
  selectOptions("subsystem",data.semantics.subsystems.map(r=>[r.name,r.name]));
  let colorOf;
  modes("map-mode",{binary:"Matching",semantic:"Understanding"},mode => {
    const semantic = mode === "semantic";
    colorOf = semantic ? semanticColor : b => colors[b.status];
    query.placeholder = semantic ? "Name, address or contract" : "Name, address or unit";
    const legend = semantic ? {...levels, outside:"Outside matching C"} : labels;
    $("legend").innerHTML = Object.entries(legend).map(([k,label]) =>
      key((semantic ? semanticColors : colors)[k],label)).join("");
    // Change the palette in place so that size, keyboard selection and zoom survive.
    for (const b of plotted) b.el.setAttribute("fill",colorOf(b));
  });

  function detail(b) {
    if (!b) {
      $("detail").innerHTML = "<p>No matching intervals. Change the filters or reset the map.</p>";
      return;
    }
    const info = b.unit ? `${file(b)} · ${esc(b.compiler.toUpperCase())}` :
      b.status === "gap" ? "Boundaries inside this range are unknown" : source(b.status === "sdk" ? "tools/progress_treemap.py" : b.name === "startup" ? "asm/startup.s" : "config/context.tsv", "Catalogue");
    $("detail").innerHTML = `<div class="row"><b>${esc(b.name)}</b>${key(colors[b.status], labels[b.status])}</div>
      <small>${esc(b.area)} · ${interval(b)} · ${fmt(b.size)} B · ${info}</small>${semanticDetail(b.semantic)}`;
  }

  function mark(b) {
    if (selected?.el) selected.el.setAttribute("tabindex","-1");
    selected = b;
    detail(b);
    const marker = $("selected");
    marker.style.display = b ? "" : "none";
    if (b) {
      b.el.setAttribute("tabindex","0");
      for (const k of ["x","y","width","height"]) marker.setAttribute(k,b.el.getAttribute(k));
    }
  }

  function rect([x,y,w,h], attrs) {
    return `<rect x="${x}" y="${y}" width="${w}" height="${h}" ${attrs}/>`;
  }
  function drawMap() {
    plotted = blocks.filter(b => !scope || b.scope === scope.id);
    const boxes = plotted.map((b,i) =>
      rect(scope ? b.zoom : b.box, `class="tile" data-index="${i}" tabindex="-1" role="button" fill="${colorOf(b)}"
        aria-label="${esc(b.area)} ${esc(b.name)}, ${hex(b.start)} to ${hex(b.end)}, ${b.size} bytes, ${labels[b.status]}${b.semantic ? ", "+levels[b.level]+", "+naming[b.semantic.naming]+" name" : ""}"`));
    map.innerHTML = `<svg viewBox="${data.map.join(" ")}" preserveAspectRatio="none" aria-label="Byte-weighted map. Arrow keys select intervals. Use the table below for small tiles.">
      ${boxes.join("")}${scope ? "" : scopes.map(s => rect(s.box, 'class="outline"')).join("")}
      <rect id="selected"/></svg>`;
    map.querySelectorAll(".tile").forEach((el,i) => { plotted[i].el = el; });
    if (!scope) {
      for (const s of scopes) {
        const [x,y,w,h] = s.box;
        const button = document.createElement("button");
        button.textContent = s.title;
        button.className = "map-label";
        button.dataset.scope = s.id;
        button.setAttribute("aria-label", "Zoom to " + s.title);
        button.style.left = ((x+w/2)/data.map[2]*100) + "%";
        button.style.top = ((y+h/2)/data.map[3]*100) + "%";
        map.append(button);
      }
    }
    fitLabels();
    $("crumb").innerHTML = scope ?
      `<button id="all" class="link">All scopes</button> &nbsp; / &nbsp; ${esc(scope.title)}` : "All scopes";
    if (scope) $("all").onclick = () => zoom("");
  }

  function fitLabels() {
    map.querySelectorAll(".map-label").forEach(button => {
      const box = scopes.find(s => s.id === button.dataset.scope).box;
      button.hidden = false;
      button.textContent = title(button.dataset.scope);
      if (box[2]/data.map[2]*map.clientWidth < button.offsetWidth+3) {
        button.textContent = button.textContent.slice(0,3) + ".";
      }
      button.hidden = box[2]/data.map[2]*map.clientWidth < button.offsetWidth+3 ||
        box[3]/data.map[3]*map.clientHeight < button.offsetHeight+3;
    });
  }

  function table() {
    const count = Math.ceil(hits.length/pageSize);
    $("results").textContent = fmt(hits.length) + " intervals · " + fmt(total(hits,b=>b.size)) + " B";
    $("pages").textContent = (hits.length ? page+1 : 0) + " / " + count;
    $("prev").disabled = page === 0;
    $("next").disabled = page+1 >= count;
    $("columns").innerHTML = Object.entries(columnNames).map(([k,name]) =>
      `<th scope="col" aria-sort="${sort!==k?'none':direction>0?'ascending':'descending'}">
        <button data-sort="${k}">${name}${sort===k ? direction>0?' ↑':' ↓' : ''}</button></th>`).join("");
    $("hits").innerHTML = hits.slice(page*pageSize,(page+1)*pageSize).map((b,i) =>
      `<tr class="${b===selected ? 'chosen':''}"><td><button class="link" data-row="${page*pageSize+i}">${esc(b.name)}</button></td>
        <td>${esc(b.area)}</td>
        <td>${b.semantic ? key(semanticColors[b.level],levels[b.level]) : "—"}</td>
        <td>${interval(b)}</td><td>${fmt(b.size)}</td>
        <td>${b.unit ? file(b) : "—"}</td><td>${esc(b.compiler?.toUpperCase() || "—")}</td>
        <td>${key(colors[b.status],labels[b.status])}</td></tr>`
    ).join("") || '<tr><td colspan="8">No results for this search.</td></tr>';
  }

  function update() {
    const term = query.value.trim().toLowerCase().replace(/^0x/,"");
    const address = /^[0-9a-f]{8}$/.test(term) ? parseInt(term,16) : null;
    const status = $("status").value, compiler = $("compiler").value;
    const filters = ["level","naming","subsystem"].map(k=>[k,$(k).value]).filter(([,v])=>v);
    // An exact symbol search must still locate a definition when other
    // contracts mention it as a caller or dependency.
    const isSymbol = b => b.name.toLowerCase() === term || b.semantic?.previous?.toLowerCase() === term;
    const symbol = term && plotted.some(isSymbol);
    hits = plotted.filter(b => {
      const s = b.semantic;
      const fields = [b.name,b.scope,b.area,b.unit,b.compiler,b.status,labels[b.status],hex(b.start),
        s?.previous,s?.contract,s?.subsystem,s?.limits];
      const found = (!status || b.status===status) && (!compiler || b.compiler===compiler) &&
        filters.every(([k,v])=>s?.[k]===v) &&
        (address !== null ? b.start<=address && address<b.end :
          symbol ? isSymbol(b) : fields.join(" ").toLowerCase().includes(term));
      b.el.classList.toggle("dim",!found);
      b.el.setAttribute("aria-hidden",!found);
      return found;
    });
    const bytes = scope ? scope.size : coverage.total;
    $("map-size").textContent = `${fmt(total(hits,b=>b.size))} / ${fmt(bytes)} B highlighted`;
    hits.sort((a,b) => direction * (typeof a[sort] === "number" ? a[sort]-b[sort] :
      String(a[sort] || "").localeCompare(b[sort] || "")) || a.scope.localeCompare(b.scope) || a.start - b.start);
    page = 0;
    mark(hits[0]);
    table();
    highlightRank();
  }

  function choose(b) {
    if (!b || b.el.classList.contains("dim")) return;
    page = Math.floor(hits.indexOf(b)/pageSize);
    mark(b);
    table();
  }
  function zoom(id) {
    $("scope").value = id;
    scope = scopes.find(s => s.id===id);
    drawMap();
    update();
  }
  function reset(filter, value) {
    query.value = $("compiler").value = $("status").value = "";
    $("naming").value = $("level").value = $("subsystem").value = "";
    sort = "size";
    direction = -1;
    if (filter) {
      $("status").value = "match";
      $(filter).value = value;
    }
    $("map-mode").children[filter ? 1 : 0].click();
    zoom(filter === "scope" ? value : "");
  }
  $("semantics").onclick = e => {
    const button = e.target.closest("[data-filter]");
    if (!button) return;
    reset(button.dataset.filter, button.dataset.value);
    $("code").scrollIntoView();
    $(button.dataset.filter).focus({preventScroll:true});
  };

  $("rank-by").onchange = ranking;
  $("leaders").onclick = e => {
    const row = e.target.closest("button");
    if (row) {
      zoom(row.dataset.scope);
      $("map-panel").scrollIntoView({block:"nearest"});
    }
  };
  $("scope").onchange = e => zoom(e.target.value);
  for (const id of ["status","compiler","level","naming","subsystem"]) $(id).onchange = update;
  query.oninput = update;
  $("reset").onclick = () => reset();
  $("columns").onclick = e => {
    const field = e.target.dataset.sort;
    if (!field) return;
    direction = sort === field ? -direction : 1;
    sort = field;
    update();
    $("columns").querySelector(`[data-sort="${sort}"]`).focus();
  };
  $("prev").onclick = () => {page--; table();};
  $("next").onclick = () => {page++; table();};
  $("hits").onclick = e => {
    if (e.target.dataset.row) {
      choose(hits[+e.target.dataset.row]);
      $("detail").scrollIntoView({block:"nearest"});
      selected.el.focus({preventScroll:true});
    }
  };
  map.onpointerover = e => {
    if (e.pointerType === "mouse" && e.target.matches(".tile:not(.dim)")) detail(plotted[e.target.dataset.index]);
  };
  map.onpointerleave = () => detail(selected);
  map.onclick = e => {
    if (e.target.dataset.scope) {
      zoom(e.target.dataset.scope);
      $("all").focus({preventScroll:true});
    } else choose(plotted[e.target.dataset.index]);
  };
  map.onfocusin = e => {
    if (e.target.matches(".tile:not(.dim)")) detail(plotted[e.target.dataset.index]);
  };
  map.onkeydown = e => {
    if (!e.target.matches(".tile:not(.dim)")) return;
    const offset = {ArrowLeft:-1,ArrowUp:-1,ArrowRight:1,ArrowDown:1}[e.key];
    if (offset) {
      e.preventDefault();
      choose(hits[(hits.indexOf(selected)+offset+hits.length)%hits.length]);
      selected.el.focus({preventScroll:true});
    } else if (e.key === "Enter" || e.key === " ") {
      e.preventDefault();
      choose(plotted[e.target.dataset.index]);
      $("hits").querySelector(".chosen button")?.focus();
    }
  };
  const largest = blocks.filter(b => b.status==="gap").sort(bySize).slice(0,9);
  $("ranges").innerHTML = largest.map((b,i) =>
    `<div class="range"><span><b>${esc(b.area)}</b><button class="link" data-range="${i}">${interval(b)}</button></span>
      <span>${fmt(b.size)} B</span></div>`).join("") || "<p>No unresolved intervals.</p>";
  $("ranges").onclick = e => {
    const b = largest[e.target.closest("button")?.dataset.range];
    if (b) {
      reset();
      zoom(b.scope);
      choose(b);
      $("map-panel").scrollIntoView();
      b.el.focus({preventScroll:true});
    }
  };
  ranking();
  reset();
  new ResizeObserver(fitLabels).observe(map);
}

function breakdowns() {
  modes("size-mode", metricChoices, mode => {
    const bounds = [4,64,128,256,512,1024,Infinity];
    const bins = bounds.slice(1).map((hi,i) => {
      const lo = bounds[i];
      const items = routines.filter(t => t.size >= lo && t.size < hi);
      return {name:lo + (isFinite(hi) ? "–" + (hi-1) : "+") + " B", value:measure(items,mode),
        series:Object.keys(labels).filter(k=>k!=="gap").map(k => [k,measure(items.filter(b=>b.status===k),mode)])};
    });
    const max = Math.max(1,...bins.map(b=>b.value));
    $("histogram").innerHTML = bins.map(b =>
      `<div class="bar"><div class="row"><span>${b.name}</span><b>${fmt(b.value)}</b></div>
       <span class="meter">${b.series.map(([k,n])=>`<i style="background:${colors[k]};width:${100*n/max}%"></i>`).join("")}</span></div>`
    ).join("") + `<details><summary>Breakdown by status</summary><div class="scroll"><table><thead><tr><th>Bytes</th>
      ${bins[0].series.map(([k])=>`<th>${key(colors[k],labels[k])}</th>`).join("")}</tr></thead><tbody>
      ${bins.map(b=>`<tr><td>${b.name}</td>${b.series.map(([,v])=>`<td>${fmt(v)}</td>`).join("")}</tr>`).join("")}</tbody></table></div></details>
      <p>Reviewed routines only. Unresolved ranges are excluded.</p>`;
  });
  function group(items, field, mode) {
    const counts = new Map();
    for (const t of items) counts.set(t[field], (counts.get(t[field]) || 0) + (mode === "count" ? 1 : t.size));
    return [...counts].sort((a,b) => b[1]-a[1] || a[0].localeCompare(b[0]));
  }
  modes("compiler-mode",metricChoices,mode => {
    const sum = measure(maintained,mode);
    $("compilers").innerHTML = `<div class="stat">${fmt(sum)} <small>maintained ${mode === 'count'?'functions':'bytes'}</small></div>` +
      group(maintained,"compiler",mode).map(([name,n]) => bar(esc(name.toUpperCase())+" · "+percent(n,sum),n,sum)).join("") +
      `<p>Compiler assignments from the manifest. External SDK entries have no local compiler assignment.</p>
      <p>${source("config/gcc_debug_units.tsv","GCC debug units")} · ${source("config/gcc_swap_units.tsv","GCC swap units")} · ${source("config/ido_r4300_mul.tsv","IDO multiply profile")}</p>`;
  });
  modes("unit-mode",{size:"Bytes",count:"Count"},mode => {
    const list = group(exact,"unit",mode);
    function search() {
      const results = list.filter(([k])=>k.toLowerCase().includes($("unit-query").value.trim().toLowerCase()));
      $("units").innerHTML = `<small>${fmt(results.length)} units with matching C</small>` +
        results.map(([name,n])=>bar(file({unit:name}),n,results[0][1],matchColor)).join("");
    }
    $("unit-query").oninput = search;
    search();
  });
}
explorer();
breakdowns();
