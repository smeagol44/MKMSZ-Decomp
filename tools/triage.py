"""Intersect the reproducible compiler sweep with current scoped, bounded work."""

from collections import Counter

from batch import ROOT, PROFILES
from layout import OUT, require, rows
from native import records


def best(row):
    scores = {p: int(row[p]) for p in PROFILES if row[p] != "-"}
    if not scores:
        return None, []
    low = min(scores.values())
    return low, [p for p, value in scores.items() if value == low]


def report():
    def key(row):
        return row["scope"], row["entry"], row["bytes"]

    manifest = rows("config/queue_task2.tsv")
    scores = rows(ROOT / "scores.tsv")
    require(list(map(key, scores)) == list(map(key, manifest)), "run make batch")
    todo = {key(r): r for r in rows(OUT / "queue.tsv")}
    exact = {
        (r["scope"], r["start"], str(int(r["end"], 16) - int(r["start"], 16)))
        for r in records()
        if r["status"] == "match"
    }
    counts = Counter()
    work = []
    for row in scores:
        k = key(row)
        cost, profiles = best(row)
        require((row["status"] == "exact") == (cost == 0), k)
        if k in exact:
            counts["reviewed"] += 1
            counts["also_exact"] += cost == 0
        if k in todo and cost is not None:
            current = todo[k]
            counts["remaining_exact"] += cost == 0
            units = current["adjacent_units"]
            calls = int(current["calls"])
            priority = (cost != 0, not units, cost / int(row["bytes"]), -calls, k)
            work.append((priority, (*k, cost, ",".join(profiles), calls, units or "-")))
    lines = ["scope\tentry\tbytes\tword_edits\tprofiles\tcalls\tadjacent_units"]
    lines.extend("\t".join(map(str, fields)) for _, fields in sorted(work))
    (ROOT / "review.tsv").write_text("\n".join(lines) + "\n")
    for end in (3, 5, 7):
        compiled = [r for r in scores if any(r[p] != "-" for p in PROFILES[:end])]
        hits = [r for r in compiled if any(r[p] == "0" for p in PROFILES[:end])]
        print(
            end,
            "profiles,",
            len(compiled),
            "compiled,",
            len(hits),
            "exact,",
            sum(int(r["bytes"]) for r in hits),
            "bytes",
        )
    print(dict(counts))


if __name__ == "__main__":
    report()
