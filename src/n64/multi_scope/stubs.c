/* Separate call targets even when the complete body is just a return.
 * No argument consumption is implied by a bare return.
 *
 * The entries that take no argument here and have no comment of their own were
 * found without any caller. config/empty_entries.tsv lists them with the
 * neighbours that enclose them and what PS1 has in the same place. */
int func_800086B4(void) { return 0x4000; }
int func_80008AF8(void) { return 0x4000; }
/* 80003D6C passes 0x10 in the call slot. */
void func_8000B85C(int unused) {}
void func_8000B898(void) {}
void func_800158D4(void) {}
void func_80017F70(int unused) {}
void func_80017F78(int a, int b, int c) {}
int func_8001CA60(void) { return 0; }
int func_8002E0FC(void) { return 0x4000; }
void func_8002E2B8(void) {}
void func_8002EF34(void) {}
void func_8002FE4C(void) {}
void func_8003C1C0(void) {}
void func_8003C1C8(void) {}
void func_8003DA7C(void) {}
void func_8003E0D4(void) {}
void func_800439D0(void) {}
void func_800439D8(void) {}
void func_800439E0(void) {}
void func_800439E8(void) {}
void func_800439F0(void) {}
void func_800439F8(void) {}
void func_80043A00(void) {}
void func_80043A08(void) {}
void func_80043A10(void) {}
void func_80043A18(void) {}
void func_80049CFC(void) {}
void func_80049D04(void) {}
void func_80049D0C(void) {}
void func_8004D1B4(void) {}
void func_80054994(void) {}
void func_80057D24(void) {}
void func_80057D2C(void) {}
void func_80057D34(void) {}
void func_80057D3C(void) {}
void func_80057D44(void) {}
void func_80057D4C(void) {}
void func_80057D54(void) {}
void func_80057D5C(void) {}
/* PS1 has four working routines in these four places. */
void func_80064930(void) {}
void func_80064938(void) {}
void func_80064940(void) {}
void func_80064948(void) {}
/* PS1 has twelve working routines in these twelve places. */
void func_80064A9C(void) {}
/* Argument words set by the paired calls in Fortress and 8006A9C8. */
void func_80064AA4(int id, int value) {}
void func_80064AAC(void) {}
void func_80064AB4(void) {}
void func_80064ABC(int id) {}
void func_80064AC4(void) {}
void func_80064ACC(void) {}
/* All three calls in 80065668 supply an ID and an address word. */
void func_80064AD4(int id, unsigned int value) {}
void func_80064ADC(void) {}
void func_80064AE4(void) {}
void func_80064AEC(void) {}
void func_80064AF4(void) {}
void func_80070734(void) {}
void func_8007073C(void) {}
void func_80070744(void) {}
void func_8007074C(void) {}
void func_80070754(void) {}
void func_8007075C(void) {}
void func_80070764(void) {}
void func_8007076C(void) {}
void func_80070774(void) {}
void func_8007077C(int value) {}
/* 80012E04 supplies these words and addresses even for no-op stubs. */
void func_80070784(int unused) {}
void func_800707A4(void) {}
void func_800707AC(void) {}
void func_800707C4(int a, int b) {}
void func_800707CC(int x, int y, int size) {}
void func_800707D4(void) {}
void func_800707DC(void *info) {}
void func_800707E4(void) {}
void func_800707EC(void *info) {}
void func_800707F4(void) {}
void func_800707FC(void *info, int mode) {}
void func_800762BC(void) {}
void water_trigger_stub(void) {}
void water_802F2428(void) {}
void bridge_trigger_stub(void) {}
void wind_trigger_stub(void) {}
/* No caller found. Water keeps water_store_awards in this position. */
void wind_802F2CAC(void) {}
void fire_trigger_stub(void) {}
