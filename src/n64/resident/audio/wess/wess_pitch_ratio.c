extern float field_800A8200;
extern const float field_800B3D44, field_800B3D48;

float wess_pitch_ratio(int cents)
{
    float ratio = 1.0f;
    float step;

    if (cents >= 0) {
        step = field_800B3D44;
    } else {
        step = field_800B3D48;
        cents = 0u - (unsigned)cents;
    }

    while (cents) {
        if (cents & 1) ratio *= step;
        step *= step;
        cents >>= 1;
    }
    ratio *= field_800A8200;
    return ratio;
}
