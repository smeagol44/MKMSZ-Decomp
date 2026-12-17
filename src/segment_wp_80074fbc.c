extern short field_800A63FC[];
extern int field_8011200C;
extern int field_802C1BA4;
extern unsigned int stage_id;
int func_80074FBC(int n)
{
    int count = 0;
    int thresh = 16;
    int sum = 0;
    int k, i, v, step, div;
    if (stage_id < 10 && field_800A63FC[stage_id] < field_8011200C) {
        n = field_8011200C = field_800A63FC[stage_id];
    }
    k = 0;
    div = 5;
    do {
        step = 0xF0 + k * 0x410;
        if (step < n) {
            sum += (0xF000 + k * 0x41000) / div;
            n -= step;
        } else {
            sum += (n << 8) / div;
            n = 0;
        }
        k++;
        div += 13;
    } while (n > 0);
    field_802C1BA4 = sum >> 8;
    div = 0;
    v = sum >> 8;
    for (; div < 9; div++, thresh += 32) {
        if (thresh >= v) break;
        count++;
    }
    return count;
}
