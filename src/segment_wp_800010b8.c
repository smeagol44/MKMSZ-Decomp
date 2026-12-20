extern int D_80000300;
extern int D_80111FC4;
extern int D_8010BD08;
extern int D_80111F00;
extern int field_800C1140;
extern int D_800A8270;
extern int D_800A826C;
extern int D_800A8B30;
extern int D_800A8B2C;
extern int D_800A86D0;
extern int D_800A86CC;
extern int D_800A86DC;
extern int D_800A86E0;
extern int field_8009A9D0;
extern int field_800A0318;
extern int D_802E7D98;
extern short scheduler_mode;
extern void func_8008B120(int);
extern void func_8007F548(void);
extern void pad_cancel_pulses(void);

void display_handle_pre_nmi(void)
{
    if (D_80000300 == 1) {
        D_800A8270 = D_80111FC4;
        D_800A826C = D_8010BD08;
    } else if (D_80000300 == 2) {
        D_800A8B30 = D_80111FC4;
        D_800A8B2C = D_8010BD08;
    } else {
        D_800A86D0 = D_80111FC4;
        D_800A86CC = D_8010BD08;
        D_800A86DC = D_80111F00;
        D_800A86E0 = field_800C1140;
    }
    field_8009A9D0 = 0;
    func_8008B120(1);
    scheduler_mode = 3;
    D_802E7D98 = 1;
    func_8007F548();
    pad_cancel_pulses();
    pad_cancel_pulses();
    field_800A0318 = 0;
}
