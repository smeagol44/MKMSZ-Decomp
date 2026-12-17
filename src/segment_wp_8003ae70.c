extern int *scene_trigger;
extern int field_80111E18;
extern int field_80111E10;
void func_8003AE70(int index)
{
    field_80111E18 = 1;
    field_80111E10 = scene_trigger[index * 15] << 8;
}
