extern float field_801114F8[9];
extern float field_8011151C, field_80111520, field_80111524;

void func_80070ECC(short *in, int *out)
{
    float x = in[0];
    float y = in[1];
    float z = in[2];
    out[0] = field_801114F8[0] * x + field_801114F8[1] * y + field_801114F8[2] * z + field_8011151C;
    out[1] = field_801114F8[3] * x + field_801114F8[4] * y + field_801114F8[5] * z + field_80111520;
    out[2] = field_801114F8[6] * x + field_801114F8[7] * y + field_801114F8[8] * z + field_80111524;
}
