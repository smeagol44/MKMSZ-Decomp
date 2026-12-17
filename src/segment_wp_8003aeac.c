extern int *scene_trigger;
extern int field_80111E18;
extern int field_80111E14;
void func_8003AEAC(int index)
{
    field_80111E18 = 1;
    field_80111E14 = scene_trigger[index * 15] << 8;
}
