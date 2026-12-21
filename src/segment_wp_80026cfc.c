void path_dot_q13(int *weights, int *samples, int *out)
{
    int sum = 0;
    int i;
    for (i = 0; i < 4; i++) {
        sum += (*weights++ * *samples++) >> 13;
    }
    *out = sum;
}
