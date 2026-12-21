/* Resident signed division helper, two o32 register pairs. */
extern long long func_800980A0(long long numerator, long long denominator);

int vector_length_estimate(int square)
{
    long long estimate = 1;
    /* The initial subtraction is a word operation before sign extension. */
    long long error = (int)(1u - square);
    int i;

    for (i = 0; i < 16; i++) {
        estimate -= func_800980A0(error, 2 * estimate);
        error = estimate * estimate - square;
    }
    return estimate;
}
