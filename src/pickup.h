/* Working N64 ABI views. Callers always supply two words to award via jalr.
 * Several callees ignore both arguments. The low halves at 1E and 22 are signed. */
typedef struct Pickup {
    int x, y, z, layer;
    int kind, parameter;
    void (*award)(int, int);
    int width, height;
    u32 selector;
    byte *presentation;
    int collected;
} Pickup;
typedef char check_record[sizeof(Pickup) == 0x30 ? 1 : -1];
