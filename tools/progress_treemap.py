"""ROM-free, byte-weighted map of reviewed function extents and unresolved ranges."""

from dataclasses import dataclass
from xml.sax.saxutils import escape

from layout import layout, rows

SVG_WIDTH, SVG_HEIGHT = 1440, 850
MAP = (24, 100, 1392, 620)
COLORS = {
    "match": "#36b89a",
    "nonmatch": "#e1a74d",
    "context": "#7796bd",
    "sdk": "#7796bd",
    "gap": "#39495d",
}
LABELS = {
    "match": "Matching C",
    "nonmatch": "Maintained C fallback",
    "context": "Maintained assembly",
    "sdk": "Catalogued SDK (not matching C credit)",
    "gap": "Unresolved / other mapped bytes",
}


@dataclass(frozen=True)
class Block:
    scope: str
    start: int
    end: int
    name: str
    status: str
    unit: str = ""

    @property
    def size(self):
        return self.end - self.start


def partition_blocks(regions, entries):
    """Fill every mapped byte once; deduplicate exact reviewed aliases only."""
    bounds = {}
    for r in regions:
        if r.role not in ("cpu", "asm"):
            continue
        scope = "global" if r.name == "startup" else r.name
        a, b = r.vma, r.vma + r.end - r.start
        if scope in bounds:
            if bounds[scope][1] != a:
                raise ValueError(f"noncontiguous mapped scope {scope}")
            a = bounds[scope][0]
        bounds[scope] = (a, b)

    by_scope = {scope: {} for scope in bounds}
    for entry in entries:
        if entry.scope not in bounds:
            raise ValueError(f"unknown scope: {entry.scope}")
        a, b = bounds[entry.scope]
        if not a <= entry.start < entry.end <= b:
            raise ValueError(f"out-of-range block: {entry}")
        key = (entry.start, entry.end)
        previous = by_scope[entry.scope].get(key)
        if previous:
            # A maintained C entry owns its extent before external SDK aliases.
            if previous.status in ("match", "nonmatch") and entry.status == "sdk":
                continue
            if previous.status == entry.status == "sdk" and previous.name == entry.name:
                continue
            raise ValueError(f"duplicate reviewed extent: {entry}")
        by_scope[entry.scope][key] = entry

    groups = {}
    for scope, (a, b) in bounds.items():
        blocks = []
        cursor = a
        for entry in sorted(by_scope[scope].values(), key=lambda e: e.start):
            if entry.start < cursor:
                raise ValueError(f"overlapping reviewed extent: {entry}")
            if entry.start > cursor:
                blocks.append(Block(scope, cursor, entry.start, "Unresolved range", "gap"))
            blocks.append(entry)
            cursor = entry.end
        if cursor < b:
            blocks.append(Block(scope, cursor, b, "Unresolved range", "gap"))
        groups[scope] = blocks
    return groups


def collect():
    entries = [
        Block(r["scope"], int(r["start"], 16), int(r["end"], 16),
              r["name"], r["status"], r["unit"])
        for r in rows("config/functions.tsv")
    ]
    for path, status in (("config/context.tsv", "context"),
                         ("config/sdk.tsv", "sdk"),
                         ("config/sdk_external.tsv", "sdk")):
        for r in rows(path):
            a = int(r["start"], 16)
            entries.append(Block("global", a, a + int(r["size"]), r["name"], status))
    regions = layout()[0]
    # Startup is maintained assembly with its own section, so no catalogue lists it.
    entries += [Block("global", r.vma, r.vma + r.end - r.start, r.name, "context") for r in regions if r.role == "asm"]
    return partition_blocks(regions, entries)


def tiles(items, rect, weight):
    """Deterministic balanced binary treemap; every area is proportional to bytes."""
    if not items:
        return
    if len(items) == 1:
        yield items[0], rect
        return
    items = sorted(items, key=weight, reverse=True)
    total = sum(map(weight, items))
    acc = 0
    best = (float("inf"), 1, 0)
    for i, item in enumerate(items[:-1], 1):
        acc += weight(item)
        best = min(best, (abs(total - 2 * acc), i, acc))
    _, i, acc = best
    fraction = acc / total
    x, y, w, h = rect
    if w >= h:
        cut = w * fraction
        left, right = (x, y, cut, h), (x + cut, y, w - cut, h)
    else:
        cut = h * fraction
        left, right = (x, y, w, cut), (x, y + cut, w, h - cut)
    yield from tiles(items[:i], left, weight)
    yield from tiles(items[i:], right, weight)


def group_size(item):
    return sum(b.size for b in item[1])


def label(scope):
    return "Resident" if scope == "global" else scope.removeprefix("overlay_").title()


def coords(rect):
    return " ".join(f'{key}="{value:.5f}"' for key, value in zip(("x", "y", "width", "height"), rect))


def render(groups, snapshot):
    n, matched, total = snapshot
    blocks = [b for group in groups.values() for b in group]
    if (sum(b.status == "match" for b in blocks),
        sum(b.size for b in blocks if b.status == "match"),
        sum(b.size for b in blocks)) != snapshot:
        raise ValueError("treemap does not reconcile with dashboard")
    out = [
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {SVG_WIDTH} {SVG_HEIGHT}" role="img" aria-labelledby="title desc">',
        '<title id="title">Absolute Zero — function treemap</title>',
        f'<desc id="desc">{matched / total:.4%} matching C. {n:,} matching functions. Every reviewed function is a byte-weighted tile; gaps are not function estimates. Open the SVG directly for tile details.</desc>',
        '<style>.tile{stroke:#101d2d;stroke-width:.35;stroke-opacity:.8}.tile:hover{stroke:#fff;stroke-width:2;stroke-opacity:1}.scope{fill:none;stroke:#b6c9dc;stroke-width:1.6;pointer-events:none}.scope-label{fill:#fff;font-size:18px;font-weight:700;paint-order:stroke;stroke:#101d2d;stroke-width:4;stroke-linejoin:round;pointer-events:none}</style>',
        '<rect x="1" y="1" width="1438" height="848" rx="15" fill="#0d1826" stroke="#34495e"/>',
        '<g font-family="system-ui,sans-serif" fill="#e6edf5">',
        '<text x="24" y="32" font-size="15" letter-spacing="2" fill="#9fb3c8">ABSOLUTE ZERO / FUNCTION TREEMAP</text>',
        f'<text x="24" y="75" font-size="35" font-weight="700" fill="#64d8ff">{matched / total:.2%}</text>',
        f'<text x="1416" y="46" text-anchor="end" font-size="23" font-weight="600">{n:,} matching functions</text>',
        f'<text x="1416" y="76" text-anchor="end" font-size="17" fill="#9fb3c8">{matched:,} / {total:,} mapped CPU bytes</text>',
    ]
    for (scope, group), rect in tiles(list(groups.items()), MAP, group_size):
        x, y, w, h = rect
        size = sum(b.size for b in group)
        done = sum(b.size for b in group if b.status == "match")
        out.append(f'<g><title>{escape(label(scope))}: {done:,} / {size:,} bytes ({done/size:.2%})</title>')
        for b, box in tiles(group, rect, lambda block: block.size):
            detail = f"{b.name} · {b.scope} · 0x{b.start:08X}–0x{b.end:08X} · {b.size:,} bytes · {LABELS[b.status]}"
            if b.unit:
                detail += f" · {b.unit}"
            out.append(f'<rect class="tile" {coords(box)} fill="{COLORS[b.status]}"><title>{escape(detail)}</title></rect>')
        out.append(f'<rect class="scope" {coords(rect)}/>')
        out.append(f'<text class="scope-label" x="{x+5:.5f}" y="{y+21:.5f}">{escape(label(scope))} {done/size:.0%}</text>')
        out.append('</g>')
    legend = [("match", "Matching C"), ("nonmatch", "C fallback"),
              ("sdk", "Catalogued SDK / maintained assembly"), ("gap", "Unresolved / other bytes")]
    for x, (key, name) in zip((24, 292, 530, 920), legend):
        out += [f'<rect x="{x}" y="744" width="18" height="18" rx="3" fill="{COLORS[key]}"/>',
                f'<text x="{x+26}" y="759" font-size="16">{name}</text>']
    out += [
        '<text x="24" y="795" font-size="16" fill="#9fb3c8">Area = bytes • scope boundaries preserve overlay identity • open the SVG for function names, addresses and sizes.</text>',
        '<text x="24" y="823" font-size="15" fill="#9fb3c8">Gray ranges can contain multiple functions, padding, or uncertain boundaries. External SDK bytes are not credited to matching C.</text>',
        '</g>', '</svg>',
    ]
    return "\n".join(out) + "\n"
