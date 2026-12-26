/* Settings file, image check and menu flow. No window and no image needed.
 * tests/frontend.py runs this in an empty folder. */
#include "decor.h"
#include "extract.h"
#include "frontend.h"
#include "rom.h"
#include "save_file.h"
#include "typefaces.h"
#include <byward/sha256.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            fprintf(stderr, "%s:%d %s: %s\n", __FILE__, __LINE__, #x, SDL_GetError());                       \
            return false;                                                                                    \
        }                                                                                                    \
    } while (0)

static bool contains(const char *file, const char *text)
{
    char *data = SDL_LoadFile(file, NULL);
    bool found = data && strstr(data, text);
    SDL_free(data);
    return found;
}

static bool settings(void)
{
    Profile p;
    profile_open(&p, SDL_strdup("./"));
    CHECK(p.prefs.cap == 120 && p.prefs.blend && !p.prefs.overlay && p.prefs.volume == 100 && !p.rom);
    for (int i = 0; i < SETTING_COUNT; ++i) {
        /* Every choice survives the file, and stepping stays in range. */
        Settings before = p.prefs;
        for (int j = 0; j < 12; ++j) {
            char on_screen[24], again[24];
            setting_step(&p.prefs, (Setting)i, j < 6 ? 1 : -1);
            setting_text(&p.prefs, (Setting)i, on_screen, sizeof on_screen);
            CHECK(*on_screen && profile_save(&p));
            Profile q;
            profile_open(&q, SDL_strdup("./"));
            setting_text(&q.prefs, (Setting)i, again, sizeof again);
            CHECK(!strcmp(on_screen, again));
            profile_close(&q);
        }
        p.prefs = before;
    }
    /* Assignments as well, and no two actions share an input. */
    Controls *c = &p.prefs.controls;
    CHECK(c->key[BIND_REPLAY] == SDL_SCANCODE_F6 && c->pad[BIND_REPLAY] == SDL_GAMEPAD_BUTTON_RIGHT_STICK);
    CHECK(c->key[BIND_RESET] == SDL_SCANCODE_R && c->pad[BIND_RESET] == SDL_GAMEPAD_BUTTON_LEFT_STICK);
    const char legacy[] = "key.run=F6\npad.run=rightstick\n";
    CHECK(SDL_SaveFile("settings.ini", legacy, sizeof legacy - 1));
    Profile prior;
    profile_open(&prior, SDL_strdup("./"));
    CHECK(prior.prefs.controls.key[BIND_RUN] == SDL_SCANCODE_F6 && prior.prefs.controls.key[BIND_REPLAY] == SDL_SCANCODE_UNKNOWN);
    CHECK(prior.prefs.controls.pad[BIND_RUN] == SDL_GAMEPAD_BUTTON_RIGHT_STICK && prior.prefs.controls.pad[BIND_REPLAY] == PAD_NONE);
    profile_close(&prior);
    CHECK(bind_set(c, BIND_REPLAY, false, SDL_SCANCODE_F7) && bind_set(c, BIND_REPLAY, true, SDL_GAMEPAD_BUTTON_LEFT_STICK));
    CHECK(bind_set(c, BIND_BLOCK, false, SDL_SCANCODE_A) && c->key[BIND_HIGH_PUNCH] == SDL_SCANCODE_SPACE);
    CHECK(bind_set(c, BIND_RUN, true, PAD_RIGHT_TRIGGER) && c->pad[BIND_USE] == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
    CHECK(!bind_set(c, BIND_RUN, false, SDL_SCANCODE_ESCAPE) && !bind_set(c, BIND_RUN, true, SDL_GAMEPAD_BUTTON_START));
    c->pad[BIND_TURN] = PAD_NONE;
    c->key[BIND_TURN] = SDL_SCANCODE_UNKNOWN;
    CHECK(profile_save(&p));
    Profile kept;
    profile_open(&kept, SDL_strdup("./"));
    CHECK(!memcmp(&kept.prefs.controls, c, sizeof *c));
    profile_close(&kept);
    CHECK(setting_read(&p.prefs, "aspect=0") && p.prefs.aspect == ASPECT_ORIGINAL && !setting_read(&p.prefs, "aspects=0"));
    CHECK(setting_read(&p.prefs, "key.run=Escape") && c->key[BIND_RUN] == SDL_SCANCODE_LSHIFT);
    CHECK(!setting_read(&p.prefs, "key.fly=A") && !setting_read(&p.prefs, "aspect"));

    CHECK(profile_remember(&p, "/games/M\xc3\xbcller = 1/MKMSZ.z64"));
    CHECK(!profile_remember(&p, "/two\nlines") && !p.rom);
    CHECK(profile_remember(&p, "/games/M\xc3\xbcller = 1/MKMSZ.z64"));
    profile_close(&p);

    static const char damaged[] = "volume=900\nframe_rate=77\ndifficulty=x\nfullscreen=1\r\nfuture_option=3\nrom=/a b\n";
    CHECK(SDL_SaveFile("settings.ini", damaged, sizeof damaged - 1));
    profile_open(&p, SDL_strdup("./"));
    CHECK(p.prefs.volume == 100 && p.prefs.cap == 120 && p.prefs.difficulty == 2 && p.prefs.fullscreen);
    CHECK(p.rom && !strcmp(p.rom, "/a b"));
    CHECK(profile_save(&p) && contains("settings.ini", "\nfuture_option=3\n"));
    /* A file from before the setting of the text keeps its picture. */
    Profile older;
    static const char original[] = "aspect=0\nhud=0\nresolution=1\ntexture_filter=0\nantialiasing=1\nsmooth_motion=0\n";
    CHECK(SDL_SaveFile("settings.ini", original, sizeof original - 1));
    profile_open(&older, SDL_strdup("./"));
    char look[32];
    setting_text(&older.prefs, SETTING_PICTURE, look, sizeof look);
    CHECK(older.prefs.text == 0 && !strcmp(look, "Original"));
    profile_close(&older);
    CHECK(SDL_SaveFile("settings.ini", original, sizeof original - 17));
    profile_open(&older, SDL_strdup("./"));
    CHECK(older.prefs.text == 1);
    profile_close(&older);
    CHECK(profile_save(&p));
    /* A write that can't finish leaves the file and the folder as they were. */
    CHECK(SDL_CreateDirectory("settings.ini.tmp"));
    p.prefs.volume = 10;
    CHECK(!profile_save(&p) && contains("settings.ini", "volume=100\n"));
    CHECK(SDL_RemovePath("settings.ini.tmp") && SDL_RemovePath("settings.ini"));
    profile_close(&p);
    return true;
}

static void put_word(uint8_t *b, uint32_t v)
{
    for (int i = 0; i < 4; ++i) b[i] = (uint8_t)(v >> (24 - 8 * i));
}

static bool same(const char *file, const void *bytes, size_t size)
{
    size_t length = 0;
    void *data = SDL_LoadFile(file, &length);
    bool equal = data && length == size && !memcmp(data, bytes, size);
    SDL_free(data);
    return equal;
}

static int entries(const char *folder)
{
    int count = -1;
    SDL_free(SDL_GlobDirectory(folder, NULL, 0, &count));
    return count;
}

/* The save and preferences of a development build in new/Aurora/. */
static bool adoption(void)
{
    uint8_t save[SAVE_SIZE] = {0};
    const uint8_t old[] = {'A', 'U', 'R', '1', 4, 1, 0, 1};
#define UNTOUCHED                                                                                            \
    (entries("new/Aurora") == 2 && same("new/Aurora/campaign.sav", save, sizeof save) &&                      \
     same("new/Aurora/settings.dat", old, sizeof old))
    CHECK(SDL_CreateDirectory("new/Aurora"));
    CHECK(adopt_save(NULL) && adopt_save("new/") && !SDL_GetPathInfo("new/campaign.sav", NULL));
    for (int i = 0; i < 14; ++i) put_word(save + 4 + 4 * i, 1);
    CHECK(SDL_SaveFile("new/Aurora/campaign.sav", save, sizeof save) && adopt_save("new/"));
    CHECK(!saved_stage("new/"));
    CHECK(SDL_RemovePath("new/campaign.sav"));

    /* Two used slots out of order. The larger sequence number is newer. */
    const uint32_t used[2][3] = {{3, 7, 8}, {9, 6, 1}};
    for (int i = 0; i < 2; ++i) {
        put_word(save + 4 + 4 * used[i][0], 0);
        put_word(save + 0x5c + 0x7c * used[i][0], used[i][1]);
        put_word(save + 0x60 + 0x7c * used[i][0], used[i][2]);
    }
    CHECK(SDL_SaveFile("new/Aurora/campaign.sav", save, sizeof save));
    CHECK(SDL_SaveFile("new/Aurora/settings.dat", old, sizeof old));

    /* A copy that fails: the old preferences count, nothing is written in
     * either folder, and the next launch is in the same position. */
    CHECK(SDL_CreateDirectory("new/campaign.sav.tmp/blocked"));
    Profile p;
    for (int launch = 0; launch < 2; ++launch) {
        profile_open(&p, SDL_strdup("new/"));
        CHECK(p.pending && !strcmp(p.folder, "new/"));
        CHECK(p.prefs.cap == 144 && !p.prefs.blend && p.prefs.fullscreen && !p.prefs.overlay);
        CHECK(!profile_save(&p) && !profile_remember(&p, "image.z64") && !profile_adopt(&p) && p.pending);
        CHECK(!saved_stage("new/") && !SDL_GetPathInfo("new/settings.ini", NULL));
        CHECK(!SDL_GetPathInfo("new/campaign.sav", NULL) && UNTOUCHED);
        if (!launch) profile_close(&p);
    }

    /* Once the cause is gone the same session gets the saves. */
    CHECK(SDL_RemovePath("new/campaign.sav.tmp/blocked") && SDL_RemovePath("new/campaign.sav.tmp"));
    CHECK(profile_adopt(&p) && !p.pending && profile_save(&p));
    const char *stage = saved_stage(p.folder);
    CHECK(stage && !strcmp(stage, "Bridge") && same("new/campaign.sav", save, sizeof save) && UNTOUCHED);

    /* What the game writes afterwards stays in the new folder. */
    CampaignSave game;
    char *path = open_save_file(&game, p.folder);
    CHECK(path && !strcmp(path, "new/campaign.sav") && game.present && !game.blocked);
    put_word(game.bytes + 0x60 + 0x7c * 3, 5);
    CHECK(game.commit(game.context, game.bytes));
    SDL_free(path);
    stage = saved_stage(p.folder);
    CHECK(stage && !strcmp(stage, "Fire") && UNTOUCHED);
    profile_close(&p);

    /* Once only. Later changes to the old folder have no effect. */
    CHECK(SDL_RemovePath("new/campaign.sav") && adopt_save("new/"));
    CHECK(!SDL_GetPathInfo("new/campaign.sav", NULL) && UNTOUCHED);
    CHECK(SDL_SaveFile("new/campaign.sav", "short", 5) && !saved_stage("new/"));
#undef UNTOUCHED
    return true;
}

static bool image(void)
{
    enum { WHOLE = 0x1000000 };
    uint8_t *b = SDL_calloc(1, WHOLE);
    CHECK(b);
    CHECK(strstr(rom_problem("nothing.z64"), "found"));
    CHECK(strstr(rom_problem("new"), "folder"));
    CHECK(SDL_SaveFile("a.z64", "PK\3\4....", 8) && strstr(rom_problem("a.z64"), "ZIP"));
    CHECK(SDL_SaveFile("a.z64", "", 0) && strstr(rom_problem("a.z64"), "16 MB"));
    CHECK(SDL_SaveFile("a.z64", b, WHOLE) && strstr(rom_problem("a.z64"), "different game"));
    memcpy(b, "\x37\x80\x40\x12", 4);
    CHECK(SDL_SaveFile("a.z64", b, WHOLE) && strstr(rom_problem("a.z64"), "byte order"));
    memcpy(b, "\x80\x37\x12\x40", 4);
    memcpy(b + 0x3b, "NMYE", 4);
    CHECK(SDL_SaveFile("a.z64", b, WHOLE) && strstr(rom_problem("a.z64"), "another version"));
    SDL_free(b);
    CHECK(SDL_RemovePath("a.z64"));
    return true;
}

static Request run(Front *f, float seconds)
{
    for (float t = 0; t < seconds; t += 1.f / 60) {
        front_tick(f, 1.f / 60);
        Request r = front_take(f);
        if (r) return r;
    }
    return REQUEST_NONE;
}

static bool press(Front *f, Nav nav, Screen expected)
{
    front_nav(f, nav);
    run(f, 1);
    return f->screen == expected;
}

static bool choose(Front *f, Item item, int which)
{
    for (int i = 0; i < f->count; ++i) {
        const Row *row = &f->rows[i];
        if (row->item != item || (item == ITEM_SETTING ? (int)row->setting : row->number) != which) continue;
        f->selected = i;
        return true;
    }
    return false;
}

/* Every page fits on the screen, above its note. */
static bool fits(const Front *f)
{
    for (int i = 0; i < f->count; ++i) {
        Box b = front_box(f, i);
        if (b.y < 90 || b.h < 30 || b.y + b.h > 618) return false;
        if (i && front_box(f, i - 1).y + front_box(f, i - 1).h > b.y) return false;
    }
    return true;
}

/* The materials that need no image, and the typefaces. */
static bool materials(void)
{
    Decor d;
    CHECK(decor_open(&d, NULL) && !d.part[DECOR_COIN].pixels && d.part[DECOR_WALL].pixels && d.part[DECOR_GRAIN].pixels);
    const DecorPicture *wall = &d.part[DECOR_WALL], *sheet = &d.part[DECOR_SHEET];
    CHECK(wall->width * WALL_HEIGHT == wall->height * WALL_WIDTH);
    for (int i = 0; i < wall->width * wall->height; ++i)
        if (wall->pixels[i] >> 24 != 255) return false;
    /* Torn at its edge, whole in the middle. */
    CHECK(!(sheet->pixels[0] >> 24) && sheet->pixels[sheet->height / 2 * sheet->width + sheet->width / 2] >> 24 == 255);
    decor_close(&d);
    CHECK(!d.part[DECOR_WALL].pixels);

    /* Every face has what the game writes with. A file of the player's own
     * takes its place, unless it is no font. */
    Typefaces t;
    CHECK(typefaces_open(&t, NULL));
    for (unsigned face = 0; face < FACE_COUNT; ++face)
        for (char c = '!'; c < 'z'; ++c) {
            const char text[2] = {c, 0};
            if (c > 'Z' && c < 'a') continue;
            if (!lettering_has(t.letters, face, text)) fprintf(stderr, "face %u has no %s\n", face, text);
            CHECK(lettering_has(t.letters, face, text));
        }
    const Asset other = t.faces[FACE_CLEAR];
    CHECK(SDL_CreateDirectory("fonts") && SDL_SaveFile("fonts/roman.ttf", other.bytes, other.size) &&
          SDL_SaveFile("fonts/story.otf", "no font", 7));
    Typefaces own;
    CHECK(typefaces_open(&own, "./") && own.faces[FACE_ROMAN].size == other.size && own.faces[FACE_ROMAN].bytes != other.bytes);
    CHECK(own.faces[FACE_STORY].bytes == t.faces[FACE_STORY].bytes && typefaces_config(&own).faces[FACE_ROMAN].bytes == own.faces[FACE_ROMAN].bytes);
    typefaces_close(&own);
    typefaces_close(&t);
    return SDL_RemovePath("fonts/roman.ttf") && SDL_RemovePath("fonts/story.otf") && SDL_RemovePath("fonts");
}

static bool menus(void)
{
    Settings prefs = defaults();
    Front f;
    static Hub hub;
    hub_open(&hub);
    front_open(&f, &prefs, &hub, false, NULL);
    CHECK(f.screen == SCREEN_ROM);
    front_nav(&f, NAV_ACCEPT);
    CHECK(front_take(&f) == REQUEST_DIALOG);
    /* With a pad, or without a system dialog, the built-in list opens. */
    f.input = INPUT_PAD;
    CHECK(press(&f, NAV_ACCEPT, SCREEN_BROWSE) && f.entry_count && !f.folder);
    /* The list has its way back in view, for the mouse. */
    CHECK(f.selected == 1 && !f.entries[0].path && press(&f, NAV_BACK, SCREEN_ROM) && press(&f, NAV_ACCEPT, SCREEN_BROWSE));
    front_nav(&f, NAV_UP);
    CHECK(press(&f, NAV_ACCEPT, SCREEN_ROM));

    front_offer(&f, "folder/bad.z64");
    CHECK(run(&f, 1) == REQUEST_CHECK && !strcmp(f.path, "folder/bad.z64"));
    front_nav(&f, NAV_BACK);
    CHECK(front_take(&f) == REQUEST_NONE);
    front_checked(&f, "Wrong.");
    CHECK(f.screen == SCREEN_ROM && strstr(f.notice, "bad.z64") && strstr(f.notice, "Wrong."));
    front_offer(&f, "good.z64");
    CHECK(run(&f, 1) == REQUEST_CHECK);
    front_checked(&f, NULL);
    run(&f, 1);
    CHECK(f.screen == SCREEN_MAIN && strstr(f.notice, "Installed") && !f.selected);
    front_cue(&f);
    CHECK(press(&f, NAV_BACK, SCREEN_MAIN) && !front_cue(&f));

    /* Every step has its sound: another row, a choice, and nothing where
     * nothing happens. A choice blinks before it leads on. */
    front_nav(&f, NAV_DOWN);
    CHECK(front_cue(&f) == CUE_MOVE && !front_cue(&f) && f.settled <= 0);
    front_nav(&f, NAV_RIGHT);
    CHECK(!front_cue(&f));
    Box quit = front_box(&f, 3);
    front_point(&f, quit.x + 5, quit.y + 5, false);
    CHECK(f.selected == 3 && front_cue(&f) == CUE_MOVE);
    front_point(&f, quit.x + 6, quit.y + 5, false);
    CHECK(!front_cue(&f));
    front_nav(&f, NAV_DOWN);
    front_nav(&f, NAV_ACCEPT);
    CHECK(front_cue(&f) == CUE_PICK && f.picked && f.leaving && f.screen == SCREEN_MAIN);
    run(&f, 1);
    CHECK(f.screen == SCREEN_PLAY && !f.picked && press(&f, NAV_BACK, SCREEN_MAIN) && !f.selected);

    CHECK(front_cue(&f) == CUE_BACK);
    CHECK(press(&f, NAV_ACCEPT, SCREEN_PLAY));
    Box back_row = front_box(&f, f.count - 1);
    front_point(&f, back_row.x + 8, back_row.y + 4, true);
    CHECK(front_cue(&f) == CUE_BACK);
    run(&f, 1);
    CHECK(f.screen == SCREEN_MAIN);

    /* Options change the shared settings and stay within their range. */
    front_nav(&f, NAV_DOWN);
    CHECK(press(&f, NAV_ACCEPT, SCREEN_OPTIONS));
    CHECK(choose(&f, ITEM_DIAGNOSTICS, 0) && fits(&f));
    front_nav(&f, NAV_ACCEPT);
    CHECK(front_take(&f) == REQUEST_DIAGNOSTICS && choose(&f, ITEM_PAGE, PAGE_VIDEO));
    CHECK(press(&f, NAV_ACCEPT, (Screen)(SCREEN_PAGE + PAGE_VIDEO)) && fits(&f));
    CHECK(choose(&f, ITEM_SETTING, SETTING_FRAME_RATE));
    front_nav(&f, NAV_RIGHT);
    CHECK(front_take(&f) == REQUEST_SETTING && f.setting == SETTING_FRAME_RATE && prefs.cap == 144);
    Box b = front_box(&f, f.selected);
    front_point(&f, b.x + b.w - 5, b.y + 5, true);
    CHECK(front_take(&f) == REQUEST_SETTING && prefs.cap == 165);
    front_point(&f, b.x + b.w * .6f, b.y + 5, true);
    CHECK(front_take(&f) == REQUEST_SETTING && prefs.cap == 144);
    /* The two looks at one touch, then a choice of its own. */
    CHECK(choose(&f, ITEM_SETTING, SETTING_PICTURE));
    front_nav(&f, NAV_ACCEPT);
    CHECK(front_take(&f) == REQUEST_SETTING && !strcmp(f.rows[f.selected].value, "Original") &&
          prefs.aspect == ASPECT_ORIGINAL && prefs.filter == FILTER_ORIGINAL && prefs.samples == 1 && !prefs.blend);
    CHECK(choose(&f, ITEM_SETTING, SETTING_ASPECT));
    front_nav(&f, NAV_RIGHT);
    CHECK(front_take(&f) == REQUEST_SETTING && prefs.aspect == ASPECT_WIDE && !strcmp(f.rows[0].value, "Custom"));
    CHECK(press(&f, NAV_BACK, SCREEN_OPTIONS) && !f.selected);

    /* Assign a key, give up once, refuse one, and take it all back. */
    CHECK(choose(&f, ITEM_PAGE, PAGE_CONTROLS) && press(&f, NAV_ACCEPT, SCREEN_CONTROLS) && fits(&f));
    CHECK(press(&f, NAV_ACCEPT, SCREEN_BINDS) && f.count == BIND_COUNT + 1 && fits(&f));
    CHECK(choose(&f, ITEM_BIND, BIND_BLOCK));
    front_nav(&f, NAV_ACCEPT);
    CHECK(f.waiting > 0 && !front_take(&f));
    front_assign(&f, false, SDL_SCANCODE_Q);
    CHECK(front_take(&f) == REQUEST_CONTROLS && prefs.controls.key[BIND_BLOCK] == SDL_SCANCODE_Q && f.waiting <= 0);
    front_nav(&f, NAV_ACCEPT);
    front_nav(&f, NAV_BACK);
    CHECK(f.waiting <= 0 && f.screen == SCREEN_BINDS && !front_take(&f));
    front_nav(&f, NAV_ACCEPT);
    front_assign(&f, false, SDL_SCANCODE_F1);
    CHECK(*f.notice && !front_take(&f) && prefs.controls.key[BIND_BLOCK] == SDL_SCANCODE_Q);
    front_nav(&f, NAV_ACCEPT);
    CHECK(run(&f, 8) == REQUEST_NONE && f.waiting <= 0);
    CHECK(press(&f, NAV_BACK, SCREEN_CONTROLS) && choose(&f, ITEM_DEFAULTS, 0));
    prefs.stick = 80;
    front_nav(&f, NAV_ACCEPT);
    CHECK(front_take(&f) == REQUEST_CONTROLS && prefs.controls.key[BIND_BLOCK] == SDL_SCANCODE_SPACE && prefs.stick == 50);
    CHECK(press(&f, NAV_BACK, SCREEN_OPTIONS));
    CHECK(choose(&f, ITEM_PAGE, PAGE_AUDIO) && press(&f, NAV_ACCEPT, (Screen)(SCREEN_PAGE + PAGE_AUDIO)) && fits(&f));
    CHECK(press(&f, NAV_BACK, SCREEN_OPTIONS) && f.rows[f.selected].number == PAGE_AUDIO);
    CHECK(choose(&f, ITEM_PAGE, PAGE_GAME) && press(&f, NAV_ACCEPT, (Screen)(SCREEN_PAGE + PAGE_GAME)) && fits(&f));
    /* The difficulty is a matter of the story. */
    CHECK(!choose(&f, ITEM_SETTING, SETTING_DIFFICULTY) && choose(&f, ITEM_SETTING, SETTING_BACKGROUND_PAUSE));
    CHECK(press(&f, NAV_BACK, SCREEN_OPTIONS));
    CHECK(press(&f, NAV_BACK, SCREEN_MAIN) && f.selected == 1);

    /* The main menu, and each door to the hub and back out. */
    static const Item items[] = {ITEM_PLAY, ITEM_OPTIONS, ITEM_EXTRAS, ITEM_EXIT};
    static const struct {
        Item first, second;
        HubScreen door;
        Screen outside;
    } doors[] = {{ITEM_PLAY, ITEM_STORY, HUB_TALE, SCREEN_PLAY},
                 {ITEM_PLAY, ITEM_RANDOMIZER, HUB_HOME, SCREEN_PLAY},
                 {ITEM_PLAY, ITEM_ARCHIPELAGO, HUB_NET, SCREEN_PLAY},
                 {ITEM_EXTRAS, ITEM_SOUL, HUB_SOUL, SCREEN_EXTRAS}};
    CHECK(f.count == 4);
    for (int i = 0; i < 4; ++i) CHECK(f.rows[i].item == items[i]);
    CHECK(fits(&f));
    for (size_t i = 0; i < SDL_arraysize(doors); ++i) {
        CHECK(choose(&f, doors[i].first, 0) && press(&f, NAV_ACCEPT, doors[i].outside) && fits(&f));
        CHECK(f.rows[f.count - 1].item == ITEM_BACK);
        CHECK(choose(&f, doors[i].second, 0) && *front_note(&f) && press(&f, NAV_ACCEPT, SCREEN_HUB) && f.door == doors[i].door);
        hub_enter(&hub, f.door);
        front_nav(&f, NAV_BACK);
        CHECK(hub_take(&hub) == HUB_CLOSE);
        front_outside(&f);
        run(&f, 1);
        CHECK(f.screen == doors[i].outside && f.rows[f.selected].item == doors[i].second && press(&f, NAV_BACK, SCREEN_MAIN));
    }

    /* A draft belongs to Extras. A failed edit or import leaves it alone,
     * exporting twice keeps both files, and the Play door is unaffected. */
    CHECK(choose(&f, ITEM_EXTRAS, 0) && press(&f, NAV_ACCEPT, SCREEN_EXTRAS));
    CHECK(choose(&f, ITEM_YAML, 0) && press(&f, NAV_ACCEPT, SCREEN_YAML) && fits(&f));
    CHECK(press(&f, NAV_ACCEPT, SCREEN_YAML) && f.editing);
    front_text(&f, "Bi-Han");
    front_nav(&f, NAV_ACCEPT);
    CHECK(!f.editing && !strcmp(sheet_value(f.player, Y_NAME), "Bi-Han"));
    CHECK(choose(&f, ITEM_PRESET, 0));
    front_nav(&f, NAV_RIGHT);
    front_nav(&f, NAV_ACCEPT);
    CHECK(!strcmp(sheet_value(f.player, Y_REQUIRED), "5"));
    for (int i = SCREEN_YAML_GAME; i <= SCREEN_YAML_COMMON; ++i) {
        CHECK(choose(&f, ITEM_GROUP, i) && press(&f, NAV_ACCEPT, (Screen)i) && fits(&f));
        CHECK(press(&f, NAV_BACK, SCREEN_YAML));
    }
    CHECK(choose(&f, ITEM_EXPORT_PLAYER, 0));
    front_nav(&f, NAV_ACCEPT);
    CHECK(front_take(&f) == REQUEST_EXPORT_PLAYER);
    player_file(&f, REQUEST_EXPORT_PLAYER, "./");
    CHECK(f.good && SDL_GetPathInfo("Archipelago/player-Bi-Han-001.yaml", NULL));
    player_file(&f, REQUEST_EXPORT_PLAYER, "./");
    CHECK(f.good && SDL_GetPathInfo("Archipelago/player-Bi-Han-002.yaml", NULL));
    sheet_preset(f.player, 0);
    front_offer(&f, "Archipelago/player-Bi-Han-001.yaml");
    CHECK(front_take(&f) == REQUEST_READ_PLAYER);
    player_file(&f, REQUEST_READ_PLAYER, NULL);
    CHECK(f.good && !strcmp(sheet_value(f.player, Y_REQUIRED), "5"));
    front_offer(&f, "missing.yml");
    player_file(&f, front_take(&f), NULL);
    CHECK(!f.good && !strcmp(sheet_value(f.player, Y_NAME), "Bi-Han"));
    CHECK(press(&f, NAV_BACK, SCREEN_EXTRAS) && press(&f, NAV_BACK, SCREEN_MAIN));

    /* The story leads to the splash, which waits for the load. */
    CHECK(choose(&f, ITEM_PLAY, 0) && press(&f, NAV_ACCEPT, SCREEN_PLAY) && choose(&f, ITEM_STORY, 0) && press(&f, NAV_ACCEPT, SCREEN_HUB));
    front_story(&f);
    CHECK(run(&f, 5) == REQUEST_LOAD && f.screen == SCREEN_SPLASH && f.splash >= 1);
    CHECK(run(&f, 5) == REQUEST_NONE && f.screen == SCREEN_SPLASH);
    front_nav(&f, NAV_ACCEPT);
    CHECK(run(&f, .1f) == REQUEST_NONE && f.splash >= 1);
    f.loaded = true;
    CHECK(run(&f, .1f) == REQUEST_NONE && run(&f, 5) == REQUEST_START && f.screen == SCREEN_GAME && f.splash <= 0);

    front_pause(&f);
    front_nav(&f, NAV_MENU);
    CHECK(front_take(&f) == REQUEST_RESUME);
    CHECK(press(&f, NAV_DOWN, SCREEN_PAUSE) && press(&f, NAV_ACCEPT, SCREEN_CONTROLS));
    CHECK(press(&f, NAV_BACK, SCREEN_PAUSE));
    front_nav(&f, NAV_DOWN);
    CHECK(press(&f, NAV_ACCEPT, SCREEN_OPTIONS));
    CHECK(!choose(&f, ITEM_ROM, 0) && !choose(&f, ITEM_DIAGNOSTICS, 0) && choose(&f, ITEM_PAGE, PAGE_GAME));
    CHECK(press(&f, NAV_ACCEPT, (Screen)(SCREEN_PAGE + PAGE_GAME)));
    CHECK(press(&f, NAV_BACK, SCREEN_OPTIONS));
    CHECK(press(&f, NAV_BACK, SCREEN_PAUSE));
    front_nav(&f, NAV_DOWN);
    front_nav(&f, NAV_ACCEPT);
    CHECK(f.screen == SCREEN_PAUSE && front_take(&f) == REQUEST_SAVE_REPLAY);
    /* Giving up a game takes a second, separate choice. */
    front_nav(&f, NAV_DOWN);
    CHECK(press(&f, NAV_ACCEPT, SCREEN_LEAVE) && f.rows[f.selected].item == ITEM_BACK);
    front_nav(&f, NAV_DOWN);
    front_nav(&f, NAV_ACCEPT);
    CHECK(front_take(&f) == REQUEST_TITLE);

    front_menu(&f);
    CHECK(f.screen == SCREEN_MAIN && !f.selected);
    front_failed(&f, SCREEN_ROM, "Gone.");
    CHECK(f.screen == SCREEN_ROM);
    front_nav(&f, NAV_BACK);
    CHECK(front_take(&f) == REQUEST_EXIT);
    front_close(&f);
    return true;
}

static bool browsing(void)
{
    Settings prefs = defaults();
    Front f;
    char name[64];
    static Hub hub;
    hub_open(&hub);
    CHECK(SDL_CreateDirectory("list/inner") && SDL_SaveFile("list/notes.txt", "x", 1) && SDL_SaveFile("list/.hidden.z64", "x", 1));
    for (int i = 0; i < 20; ++i) {
        SDL_snprintf(name, sizeof name, "list/%c.Z64", 'a' + i);
        CHECK(SDL_SaveFile(name, "x", 1));
    }
    front_open(&f, &prefs, &hub, false, NULL);
    front_browse(&f);
    run(&f, 1);
    CHECK(f.screen == SCREEN_BROWSE);
    /* Point the last place at the test folder instead of the real disk. */
    Entry *last = &f.entries[f.entry_count - 1];
    SDL_free(last->path);
    char *here = SDL_GetCurrentDirectory();
    CHECK(here && SDL_asprintf(&last->path, "%slist", here) > 0);
    SDL_free(here);
    f.selected = f.entry_count - 1;
    front_nav(&f, NAV_ACCEPT);
    CHECK(f.entry_count == 22 && !f.entries[0].path && f.selected == 1 && !strcmp(f.entries[1].name, "a.Z64"));
    CHECK(f.entries[21].folder && !strcmp(f.entries[21].name, "inner"));
    for (int i = 0; i < 30; ++i) front_nav(&f, NAV_DOWN);
    CHECK(f.selected == 21 && f.top == 22 - LIST_VISIBLE);
    front_nav(&f, NAV_ACCEPT);
    CHECK(f.entry_count == 1);
    front_nav(&f, NAV_BACK);
    CHECK(f.entry_count == 22 && f.selected == 21);
    front_wheel(&f, 50);
    CHECK(!f.top && f.selected < LIST_VISIBLE);
    Box b = front_box(&f, 3);
    front_point(&f, b.x + 9, b.y + 9, true);
    CHECK(run(&f, 1) == REQUEST_CHECK && strstr(f.path, "c.Z64"));
    front_close(&f);
    return true;
}

static void sign_fixture(uint8_t *data, size_t n)
{
    Sha sha;
    sha_init(&sha);
    sha_add(&sha, data, (uint32_t)n - 32);
    sha_end(&sha, data + n - 32);
}

/* Synthetic format 1 Story files for both simulation revisions. Every CI host reads and rewrites
 * the same bytes, independently of its native types and current build ID. */
static bool replay_wire(void)
{
    enum { HEADER = 256, RULES = 22, TIMELINE = 10, HASH = 32 };
    uint8_t file[HEADER + RULES + TIMELINE + HASH] = {
        'A', 'Z', 'R', 1, 1, 0, 0, 0, 'o', 'l', 'd',
        [40] = 8, 7, 6, 5, 4, 3, 2, 1, /* UTC nanoseconds */
        [48] = 1, 0, 0, 0, 3, 1, 3, 0, 2, 0, /* one step, Story */
        [58] = 'i', 'd', [98] = 'B', 'o', 'x',
        [138] = 1, 2, 3, 4, 5, 6, 7, 8, /* package digest */
        [HEADER + 13] = 10, 0, 0, 0, 0, 0, 0x80, 0x46, 0x40, /* custom hue 45 */
        [HEADER + RULES + 4] = 0x80, 0x20, 4, 3, 2, 1 /* pad and check */
    };
    const char *path = "fixture.azclip";
    for (uint8_t revision = 1; revision <= 2; ++revision) {
        file[4] = revision;
        sign_fixture(file, sizeof file);
        CHECK(SDL_SaveFile(path, file, sizeof file));
        Clip *c = clip_load(path);
        CHECK(c && !strcmp(c->info.version, "old") && c->info.start.mode == PLAY_STORY);
        CHECK(c->info.simulation == revision && c->rules.extras.original_pools == (revision == 1));
        CHECK(c->info.when == INT64_C(0x0102030405060708) && c->info.hero.digest == UINT64_C(0x0807060504030201));
        CHECK(c->rules.extras.outfit.mode == OUTFIT_HUE && c->rules.extras.outfit.hue == 45);
        CHECK(c->pad[0] == 0x2080 && c->check[0] == 0x01020304 && clip_store(c, path));
        clip_free(c);
        size_t n;
        void *out = SDL_LoadFile(path, &n);
        CHECK(out && n == sizeof file && !memcmp(out, file, n));
        SDL_free(out);
    }
    file[3]++; /* valid checksum, incompatible format */
    sign_fixture(file, sizeof file);
    CHECK(SDL_SaveFile(path, file, sizeof file) && !clip_load(path) && strstr(SDL_GetError(), "version"));
    return SDL_RemovePath(path);
}

static bool replay_imports(void)
{
    for (const TemplateFile *t = template_files; t->name; ++t) CHECK(!memchr(t->data, '\r', t->size));
    ClipActor a = {.id = "jax", .digest = UINT64_C(0xc6fccbf8f34ced97)};
    ClipActor b = {.id = "jax", .digest = UINT64_C(0xd12a2e0d9460f926)};
    CHECK(clip_same_actor(&a, &b) && clip_same_actor(&b, &a));
    b.digest ^= 1;
    CHECK(!clip_same_actor(&a, &b) && clip_same_actor(&b, &b));
    b.digest ^= 1;
    a.id[0] = b.id[0] = 'x';
    CHECK(!clip_same_actor(&a, &b));
    return true;
}

static bool replay_files(void)
{
    Settings prefs = defaults();
    Front f;
    front_open(&f, &prefs, NULL, true, NULL);
    Gallery *g = &f.gallery;
    g->folder = SDL_strdup("replays/");
    CHECK(choose(&f, ITEM_EXTRAS, 0) && press(&f, NAV_ACCEPT, SCREEN_EXTRAS));
    CHECK(choose(&f, ITEM_REPLAYS, 0) && press(&f, NAV_ACCEPT, SCREEN_REPLAYS));
    gallery_poll(&f, true);
    CHECK(!g->count && g->focus == FOLDER);
    front_nav(&f, NAV_ACCEPT);
    CHECK(front_take(&f) == REQUEST_REPLAYS_FOLDER);

    Clip *c = clip_begin((PlayStart){.mode = PLAY_STOCK}, NULL, NULL);
    const char *path = "replays/short.azclip", *bad = "damaged.azclip";
    CHECK(c && !clip_store(c, path));
    clip_tick(c, 4, 0, 77);
    CHECK(clip_store(c, path));
    size_t n = 0;
    uint8_t *data = SDL_LoadFile(path, &n);
    CHECK(data && n > 256 + 32);
    CHECK(SDL_SaveFile(bad, data, n - 5) && !clip_load(bad));
    data[n - 1] ^= 1;
    CHECK(SDL_SaveFile(bad, data, n) && !clip_load(bad));
    /* Also check structural rejection with an intact checksum. */
    data[4] ^= 1;
    sign_fixture(data, n);
    CHECK(SDL_SaveFile(bad, data, n) && !clip_load(bad) && strstr(SDL_GetError(), "version"));
    data[4] = VERSUS_REVISION + 1; /* future simulation */
    sign_fixture(data, n);
    CHECK(SDL_SaveFile(bad, data, n) && !clip_load(bad) && strstr(SDL_GetError(), "version"));
    for (unsigned revision = TRAINING_V4; revision <= VERSUS_REVISION; ++revision) {
        /* Training and Versus revisions cannot label a campaign. */
        data[4] = (uint8_t)revision;
        sign_fixture(data, n);
        CHECK(SDL_SaveFile(bad, data, n) && !clip_load(bad));
    }
    data[4] = 3; /* neither Training nor an independent opponent */
    sign_fixture(data, n);
    CHECK(SDL_SaveFile(bad, data, n) && !clip_load(bad));
    data[4] = 2; /* no imported player */
    sign_fixture(data, n);
    CHECK(SDL_SaveFile(bad, data, n) && !clip_load(bad));
    data[4] = 1;
    data[n - 32 - 5] = 8; /* high pad byte, an undefined action */
    sign_fixture(data, n);
    CHECK(SDL_SaveFile(bad, data, n) && !clip_load(bad));
    SDL_memset(data + 48, 255, 4); /* tick count */
    sign_fixture(data, n);
    CHECK(SDL_SaveFile(bad, data, n) && !clip_load(bad));
    SDL_free(data);
    Clip *shorter = clip_load(path);
    CHECK(shorter && shorter->info.simulation == 1 && shorter->info.ticks == 1 && shorter->pad[0] == 4 && shorter->check[0] == 77);
    clip_free(shorter);
    for (unsigned i = 1; i < 1000; ++i) clip_tick(c, (uint16_t)(i & 1), 3, i);
    CHECK(clip_store(c, "replays/long.azclip"));
    Clip *longer = clip_load("replays/long.azclip");
    CHECK(longer && clip_first(longer) == 550 && longer->info.stage == 3);
    for (unsigned i = 550; i < 1000; ++i) CHECK(longer->check[i % CLIP_WINDOW] == i);
    clip_free(longer);
    clip_free(c);

    g->refresh = true;
    gallery_poll(&f, true);
    CHECK(g->count == 2 && g->cards[0].info.ticks == 1000 && g->focus == SHELF);
    front_nav(&f, NAV_RIGHT);
    CHECK(g->at == 1);
    front_nav(&f, NAV_ACCEPT);
    CHECK(g->dialog == ACTIONS);
    front_nav(&f, NAV_ACCEPT);
    CHECK(front_take(&f) == REQUEST_WATCH && g->at == 1);
    CHECK(SDL_SaveFile("replays/new.azclip", "bad", 3));
    g->refresh = true;
    gallery_poll(&f, true);
    CHECK(g->count == 3 && g->cards[g->at].info.ticks == 1);
    for (int confirm = 0; confirm < 2; ++confirm) {
        front_nav(&f, NAV_ACCEPT);
        front_nav(&f, NAV_RIGHT);
        front_nav(&f, NAV_ACCEPT);
        CHECK(g->dialog == CONFIRM && !g->option);
        if (confirm) front_nav(&f, NAV_RIGHT);
        front_nav(&f, NAV_ACCEPT);
        SDL_PathInfo info;
        CHECK(g->dialog == BROWSE_CLIPS && SDL_GetPathInfo(path, &info) == !confirm);
    }
    gallery_poll(&f, true);
    CHECK(g->count == 2);
    CHECK(SDL_RemovePath("replays/new.azclip"));
    g->refresh = true;
    gallery_poll(&f, true);
    CHECK(g->count == 1 && g->cards[0].valid && g->at == 0);
    CHECK(press(&f, NAV_BACK, SCREEN_EXTRAS));
    front_close(&f);
    return true;
}

int main(void)
{
    if (!settings() || !adoption() || !image() || !materials() || !menus() || !browsing() ||
        !replay_wire() || !replay_imports() || !replay_files()) return 1;
    puts("Settings, earlier files, image check, menus and file list passed");
    return 0;
}
