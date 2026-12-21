void path_weight_columns_q13(int *powers, int basis[4][4], int *out)
{
    int i, j;
    for (i = 0; i < 4; i++) {
        int sum = 0;
        for (j = 0; j < 4; j++) {
            sum += (powers[j] * basis[j][i]) >> 13;
        }
        out[i] = sum;
    }
}
