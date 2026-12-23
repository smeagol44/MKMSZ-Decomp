#include "frame_camera.h"
#include "stage_storage.h"
#include "frame_origin.h"
#include "action_calls.h"
#include "matrix_ops.h"
#include "stage_path.h"

/* Main thread after arena, display and brightness setup. The view modes below
 * share globals with the stage overlays. Individual linker labels and the
 * wider views describe the same storage. See docs/campaigns/omega/10/omega10-frame-loop.md. */
extern int D_8009A904;
extern int D_8009A908;
extern void actor_update_stage_contacts(Actor *actor, int arg1, int arg2);
extern int angle_from_inverted_y(int x, int y);
extern int angle_sine_q12_alt(int angle);
extern void arena_base_advance(u32 address);
extern void arena_cursor_reset(void);
extern u32 arena_next_payload_peek(void);
extern Controller controller_sentinel;
extern int display_wait_for_swap_idle(int unused);
extern void drain_image_uploads(int single);
extern void draw_begin_frame(void);
extern void draw_submit_display_list(void);
extern short field_8009A604[3];
extern byte field_8009A8AC[];
extern short field_8009A8E2;
extern int view_height_above_floor;
extern int field_8009A900;
extern int stage_view_mode;
extern int field_8009A918;
extern int camera_shake_offset;
extern int field_8009A92C;
extern int frame_hold_count;
extern int frame_loop_enabled;
extern short input_tape_mode;
extern int camera_origin[];
extern short *field_800C11D4;
extern short field_800C1310[];
extern short loading_text_active;
extern byte *decode_cursor;
extern int gameplay_hold;

extern short field_80111FB8;
extern int player_experience;
extern int field_801AE6F0;
extern short field_802C0F94;

extern unsigned char decode_memory[];
extern short game_mode;
extern void pad_request_sample(void);
extern void frontend_launch_boot_screens(void);
extern void input_setup_buttons(void);
extern void draw_stage_gradient(void);
extern void func_80064930(void);
extern void func_8007077C(int value);
extern void func_80070784(int);
extern void func_800707C4(int, int);
extern void func_800707DC(void *);
extern void glyph_draw_fixed_text(byte *text);
extern int pad_read_mapped_buttons(void);
extern void palette_upload(byte *source, int count_word, short id, short mode);
extern u16 pickup_state;
extern void presentation_setup(int x, int y, int arg);
extern void reset_image_slots(void);
extern short scheduler_mode;
extern int stage_id;
extern void transform_install_rotation(void *coefficients);
extern void transform_install_translation(void *input);
extern int view_divisor;
extern int view_scale;
extern void view_set_focal_length(int focal_length);
extern void actor_update_and_draw_list(void *, Actor **);
extern void controller_dispatch(void);
extern void controller_pool_init(void);

extern int field_8009A8F0;
extern byte field_800AA320[];
extern u32 field_800B757C;
extern short field_800C25AC[3];
extern short field_800C25AE;
extern short field_800C25B0;
extern Actor field_800C2728;

/* Camera +40. This view lets the path solver address the output slots
 * together, while frame setup and selection access the words separately. */
typedef struct {
    int locked;
    volatile int order;
    int index;
    Path *path;
    u32 pos;
    int pad[12];
    PathTangent tangent;
} PathState;
extern PathState path_state;
extern int field_80111E64;
extern int field_80111F9C;
extern int field_802C0F80[3];
extern int field_802C19E8[3];
extern int field_802C19EC;
extern int field_802E7DB0[3];
extern int field_802E7DC0;
extern int frame_direction[3];
extern int field_802E7DD4;
extern Controller *free_controllers;
extern volatile u16 scheduler_extra;

typedef struct { u16 type; Process entry; } FrameAction;
extern FrameAction frame_actions[64];
typedef char check_frame_action[sizeof(FrameAction) == 8 ? 1 : -1];
extern Transform view_matrix;

#define camera stage_camera
#define angles field_8009A604
#define view_mode stage_view_mode
#define axis field_802C0F80
#define input_top field_800C11D4
#define input_ids field_800C1310

/* Form word differences and products before shifting back to fixed point. */
#define DIFF(a,b) ((int)((u32)(a)-(b)))
#define MUL(a,b) ((int)((u32)(a)*(b)))
#define FIX(a) ((u32)(a) << 8)
#define CAMERA_ANGLE(px,pz) \
    dx = DIFF(px, player_actor->x) >> 8; \
    dz = DIFF(pz, player_actor->z) >> 8; \
    yaw = angle_from_inverted_y(dz, dx) + 2048
#define SHIFT_COORDS() \
    camera.x >>= 8; camera.y >>= 8; camera.z >>= 8; \
    camera.tx >>= 8; camera.ty >>= 8; camera.tz >>= 8
#define CLAMP_AND_STEP() \
    if (stage_id != 1) D_8009A908 += (u32)(field_80111E64 >> 14); \
    if (camera.ty > camera.max_y) camera.ty = camera.max_y; \
    if (camera.ty < camera.min_y) camera.ty = camera.min_y; \
    camera.fade += (u32)camera.step; \
    if (camera.fade > 1024) camera.fade = 1024
#define SELECT_PATH(step) \
    for (i = 0; i < field_801AE6F0; ++i) { \
        Path *path = &stage_motion_path[i]; \
        if ((path->flags & 0x4000) && path->order == (int)((u32)path_state.order + (step))) { \
            path_state.path = path; break; \
        } \
    } \
    path_state.index = i; path_state.pos = 0; \
    path_state.tangent.x = 0; path_state.tangent.y = 1024; path_state.tangent.z = 0; \
    path_state.order += (u32)(step)
#define INSTALL_VIEW() \
    transform_install_translation(&view_matrix); \
    transform_install_rotation(&view_matrix)
#define PUBLISH(px,py,pz) \
    transform_rotation_xyz(angles, &view_matrix); \
    view_matrix.x = DIFF(camera_shake_offset, px >> 8); \
    view_matrix.y = DIFF(field_8009A92C, py >> 8); \
    view_matrix.z = -(pz >> 8); \
    field_802C1968.xy.x = px >> 8; field_802C1968.xy.y = py >> 8

void game_frame_loop(void)
{
    /* Preserve the original stack slots for these scratch areas. */
    PathState *ps;
    int pad[10];
    int *normal;
    register int *relative __asm__("$16");
    byte info[40], other[40];
    volatile int unused;
    volatile int speed, dx, dy, dz, yaw, status, distance, direction, offset, pitch;
    volatile int path_y;
    int pad2[8];
    int scratch;

    int i, x, y, w, h, px, py, weight, left, right, top, bottom;
    Controller *enemy;
    u16 id;

    /* The spline can leave sp+CC untouched. Retain even its incoming
     * contents on a locked or inactive first frame. */
    __asm__("" : "=m"(path_y));
    decode_buffer = decode_memory;
    func_800707C4(14, 0);
    player_experience = 0;
    field_802C0F94 = 1;
    input_setup_buttons();
    arena_cursor_reset();
    stage_id = -1;
    func_80064930();
    field_800B757C = arena_next_payload_peek();
    arena_base_advance(field_800B757C);

    {
        register int *initial_width __asm__("$16") = &camera.width;
        *initial_width = 128;
    }
    camera.height = 128;
    camera.bias_x = 0;
    camera.bias_y = -12000;
    camera.unknown10 = 0;
    camera.fade = 1024;
    camera.step = 64;
    pickup_state = 0;
    func_800707DC(info);
    func_800707DC(other);
    controller_pool_init();
    gameplay_hold = 0;
    loading_text_active = 1;
    reset_image_slots();
    controller_clone_alloc(0x15, frontend_launch_boot_screens);
    controller_dispatch();
    palette_upload(field_8009A8AC, 256, 0x1C1, 0);

    ps = &path_state;
    for (;;) {
        if (field_8009A8E2 && player_actor) {
            if ((player_actor->render & 16) && g_player_controller->action == 0x30E) {
                camera.bias_x += 2048U;
                if (camera.bias_x > 48000) camera.bias_x = 48000;
            } else if (!(player_actor->render & 16) && g_player_controller->action == 0x30E) {
                camera.bias_x -= 2048U;
                if (camera.bias_x < -48000) camera.bias_x = -48000;
            } else {
                int pan = camera.bias_x >> 8;
                if ((pan < 0 ? -pan : pan) - 8 <= 0) camera.bias_x = 0;
                else if (camera.bias_x > 0) camera.bias_x -= 2048U;
                else camera.bias_x += 2048U;
            }
            if (camera.width < 128) {
                camera.width += 8;
                if (camera.width > 128) camera.width = 128;
            }
        }
        view_set_focal_length(view_divisor);
        (void)scheduler_extra;
        draw_begin_frame();
        if (input_tape_mode) {
            presentation_setup(24, 210, 1);
            glyph_draw_fixed_text(field_800AA320);
        }
        g_current_controller = &controller_sentinel;
        decode_cursor = decode_buffer;
        /* 80015D90 stacks IDs from two masks. Pop in reverse order until
         * the pool is empty. Suppressed actions still consume their ID. */
        while (input_top != input_ids) {
            if (!free_controllers) break;
            id = (u16)*--input_top;
            if (frame_actions[id].entry && scheduler_mode < 3)
                controller_clone_alloc(frame_actions[id].type, frame_actions[id].entry);
        }
        controller_dispatch();
        pad_request_sample();
        if ((u16)game_mode != 22 && (((scheduler_mode < 3) | (scheduler_mode == 5)) || scheduler_mode == 6)) {
            if (player_actor) actor_update_stage_contacts(player_actor, -4096, 4096);
            for (i = 0; i < 2; i++) {
                enemy = controller_find_masked(i + 2, 0xFFFF);
                if (enemy) actor_update_stage_contacts(enemy->actor, -4096, 4096);
            }
        }
        if (player_actor && g_player_controller) {
            if (view_mode == 0) {
                int *origin = &view_matrix.x;
                int shift;

                /* Save and immediately restore X, as stock does. */
                i = g_player_controller->actor->x;
                g_player_controller->actor->x = field_8009A918;
                g_player_controller->actor->x = i;
                *origin = DIFF(camera_shake_offset, camera_origin[0] >> 8);
                shift = field_8009A92C + 160U;
                view_matrix.y = shift - (u32)(camera_origin[1] >> 8);
                view_matrix.z = -(player_actor->z >> 8) + 512;
                field_802C1968.xy.x = camera_origin[0] >> 8;
                field_802C1968.xy.y = camera_origin[1] >> 8;
                INSTALL_VIEW();
            } else if (view_mode == 2) {
                if (player_actor->heading_x >= 4080 || !player_actor->heading_z) {
                    /* Track outside a dead zone, then interpolate. X and Y
                     * shift the sum, whereas Z shifts each term first. */
                    camera.tx = player_actor->x;
                    if (!(player_actor->flags & 128)) camera.ty = DIFF(player_actor->y, view_height_above_floor);
                    camera.tz = player_actor->z - FIX(view_scale);
                    if (field_80111FB8) camera.tz = camera.z;
                    CAMERA_ANGLE(camera.tx, camera.tz);
                    D_8009A908 = (yaw - 4096) >> 3;
                    px = camera.tx >> 8;
                    py = camera.ty >> 8;
                    x = (camera.x >> 8) + (camera.bias_x >> 8);
                    w = camera.width >> 1;
                    left = x - w;
                    y = (camera.y >> 8) + (camera.bias_y >> 8);
                    h = camera.height >> 1; top = y - h;
                    right = x + w;
                    bottom = y + h;
                    if (px > right) camera.tx = (u32)player_actor->x - camera.bias_x - ((u32)camera.width << 7);
                    else if (px < left) camera.tx = (u32)player_actor->x - camera.bias_x + ((u32)camera.width << 7);
                    else camera.tx = camera.x;
                    if (player_actor->flags & 128) camera.ty = camera.y;
                    else if (py > bottom)
                        camera.ty = (u32)player_actor->y - camera.bias_y - ((u32)camera.height << 7) - view_height_above_floor;
                    else if (py < top)
                        camera.ty = (u32)player_actor->y - camera.bias_y + ((u32)camera.height << 7) - view_height_above_floor;
                    else camera.ty = camera.y;
                    if (camera.lock_x) {
                        if (field_80111E64 > camera.max_x) field_80111E64 = camera.max_x;
                        if (field_80111E64 < trigger_window_min_x[0]) field_80111E64 = trigger_window_min_x[0];
                    }
                    CLAMP_AND_STEP();
                    weight = camera.fade;
                    SHIFT_COORDS();
                    if (camera.tx != camera.x)
                        camera.x = (int)((u32)camera.x * (1024U - weight) + (u32)camera.tx * weight) >> 10;
                    if (camera.ty != camera.y)
                        camera.y = (int)((u32)camera.y * (1024U - weight) + (u32)camera.ty * weight) >> 10;
                    if (camera.tz != camera.z)
                        camera.z = (MUL(camera.z, 1024U - weight) >> 10) + (MUL(camera.tz, weight) >> 10);
                    angles[0] = 0; angles[2] = 0; angles[1] = 0;
                    camera.x = FIX(camera.x); camera.y = FIX(camera.y); camera.z = FIX(camera.z);
                    PUBLISH(camera.x, camera.y, camera.z);
                    INSTALL_VIEW();
                } else {
                    /* Rotate the view-scale vector using the actor axis. */
                    camera.width = 0;
                    camera.bias_x = 0;
                    field_802E7DD4 = 0;
                    __asm__("" : : "m"(field_802E7DD4));
                    {
                        int t;
                        t = player_actor->heading_z;
                        frame_direction[0] = t;
                        t = player_actor->heading_x;
                        frame_direction[2] = t;
                    }
                    vector_normalize_q12_word(frame_direction, axis);
                    direction = angle_from_inverted_y(axis[0], axis[2]);
                    angles[0] = 0;
                    angles[2] = 0;
                    view_matrix.x = view_matrix.y = view_matrix.z = 0;
                    angles[1] = -direction;
                    transform_rotation_xyz(angles, &view_matrix);
                    transform_install_rotation(&view_matrix);
                    transform_install_translation(&view_matrix);
                    field_800C25B0 = field_800C25AE = 0;
                    *field_800C25AC = view_scale;
                    transform_current_point(field_800C25AC, axis, &scratch);
                    camera.tx = FIX(axis[0]) + player_actor->x;
                    camera.ty = FIX(axis[1]) + player_actor->y - view_height_above_floor;
                    camera.tz = FIX(axis[2]) + player_actor->z;
                    CAMERA_ANGLE(camera.tx, camera.tz);
                    D_8009A908 = (yaw - 4096) >> 4;
                    if (camera.lock_x) {
                        if (camera.tx > camera.max_x) camera.tx = camera.max_x;
                        if (camera.tx < camera.min_x) camera.tx = camera.min_x;
                    }
                    CLAMP_AND_STEP();
                    weight = angle_sine_q12_alt(camera.fade) + 4096; weight >>= 5;
                    SHIFT_COORDS();
                    angles[0] = 0;
                    angles[2] = 0;
                    angles[1] = yaw;
                    camera.x = (MUL(camera.x, 256 - weight) >> 8) + (MUL(camera.tx, weight) >> 8);
                    camera.y = (MUL(camera.y, 256 - weight) >> 8) + (MUL(camera.ty, weight) >> 8);
                    camera.z = (MUL(camera.z, 256 - weight) >> 8) + (MUL(camera.tz, weight) >> 8);
                    camera.x = FIX(camera.x); camera.y = FIX(camera.y); camera.z = FIX(camera.z);
                    PUBLISH(camera.x, camera.y, camera.z);
                    INSTALL_VIEW();
                }
            } else {
                speed = 0;
                CAMERA_ANGLE(camera.x, camera.z);
                D_8009A908 = (yaw - 4096) >> 3;
                dy = (int)((u32)camera.y - player_actor->y + 0x6C00) >> 8;
                dz = DIFF(camera.z, player_actor->z) >> 8;
                pitch = angle_from_inverted_y(dz, -dy) + 2048;
                /* Stock computes pitch, then discards it. */
                pitch = 0;
                D_8009A904 = (pitch - 4096) >> 1;
                field_802E7DD4 = 0;
                {
                    register int t __asm__("$3");
                    t = player_actor->heading_z;
                    frame_direction[0] = t;
                    t = player_actor->heading_x;
                    frame_direction[2] = t;
                }
                vector_normalize_q12_word(frame_direction, axis);
                {
                    int heading = angle_from_inverted_y(axis[0], axis[2]);
                    field_802C19EC = 0;
                    relative = field_802C19E8;
                    normal = field_802E7DB0;
                    *relative = DIFF(camera.x, player_actor->x) >> 8;
                    field_802C19E8[2] = DIFF(player_actor->z, camera.z) >> 8;
                    direction = heading;
                }
                vector_normalize_q12_word(relative, normal);
                {
                    int qx, qz, a, b;
                    register int tx __asm__("$2");

                    /* With -g the load and multiply must share a line. */
                    qx = *relative; qx *= (u32)qx;
                    qz = field_802C19E8[2]; qz *= (u32)qz;
                    a = axis[0];
                    tx = *normal; a *= (u32)tx;
                    distance = (u32)qx + qz;
                    tx = field_802E7DB0[2]; b = MUL(axis[2], tx);
                    frame_direction[0] = a >> 12;
                    frame_direction[2] = b >> 12;
                }
                func_80070784(-1);
                offset = direction - yaw + 2048;
                if (offset < 0) offset += 4096;
                if (offset > 1032) {
                    offset -= 1024;
                    speed = MUL(offset, 0xC0000) >> 7;
                } else if (offset < 1016) {
                    offset -= 1024;
                    offset = -offset;
                    speed = (int)-(0xC0000U * offset) >> 7;
                }
                if (field_8009A8F0) speed = 0;
                /* Keep the view base live through the path update. */
                __asm__("" : : "m"(camera.width));
                if (!path_state.locked) {
                    register int entry __asm__("$4") = path_state.index;
                    int position = path_state.pos;
                    status = path_evaluate_motion(entry, position, speed,
                        &ps->pos, &camera.x, &path_y, &camera.z, &field_800C2728, &ps->tangent);
                    if (!status) {
                        SELECT_PATH(1);
                    } else if (status < 0 && path_state.order > 1) {
                        SELECT_PATH(-1);
                    }
                }
                if (path_state.locked && !camera.lock_x) path_state.locked = 0;
                if ((((int)((u32)path_y - player_actor->y - 0xB400U) < 0
                    ? DIFF(0xB400U, (u32)path_y - player_actor->y)
                    : (int)((u32)path_y - player_actor->y - 0xB400U)) >> 8) > 0)
                    path_y = player_actor->y - 0xB400U;
                distance = DIFF(path_y, camera.y) >> 8;
                if (distance > 32) camera.y += 8192U;
                else if (distance < -32) camera.y -= 8192U;
                else camera.y = path_y;
                if (camera.y > field_8009A900) camera.y = field_8009A900;
                if (camera.lock_x) {
                    if (camera.x > camera.max_x) {
                        camera.x = camera.max_x;
                        camera.locked = 1;
                    }
                    /* This compares X with the lower Y bound, then sets X
                     * to the lower X bound. The asymmetry is in the ROM. */
                    if (camera.x < camera.min_y) {
                        camera.locked = 1;
                        camera.x = camera.min_x;
                    }
                }
                speed = 0;
                CAMERA_ANGLE(camera.x, camera.z);
                if (camera.lock_x) {
                    if (yaw > camera.max_angle) yaw = camera.max_angle;
                    if (yaw < camera.min_angle) yaw = camera.min_angle;
                }
                angles[0] = pitch;
                angles[2] = 0;
                angles[1] = yaw;
                PUBLISH(camera.x, camera.y, camera.z);
                INSTALL_VIEW();
            }
        } else {
            INSTALL_VIEW();
        }
        if (frame_loop_enabled) {
            draw_stage_gradient();
            actor_update_and_draw_list(&field_802C1968, &active_actors);
            display_wait_for_swap_idle(0);
            field_80111F9C = field_802E7DC0;
            func_8007077C(0);
            while (scheduler_extra < 2) {}
            drain_image_uploads(0);
            if (!frame_hold_count) draw_submit_display_list();
            else frame_hold_count -= 1U;
        }
        pad_read_mapped_buttons();
    }
}
