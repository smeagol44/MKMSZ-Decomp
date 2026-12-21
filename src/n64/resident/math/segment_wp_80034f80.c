#include "matrix_ops.h"
#include "contact_bounds.h"

int contact_hull_contains_xy(int *pos, ContactHull *hull)
{
    int delta[3];
    short direction[4];
    int face;

    /* GCC 2.7.2, N64 only. Each face imports existing stack bytes.
     * The normalizer writes nothing on zero XY. The first test can read
     * caller SP-0x20 from face construction or a previous point test.
     * Later faces inherit the last direction in the same frame.
     * See docs/campaigns/omega/13/omega13-collision.md before changing either frame. */
    for (face = 0; face < 6; face++) {
        __asm__("" : "=m"(direction));
        delta[0] = pos[0] - hull->point[face][0];
        delta[1] = pos[1] - hull->point[face][1];
        delta[2] = 0;
        vector_normalize_q12_short(delta, direction);
        if (direction[0] * hull->normal[face][0] + direction[1] * hull->normal[face][1] > 0)
            return 0;
    }
    return 1;
}
