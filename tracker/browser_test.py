"""Smoke test the Pages subpath and the same offline assets on a narrow touchscreen."""
from pathlib import Path
from urllib.parse import urlsplit

from playwright.sync_api import sync_playwright

SITE = Path("build/tracker").resolve()
SCREENS = Path("build/screens")
BASE = "https://smeagol44.github.io/MKMSZ-Decomp/"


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
    assert get("#leaders .rank-row").count() == 9
    assert get("#hits tr").count() > 1
    assert get("#work article").count() == 2
    get("#map-panel").screenshot(path=SCREENS/f"map-{width}.png")
    if width == 1440:
        for section in ("engineering", "research", "activity", "explorer"):
            get("#" + section).screenshot(path=SCREENS/f"{section}.png")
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
    assert get("#hits tr").count() == 1 and get("#detail a").count() == 1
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
        browser = pw.chromium.launch(channel="chrome")
        for width in (1440, 390, 768, 320):
            exercise(browser, width)
        page = browser.new_page()
        page.goto((SITE/"index.html").as_uri())
        assert page.locator("#sources a").count() > 0
        browser.close()
