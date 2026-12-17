/* The current 3x3 rotation at 801114F8 and the translation after it, plus the
 * fixed-point copy kept in field_802C1768. Shared by the matrix helpers. */
typedef struct {
    short m[3][3];
    int x, y, z;
} Transform;

extern Transform field_802C1768;
extern float field_801114F8[3][3];
extern float field_8011151C, field_80111520, field_80111524;
