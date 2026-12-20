extern float field_800A8200, field_800B3D40;

void wess_set_pitch_scale(unsigned int divisor)
{
    field_800A8200 = field_800B3D40 / divisor;
}
