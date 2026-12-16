extern int *scene_trigger;
extern short field_800C2450;
extern int field_80111E18;
extern int field_80111E10;
extern int field_80111E14;
void func_8003AE20(int index)
{
    field_800C2450 = 1;
    field_80111E18 = 1;
    field_80111E10 = field_80111E14 = scene_trigger[index * 15] << 8;
}
