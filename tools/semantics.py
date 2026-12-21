"""Evidence for maintained N64 matches, independent of binary credit and names."""
import argparse
import csv
from collections import Counter, defaultdict
from hashlib import sha256
from pathlib import Path
import re

from source_tree import source as unit_source, unit_migrations

from layout import require, rows

LEDGER = Path("config/semantics")
CONTRACTS = Path("config/contracts")
RENAMES = Path("config/semantic-renames.tsv")
HISTORY = Path("tracker/records/semantic-history.tsv")
LEVELS = ("established", "partial", "unclassified")
COUNTS = ("descriptive", *LEVELS, *(k + "_bytes" for k in LEVELS))
REVIEW = "scope start class subsystem evidence contract limits"
IDENT = r"[A-Za-z_]\w*"


def read_table(path, header):
    with path.open(encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE)
        require(reader.fieldnames == header.split(), f"bad header in {path}")
        for r in reader:
            require(None not in r and all(v and v.strip() == v for v in r.values()),
                    f"missing or malformed field in {path}:{reader.line_num}")
            yield r


def identity(r):
    return r["scope"], r["start"]


def address_name(name):
    # Includes both bridge_802ED554 and overlay_earth_func_802ECE30.
    return bool(re.search(r"(?:^|_)[0-9A-Fa-f]{8}$", name))


def migrations(path=RENAMES):
    """The only permitted spelling changes in a retained compiler report."""
    result = {}
    # The same numeric label may belong to two banks. The scope and
    # start identify it uniquely. Keep assigned destinations unambiguous.
    assigned = set()
    for r in read_table(path, "scope start previous name sha256"):
        key = scope, start = identity(r)
        old, new = r["previous"], r["name"]
        prefixes = {"func_"}
        if scope.startswith("overlay_"):
            prefixes.update((scope + "_func_", scope.removeprefix("overlay_") + "_"))
        require(re.fullmatch("[0-9A-F]{8}", start) and old in {p + start for p in prefixes}
                and re.fullmatch("[a-z][a-z0-9_]*", new) and not address_name(new)
                and re.fullmatch("[0-9a-f]{64}", r["sha256"])
                and key not in result and new not in assigned, f"bad migration {key}")
        assigned.add(new)
        result[key] = r
    return result


def historical_digests():
    """Reconstruct the exact old spelling for frozen pre-IX prefix checks.

    Replace only whole, byte-identical records, including scope, digest and
    newline. An altered hash, different bank, extra space or reordered line
    still fails the original frozen prefix SHA-256. Production builds and
    report verification always read the current file directly.
    """
    def line(r, field):
        return f'{r["sha256"]} {r["scope"]}/{r[field]}\n'.encode("ascii")

    previous = {line(r, "name"): line(r, "previous") for r in migrations().values()}
    lines = Path("config/matches.sha256").read_bytes().splitlines(keepends=True)
    return [previous.get(raw, raw) for raw in lines]


def evidence(path):
    require(re.fullmatch(r"(?:docs|tools|src|ps1)/(?:[\w-]+/)*[\w.-]+\.(?:md|py|tsv|h|c)", path)
            and Path(path).is_file(), f"missing or unsafe evidence {path}")


def reviews(paths, matches):
    result = {}
    for path in paths:
        for r in read_table(path, REVIEW):
            key = identity(r)
            require(key in matches and key not in result, f"duplicate or nonmatching review {key}")
            require(r["class"] in LEVELS[:2] and r["contract"] != "-"
                    and (r["class"] == "established" or r["limits"] != "-")
                    and re.fullmatch(r"[\w][\w /&+(),.-]*", r["subsystem"]), f"incomplete review {key}")
            evidence(r["evidence"])
            result[key] = r
    return result


def contracts(paths, matches):
    # Count only individually documented facts. This is a drift check on
    # source identifiers, not an inference of structure layout or ABI.
    totals = dict.fromkeys(("type", "field", "signature"), 0)
    seen = set()
    signatures = {(r["name"], str(unit_source(r["unit"]))) for r in matches.values()}
    sources = {}
    for path in paths:
        for r in read_table(path, "kind identifier source evidence contract"):
            kind, name, source = r["kind"], r["identifier"], r["source"]
            require(kind in totals and (kind, name) not in seen and r["contract"] != "-"
                    and re.fullmatch(r"src/(?:[\w-]+/)*[\w-]+\.[ch]", source), f"bad contract {name}")
            evidence(r["evidence"])
            if source not in sources:
                text = re.sub(r"/\*.*?\*/|//[^\n]*", " ", Path(source).read_text(), flags=re.S)
                sources[source] = set(re.findall(IDENT, text))
            parts = name.split(".")
            require(len(parts) == (2 if kind == "field" else 1) and set(parts) <= sources[source],
                    f"stale identifier {source} {name}")
            if kind == "signature":
                require((name, source) in signatures, f"not a matching definition {name}")
            totals[kind] += 1
            seen.add((kind, name))
    return totals


def summarize(items):
    counts = Counter()
    for size, info in items:
        counts[info["naming"]] += 1
        counts[info["level"]] += 1
        counts[info["level"] + "_bytes"] += size
    return complete({k: counts[k] for k in COUNTS})


def complete(values):
    count = sum(values[k] for k in LEVELS)
    size = sum(values[k + "_bytes"] for k in LEVELS)
    require(0 <= values["descriptive"] <= count, "semantic naming count")
    for k in LEVELS:
        n, b = values[k], values[k + "_bytes"]
        require(0 <= 4*n <= b and b % 4 == 0 and bool(n) == bool(b), "semantic class totals")
    return dict(values, count=count, size=size, address=count-values["descriptive"])


def measure(manifest):
    matches = {identity(r): r for r in manifest if r["status"] == "match"}
    require(len(matches) == sum(r["status"] == "match" for r in manifest), "duplicate match")
    ledgers = sorted(LEDGER.glob("*.tsv"))
    reviewed = reviews(ledgers, matches)
    changes = migrations()
    digests = {key: value for value, key in (line.split() for line in
               Path("config/matches.sha256").read_text().splitlines())}
    for key, m in changes.items():
        require(key in reviewed and matches[key]["name"] == m["name"]
                and digests.get(m["scope"] + "/" + m["name"]) == m["sha256"],
                f"stale migration or missing review {key}")
    for key, move in unit_migrations().items():
        require(key in matches and matches[key]["unit"] == move["unit"]
                and digests.get(move["scope"] + "/" + matches[key]["name"]) == move["sha256"],
                f"stale unit migration {key}")
    facts = contracts(sorted(CONTRACTS.glob("*.tsv")), matches)
    items = {}
    groups = {"scopes": defaultdict(list), "subsystems": defaultdict(list)}
    for key, r in matches.items():
        a = reviewed.get(key, {})
        numeric = address_name(r["name"])
        # All current working names are project descriptions. A donor's
        # symbol never supplies original-name provenance for this target.
        info = dict(level=a.get("class", "unclassified"),
                    naming="address" if numeric else "descriptive",
                    origin=None if numeric else "assigned",
                    subsystem=a.get("subsystem", "Unassigned"), evidence=a.get("evidence"),
                    contract=a.get("contract"), limits=None if a.get("limits") == "-" else a.get("limits"),
                    previous=changes.get(key, {}).get("previous"))
        item = int(r["end"], 16)-int(r["start"], 16), info
        items[key] = item
        groups["scopes"][r["scope"]].append(item)
        groups["subsystems"][info["subsystem"]].append(item)
    totals = {sub: [dict(name=name, **summarize(group)) for name, group in sorted(index.items())]
              for sub, index in groups.items()}
    # Pin just the inputs to the naming and classification series. Do not
    # fork binary milestone history, dates, or ROM-denominator arithmetic.
    fingerprint = sha256()
    for path in [Path("config/functions.tsv"), RENAMES, *ledgers]:
        fingerprint.update(str(path).encode() + b"\0" + path.read_bytes() + b"\0")
    return dict(total=summarize(items.values()), contracts=facts, **totals), items, fingerprint.hexdigest()


def history(total, digest, record=None, path=HISTORY):
    fields = ("name", "inputs", *COUNTS)
    series = []
    last = None
    for r in read_table(path, " ".join(fields)):
        name, last = r["name"], r["inputs"]
        require(re.fullmatch("[a-f0-9]{64}", last) and re.fullmatch(r"[\w .+-]{1,64}", name)
                and all(x["name"] != name for x in series), f"bad semantic checkpoint {name}")
        series.append(dict(name=name, **complete({k: int(r[k]) for k in COUNTS})))
    if record:
        require(re.fullmatch(r"[\w .+-]{1,64}", record) and digest != last
                and all(x["name"] != record for x in series), "duplicate or invalid checkpoint")
        with path.open("a", encoding="utf-8", newline="") as f:
            csv.writer(f, delimiter="\t", lineterminator="\n").writerow(
                [record, digest, *(total[k] for k in COUNTS)])
        return history(total, digest, path=path)
    require(series and digest == last and series[-1] == dict(name=series[-1]["name"], **total),
            "stale semantic history, run tools/semantics.py --record LABEL")
    return series


def attach(manifest, scopes):
    result, items, digest = measure(manifest)
    for scope in scopes:
        for tile in scope["tiles"]:
            if tile["status"] == "match":
                size, tile["semantic"] = items.pop((scope["id"], f'{tile["start"]:08X}'))
                require(tile["end"] - tile["start"] == size, "semantic tile size")
    require(not items, "missing semantic tiles")
    result["history"] = history(result["total"], digest)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--record", metavar="LABEL", help="append a measured semantic checkpoint")
    args = parser.parse_args()
    data, _, digest = measure(rows("config/functions.tsv"))
    history(data["total"], digest, args.record)
    print(data["total"], data["contracts"])
