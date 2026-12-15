void func_80026CFC(int *a, int *b, int *out)
{
    int sum = 0;
    int i;
    for (i = 0; i < 4; i++) {
        sum += (*a++ * *b++) >> 13;
    }
    *out = sum;
}
