#include "action_calls.h"
#include "stage_sound.h"
extern int actor_bottom_fixed(Actor *);
extern int field_802C0FF0, field_802E83D8;
extern u32 field_802E72C4;
extern short field_802F5E38, g_stage_selector;
extern int func_80015FD8(int);
extern void func_80064C18(int, int, int);
extern void func_80081148(int);
extern void func_802ED05C(void), func_802ED364(void), func_802ED7A4(void);
extern void func_802EDCB8(u32 *, int, int, int);
extern int palette_acquire(byte *, short, short);
extern void palette_release(short);
extern int texture_acquire(short, short);
extern void texture_release(int);

#define CURRENT g_current_controller
#define SELF CURRENT->actor
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define NEAR (ABS(player_actor->x - SELF->x) < 217600 && ABS(player_actor->y - SELF->y) < 64000)
#define UPDATE() do { \
    func_802ED7A4(); \
    SELF->phase += SELF->step; \
    if (ABS((int)SELF->phase) == 0xC800) \
        SELF->step = -SELF->step; \
} while (0)
#define TICK() do { animation_rate_advance(); controller_wait(2); } while (0)
#define STREAM(i) ({ register u32 offset __asm__("$16") = table[i]; (byte *)(field_802E72C4 + offset); })
#define REACT(v) if (CURRENT->field654 != 0xA6) func_802EDCB8(table, v, palette, palette2)

void func_802EDF50(void)
{
    StageSound sound;
    int palette, palette2;
    register int texture __asm__("$17");
    byte *stream, *first, *second;
    u32 *table;
    register u32 *selected __asm__("$16");
    int variant;
    u16 turn, hide, attack;
    int center, range;
    short frames;
    int dx, dy, next;
    int motion;
    int previous;
    short i, j;
    register short playing __asm__("$19");

    variant = CURRENT->arg0;
    center = (int)CURRENT->records;
    range = CURRENT->args[1];
    if (!variant) {
        frames = 15;
        turn = 8;
        hide = 7;
        attack = 12;
        first = (byte *)field_802E72C4 + 0x1D8;
        second = (byte *)field_802E72C4 + 0x25C;
        table = (u32 *)field_802E72C4;
    } else {
        frames = 16;
        turn = 7;
        hide = 6;
        attack = 13;
        first = (byte *)field_802E72C4 + 0x2E0;
        second = (byte *)field_802E72C4 + 0x364;
        table = (u32 *)(field_802E72C4 + 0x14);
    }
    palette = palette_acquire(first + 4, 256, 0);
    if (palette < 0)
        func_80028564();
    palette2 = palette_acquire(second + 4, 256, 0);
    if (palette2 < 0) {
        palette_release(palette);
        func_80028564();
    }
    if (!variant)
        texture = texture_acquire(97, 89);
    else
        texture = texture_acquire(117, 86);
    if (texture < 0) {
        palette_release(palette);
        palette_release(palette2);
        func_80028564();
    }
    selected = table;
    if (!actor_from_selector(selected, 0, (byte *)field_802E72C4, 1)) {
        palette_release(palette);
        palette_release(palette2);
        texture_release(texture);
        func_80028564();
    }
    SELF->texture_copy = texture;
    SELF->x = center;
    SELF->y = CURRENT->args[0] << 8;
    SELF->layer = field_802C0FF0;
    SELF->fieldD8 = 0x6C;
    SELF->render = 0x40;
    SELF->flags = 2;
    field_802F5E38++;
    SELF->palette = palette - 0x80;
    stream = CURRENT->stream = (byte *)(field_802E72C4 + *selected);
    actor_list_insert(SELF, &active_actors);
    animation_rate_init(2);
    SELF->field78 = 25;
    CURRENT->action = 0x700;
    CURRENT->field654 = 0xA6;
    SELF->y = CURRENT->args[0] << 8;
    SELF->phase = 0;
    SELF->step = 0x1400;
    motion = 0;
    CURRENT->args[4] = 0;
    for (;;) {
        playing = 0;
        previous = motion;
        do {
            CURRENT->stream = stream;
            for (i = 0; i < frames * 2; i++) {
                if (NEAR) {
                    if (playing <= 0) {
                        sound.params.kind = 0;
                        func_80064EC8(0xB4 + variant + playing, variant + 3, func_80064FA4(), &sound.params);
                        playing++;
                    } else {
                        sound.params.field5 = func_80064FA4();
                        func_80080D40(variant + 3, &sound);
                    }
                } else if (playing) {
                    playing = 0;
                    func_80081148(variant + 3);
                }
                dx = SELF->x - player_actor->x;
                dy = (CURRENT->args[0] << 8) - actor_bottom_fixed(player_actor);
                if (motion) {
                    motion = dx > 0 ? -100000 : 100000;
                    next = SELF->x + ((motion >> 7) + (motion >> 8));
                    if (ABS(center - next) > range || (u32)(dy + 70000) > 80000)
                        motion = 1;
                    SELF->field14 = motion ^ 1;
                } else if ((ABS(center - player_actor->x) < range && (u32)(dy + 70000) <= 80000) ||
                           CURRENT->args[4]) {
                    motion = 1;
                }
                if (func_80016008((difficulty + 2) * 125) == 0x8000 &&
                    (((i == attack * 2 - 1) && dx > 0 && dx < 64000) ||
                     (i == 9 && dx < 0 && dx > -64000)) &&
                    (u32)(dy + 70000) <= 80000) {
                    field_802E83D8 = player_actor->x;
                    SELF->field14 = 0;
                    CURRENT->arg0 = 0;
                    if (CURRENT->args[4])
                        ((Controller *)CURRENT->args[4])->args[5] = 0;
                    CURRENT->args[5] = (u32)CURRENT;
                    controller_clone_alloc(0x15, func_802ED364);
                    CURRENT->args[4] = (u32)CURRENT->next;
                    controller_clone_alloc(0x15, func_802ED05C);
                    for (j = 0; j < 18; j++) {
                        UPDATE();
                        if (j == 0)
                            animation_rate_advance();
                        controller_wait(2);
                    }
                } else {
                    UPDATE();
                    TICK();
                }
            }
            previous = motion;
        } while ((ABS(dx) > range && g_stage_selector < 7) || !previous || func_80016008(500) == 0x8000);
        SELF->field14 = 0;
        CURRENT->stream = STREAM(1);
        for (i = 0; i < turn * 2; i++) {
            UPDATE();
            TICK();
        }
        SELF->palette = palette2 - 0x80;
        SELF->flags |= 0x2000;
        SELF->phase = 0;
        SELF->step = 0;
        func_80081148(variant + 3);
        if (NEAR)
            func_80064C18(0xB3, variant + 3, func_80064FA4());
        CURRENT->stream = STREAM(2);
        for (i = 0; i < hide * 2; i++) {
            REACT(1);
            TICK();
        }
        REACT(1);
        SELF->flags |= 0x20;
        CURRENT->action = 0x502;
        controller_wait(120);
        SELF->flags &= ~0x20;
        CURRENT->action = 0x700;
        SELF->x = center + func_80015FD8(range);
        SELF->y = CURRENT->args[0] << 8;
        if (NEAR)
            func_80064C18(0xB3, variant + 3, func_80064FA4());
        CURRENT->stream = STREAM(3);
        for (i = 0; i < hide * 2; i++)
            TICK();
        REACT(0);
        SELF->palette = palette - 0x80;
        SELF->flags &= ~0x2000;
        SELF->phase = 0;
        SELF->step = 0x1400;
        CURRENT->stream = STREAM(4);
        for (i = 0; i < turn * 2; i++) {
            UPDATE();
            TICK();
        }
    }
}
