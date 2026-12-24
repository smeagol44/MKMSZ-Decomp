/* Exercise private projection and package helpers without exposing a
 * loader for unauthenticated user files. No commercial data. */
#include "../practice/temple.c"
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "Temple check at %d\n", __LINE__); return 1; } } while (0)

int main(void)
{
    /* CLEAR, A, B, AB, ABA (next free slot), END. */
    unsigned codes[] = {256,65,66,258,260,257};
    byte data[16] = {0}, result[8] = {0};
    for (unsigned i = 0; i < COUNT(codes); ++i) {
        for (int bit = 8; bit >= 0; --bit) {
            unsigned k = i*9 + 8-bit;
            data[4 + k/8] |= ((codes[i] >> bit) & 1) << (7 - k%8);
        }
    }
    image = data;
    init_package_dictionary();
    decode_package_codes(0, sizeof(data), result);
    CHECK(!memcmp(result, "ABABABA", 8));
    CHECK(color(0x801f) == 0xff0000ff && color(0xfc00) == 0xffff0000 && color(0) == 0);

    /* All leaves select a single two-sided square, only one winding draws.
     * Reused coordinates must index the same four points. */
    Temple *t = calloc(1, sizeof(Temple));
    CHECK(t);
    for (int k = 0; k < TREE_WORDS; ++k) t->leaves[k] = 1u << 24;
    Object *o = t->objects;
    o->faces = 2;
    for (int k = 0; k < 3; ++k) o->transform.m[k][k] = Q12_ONE;
    RawCorner square[] = {{-80,-80,0,0x800}, {80,-80,0,0}, {80,80,0,0}, {-80,80,0,15}};
    for (int i = 0; i < 4; ++i) {
        t->faces[0].corners[i] = square[i];
        t->faces[1].corners[i] = square[(4-i)%4];
    }
    mesh_output = t->coordinates;
    o->mesh = scene_index_face_vertices(t->faces, 2, &o->vertices);
    CHECK(o->vertices == 4);
    t->light[0][0][1] = 50;
    draw_brighten_quad_rgb(t->light[0]);
    const TempleView *v = temple_view(t, 0);
    CHECK(v && v->count == 1);
    CHECK(v->quads[0].p[0].x == -40 && v->quads[0].p[0].y == 52);
    CHECK(v->quads[0].p[0].tint == 0xff006400 && v->quads[0].p[1].u == 15);
    v = temple_view(t, 20);
    CHECK(v && v->camera_x == 18 && v->quads[0].p[0].x == -49);
    free(t);
    return 0;
}
