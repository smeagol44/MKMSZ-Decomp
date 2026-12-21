extern const double field_800B3FC8, field_800B3FD0, field_800B3FD8;

/* Finite inputs. The ramp uses the same normalization on a positive ratio. */
double synth_split_exponent(double value, int *exponent)
{
    double magnitude;
    *exponent = 0;
    if (value == 0)
        return value;
    magnitude = value > 0 ? value : -value;
    while (magnitude >= field_800B3FC8) {
        magnitude *= field_800B3FD0;
        (*exponent)++;
    }
    while (magnitude < field_800B3FD8) {
        magnitude += magnitude;
        (*exponent)--;
    }
    return value > 0 ? magnitude : -magnitude;
}
