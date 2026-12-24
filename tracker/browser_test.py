"""Smoke test the Pages subpath and the same offline assets on a narrow touchscreen."""
import os
from pathlib import Path
from urllib.parse import urlsplit

from playwright.sync_api import sync_playwright

SITE = Path("build/tracker").resolve()
SCREENS = Path("build/screens")
BASE = "https://smeagol44.github.io/MKMSZ-Decomp/"


def semantic_checks(page, width):
    get = page.locator
    sem = page.evaluate("SNAPSHOT.semantics")
    total = sem["total"]
    assert get("#groups tbody tr").count() == len(sem["scopes"])
    assert get("#recovery tbody tr").count() == len(sem["history"])
    assert f'{total["descriptive"]:,}' in get("#names").inner_text()
    assert f'{total["size"]:,}' in get("#understanding").inner_text()
    get("#semantics").screenshot(path=SCREENS/f"semantics-{width}.png")
    get("#recovery-mode button").last.click()
    assert get("#recovery tbody tr").first.locator("td").nth(3).inner_text() == f'{total["established_bytes"]:,}'
    get("#group-mode button").last.click()
    get("#group-unit button").last.click()
    assert get("#groups tbody tr").count() == len(sem["subsystems"])
    group = get("#groups button[data-filter]").first
    if width < 680:
        group.tap()
    else:
        group.press("Enter")
    assert get("#subsystem").input_value() == sem["subsystems"][0]["name"]
    assert get("#map .tile:not(.dim)").count() == sem["subsystems"][0]["count"]
    assert get("#map-mode button").last.get_attribute("aria-pressed") == "true"
    assert "Outside matching C" in get("#legend").inner_text()
    selected = get("#map .tile[tabindex='0']")
    geometry = "tile => ['data-index','x','y','width','height'].map(k=>tile.getAttribute(k))"
    before = selected.evaluate(geometry)
    tint = selected.get_attribute("fill")
    get("#map-mode button").first.click()
    assert selected.get_attribute("fill") != tint
    assert selected.evaluate(geometry) == before
    get("#names [data-value=address]").click()
    assert get("#map .tile:not(.dim)").count() == total["address"]
    get("#level").select_option("partial")
    assert get("#map .tile:not(.dim)").count() == page.evaluate(
        "SNAPSHOT.scopes.flatMap(s=>s.tiles).filter(t=>t.semantic?.level==='partial' && t.semantic.naming==='address').length")
    for level in ("established", "partial", "unclassified"):
        get(f"#understanding [data-value={level}]").click()
        assert get("#map .tile:not(.dim)").count() == total[level]
        if total[level]:
            assert level.title() in get("#detail").inner_text()
            assert get("#detail .keyline a").count() == (level != "unclassified")
    get("#reset").click()
    assert get("#map .dim").count() == 0
    assert get("#map-mode button").first.get_attribute("aria-pressed") == "true"
    if width == 1440:
        renamed = page.evaluate("SNAPSHOT.scopes.flatMap(s=>s.tiles).find(t=>t.semantic?.previous)")
        if renamed:
            get("#query").fill(renamed["semantic"]["previous"])
            assert get("#hits tr").count() == 1
            assert get("#detail b").first.inner_text() == renamed["name"]
            assert renamed["semantic"]["previous"] in get("#detail").inner_text()
            get("#reset").click()
    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")


def exercise(browser, width):
    page = browser.new_page(viewport={"width": width, "height": 1024}, has_touch=width < 680,
                            reduced_motion="reduce", service_workers="block")
    page.set_default_timeout(5000)
    errors = []
    requested = set()

    def serve(route):
        path = urlsplit(route.request.url).path
        if not route.request.url.startswith(BASE):
            errors.append("unexpected request " + path)
            return route.abort()
        name = path.removeprefix("/MKMSZ-Decomp/") or "index.html"
        requested.add(name)
        assert name in {p.name for p in SITE.iterdir()}, name
        route.fulfill(path=SITE/name)

    page.on("pageerror", lambda err: errors.append(str(err)))
    page.on("console", lambda msg: errors.append(msg.text) if msg.type in ("error", "warning") else None)
    page.route("**/*", serve)
    page.goto(BASE)
    get = page.locator
    page.screenshot(path=SCREENS/f"overview-{width}.png")
    assert not errors, errors
    assert requested == {p.name for p in SITE.iterdir()}, requested
    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
    assert get("#coverage .caption").inner_text().strip().lower() == "decompiled"
    assert page.evaluate("""() => {
        const sample = structuredClone(SNAPSHOT);
        const label = document.querySelector("#coverage b").textContent;
        if (!sample.sdk) return label === "—";
        const {coverage, sdk, census} = sample;
        const eligible = coverage.total - sdk.game.assembly - census.bytes.zero_candidate;
        const done = coverage.size + sdk.sdk.reproduced;
        const details = document.querySelector("#coverage a").textContent;
        const matching = document.querySelector("#matching-c .value").textContent;
        if (details !== fmt(done) + " / " + fmt(eligible) + " eligible bytes" ||
            matching !== percent(coverage.size, coverage.total) ||
            (label === "100%") !== (done === eligible)) return false;
        sample.sdk.sdk.reproduced -= 4;
        const partial = decompiled(sample);
        sample.sdk = null;
        return partial.total - partial.size === eligible - done + 4 &&
            !partial.label.startsWith("100") && decompiled(sample) === null;
    }""")
    assert get("#leaders .rank-row").count() == 9
    assert get("#hits tr").count() > 1
    assert get("#work article").count() == 2
    get("#map-panel").screenshot(path=SCREENS/f"map-{width}.png")
    if width == 1440:
        for section in ("engineering", "research", "activity", "explorer"):
            get("#" + section).screenshot(path=SCREENS/f"{section}.png")
    semantic_checks(page, width)
    get("#mix-mode button").last.click()
    assert "ROM bytes" in get("#donut").inner_text()
    get("#history-mode button").last.click()
    get("#history-select").select_option(index=0)
    assert "Baseline" in get("#deltas").inner_text()
    get("#history-select").select_option(index=1)
    assert "pp" in get("#deltas").inner_text()
    get("#query").fill("0x802ECE30")
    assert get("#hits tr").count() == 8
    get("#scope").select_option("overlay_fire")
    assert get("#hits tr").count() == 1
    assert "Fire" in get("#detail").inner_text(), get("#detail").inner_text()
    assert get("#map .tile:not(.dim)").count() == 1
    get("#all").click()
    get("#status").select_option("match")
    get("#compiler").select_option("gcc")
    get("#query").fill("pickup_manager")
    assert get("#hits tr").count() == 1 and get("#detail > small a").count() == 1
    get("#query").fill("<script>")
    assert "No results" in get("#hits").inner_text()
    get("#reset").click()
    get("#ranges button").first.click()
    assert get("#all").is_visible() and "Unresolved" in get("#detail").inner_text()
    get("#reset").click()
    get("#next").click()
    assert get("#pages").inner_text().startswith("2 /")
    get("#prev").click()
    get("[data-sort=name]").click()
    get("#hits button").first.click()
    old = get("#detail").inner_text()
    page.keyboard.press("ArrowRight")
    assert get("#detail").inner_text() != old
    if width < 680:
        get("#leaders .rank-row").first.tap()
    else:
        get("#map .map-label:visible").first.click()
    assert get("#all").is_visible()
    get("#reset").click()
    get("#unit-query").fill("queue_setup")
    assert get("#units a").count() == 1
    assert not errors, errors
    print(width, "px: subpath, local resources, layout, interactions and console passed")
    page.close()


if __name__ == "__main__":
    SCREENS.mkdir(parents=True, exist_ok=True)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(channel=None if os.getenv("TRACKER_BROWSER") == "chromium" else "chrome")
        for width in (1440, 390, 768, 320):
            exercise(browser, width)
        page = browser.new_page()
        page.goto((SITE/"index.html").as_uri())
        assert page.locator("#sources a").count() > 0
        for route in ("campaign", "temple"):
            panel = page.locator(f"#{route}-execution")
            assert "MIPS instructions" in panel.inner_text()
            if route == "campaign":
                assert "Prison entry" in panel.inner_text()
            rows = page.evaluate(f"SNAPSHOT.{route}_execution.top.length + SNAPSHOT.{route}_execution.unrecovered.length")
            for fold in panel.locator("summary").all():
                fold.click()
            assert panel.locator("tbody tr").count() == rows
        assert page.locator("#understanding tbody tr").count() == 3
        browser.close()
