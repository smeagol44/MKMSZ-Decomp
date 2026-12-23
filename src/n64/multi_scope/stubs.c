/* Separate call targets even when the complete body is just a return.
 * No argument consumption is implied by a bare return. */
int func_800086B4(void) { return 0x4000; }
int func_80008AF8(void) { return 0x4000; }
/* 80003D6C passes 0x10 in the call slot. */
void func_8000B85C(int unused) {}
void func_8000B898(void) {}
void func_80017F70(int unused) {}
void func_80017F78(int a, int b, int c) {}
int func_8001CA60(void) { return 0; }
void func_800439D8(void) {}
void func_800439E0(void) {}
void func_80043A10(void) {}
void func_80054994(void) {}
void func_80064930(void) {}
/* Argument words set by the paired calls in Fortress and 8006A9C8. */
void func_80064AA4(int id, int value) {}
void func_80064ABC(int id) {}
void func_80064AC4(void) {}
/* All three calls in 80065668 supply an ID and an address word. */
void func_80064AD4(int id, unsigned int value) {}
void func_80064AF4(void) {}
void func_8007077C(int value) {}
/* 80012E04 supplies these words and addresses even for no-op stubs. */
void func_80070784(int unused) {}
void func_800707C4(int a, int b) {}
void func_800707CC(int x, int y, int size) {}
void func_800707DC(void *info) {}
void func_800707EC(void *info) {}
void func_800707FC(void *info, int mode) {}
void func_800762BC(void) {}
void water_trigger_stub(void) {}
void water_802F2428(void) {}
void bridge_trigger_stub(void) {}
void wind_trigger_stub(void) {}
/* No caller found. Water keeps water_store_awards in this position. */
void wind_802F2CAC(void) {}
void fire_trigger_stub(void) {}
