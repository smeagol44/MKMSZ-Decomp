/* Water class 0x4B. The two trigger numbers index 0x3C-byte records.
 * +6F8 holds a range in scene coordinates, not a record pointer. */
typedef struct {
    byte pad[0x6F4];
    int trigger, range, animation_trigger, texture;
} WaterArgs;

extern void water_patrol_contact_hazard(void);
