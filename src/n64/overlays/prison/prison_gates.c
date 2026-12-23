#include "model_grid.h"
#include "damage.h"
#include "action_calls.h"
#include "stage_sound.h"
#include "trigger_switch.h"

#include "event_region.h"

struct Img;
extern Trigger *scene_blocks;
extern short enemy_command_signals;
extern short field_802F26A0[2], field_802F26A4[2];
extern short field_802F2712[2], field_802F2714, field_802F2716;
extern void queue_texture_frame(byte *);
extern void index_texture_frames(struct Img **);
extern void reaction_hazard_hit_process(void);
extern void sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_world_x(int);
extern void prison_flicker_panel(void), prison_stage_capture(void);
extern byte scene_block_active[];
extern short field_801AE760, field_801AE764;

#define PANEL(i) scene_objects[field_802F26A0[i]]
#define GATE(i) scene_objects[field_802F26A4[i]]
#define CENTER scene_objects[103].x
#define PX (player_actor->x >> 8)
#define FIXED(x) ((int)((u32)(x) << 8))
#define ABS(n) ((n) < 0 ? -(n) : (n))

void prison_update_gate_panels(void)
{
    struct Img *frames[10];
    int i, j;
    int frame, advance;
    short playerContact = 0;
    int initialY;
    short phase;
    short touching[2] = {0, 0};
    StageSound sound;
    u16 damage;
    int nearest, distance, best;
    Controller *c;

    sound.trigger.flags = 0;
    damage = (difficulty + 2) * 4;
    sfx_play_tagged(0x116, 0x30, 0, &sound.trigger);
    frame = -1;
    phase = 0;
    advance = 1;
    sound.trigger.level = 0;
    sound.trigger.pan = 0;
    wess_queue_tag_update(0x30, &sound);
    scene_blocks[27].x += 216;
    scene_blocks[28].x -= 40;
    index_texture_frames(frames);
    field_802F2716 = 0;
    field_802F2714 = 0; /* Direct store to field_802F2712[1]. */
    field_802F2712[0] = 0;
    initialY = PANEL(0).y;
    for (;;) {
        while (ABS(PX - (CENTER + 500)) > 1500) {
            if (sound.trigger.level) {
                sound.trigger.level = 0;
                sound.trigger.pan = 0;
                wess_queue_tag_update(0x30, &sound);
            }
            controller_wait(2);
        }
        /* On this path panel zero is within 2000. See omega2-prison.md. */
        best = 400000;
        for (i = 0; i < 2; i++) {
            distance = ABS(PANEL(i).x - PX);
            if (distance < best) {
                best = distance;
                nearest = i;
            }
        }
        best >>= 2;
        if (PANEL(nearest).y != initialY) {
            sound.trigger.level = 0;
            sound.trigger.pan = 0;
            wess_queue_tag_update(0x30, &sound);
        } else {
            if (best > 127) best = 127;
            best = 127 - best;
            sound.trigger.level = best;
            sound.trigger.pan = sfx_pan_at_world_x(PANEL(nearest).x);
            wess_queue_tag_update(0x30, &sound);
        }
        if (advance) {
            frame++;
            if (frame >= 10) frame = 0;
            queue_texture_frame((byte *)frames[frame]);
        }
        advance ^= 1;

        if (!field_801AE760 && field_801AE764 <= 0) {
            if (!phase && (controller_find_masked(2, 0xFFFF) || controller_find_masked(3, 0xFFFF))) {
                phase = 1;
            }
            for (i = 0; i < 2; i++) {
                if (!field_802F2712[i] && PX < GATE(i).x) {
                    if ((i == 1) & (phase == 0)) continue;
                    if ((i == 1) & (phase != 0)) {
                        if (controller_find_masked(2, 0xFFFF) || controller_find_masked(3, 0xFFFF))
                            continue;
                        if (PX < CENTER) {
                            phase = 0;
                            continue;
                        }
                        phase = -1;
                        scene_block_active[28] = 0;
                        controller_clone_alloc(0x15, prison_stage_capture);
                    }
                    g_current_controller->arg0 = i;
                    controller_clone_alloc(0x15, prison_flicker_panel);
                    if (!i) {
                        scene_block_active[27] = 0;
                        scene_blocks[27].x -= 176;
                    }
                }
                if (field_802F2712[i] && PX > GATE(i).x) {
                    field_802F2712[i] = 0;
                    if (!i) {
                        scene_block_active[27] = 1;
                        enemy_command_signals = 0x10;
                    }
                }
            }
        }
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 2; j++) {
                c = controller_find_masked(j + 2, 0xFFFF);
                if (!c || model_grid_gate == (u32)c || ((c->action == 0x504) | (c->action == 0x502)))
                    continue;
                if (PANEL(i).y == initialY &&
                    FIXED(GATE(i).x) <= actor_right_fixed(c->actor) &&
                    FIXED(GATE(i).x) >= actor_left_fixed(c->actor)) {
                    if (!touching[j]) {
                        touching[j] = i + 1;
                        sfx_play_panned(0x117, 0, sfx_pan_at_world_x(GATE(i).x));
                        controller_apply_damage(c, &damage);
                        /* Stock adds 1000 to the fixed value before shifting again. */
                        if (phase != 1)
                            c->args[6] = ((u32)c->actor->x + 1000) << 8;
                        else
                            c->args[6] = (u32)c->actor->x + (i + 1 == phase ? -0x3E800 : 0x3E800);
                        c->saved_entry = reaction_hazard_hit_process;
                        actor_install_reaction((int)reaction_hazard_hit_process, c);
                    }
                } else if (touching[j] == i + 1) {
                    touching[j] = 0;
                }
            }
            if (PANEL(i).y == initialY &&
                FIXED(GATE(i).x) <= actor_right_fixed(player_actor) &&
                FIXED(GATE(i).x) >= actor_left_fixed(player_actor) &&
                ((g_player_controller->action != 0x502) & (g_player_controller->action != 0x509))) {
                if (!playerContact) {
                    sfx_play_panned(0x117, 0, sfx_pan_at_world_x(GATE(i).x));
                    playerContact = i + 1;
                    controller_apply_damage(g_player_controller, &damage);
                    if (phase != 1)
                        g_player_controller->args[6] = FIXED(GATE(i).x);
                    else
                        g_player_controller->args[6] = (u32)player_actor->x + (i + 1 == phase ? -0x3E800 : 0x3E800);
                    g_player_controller->saved_entry = reaction_hazard_hit_process;
                    actor_install_reaction((int)reaction_hazard_hit_process, g_player_controller);
                }
            } else if (playerContact == i + 1) {
                playerContact = 0;
            }
        }
        controller_wait(2);
    }
}
