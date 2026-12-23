typedef struct {
    byte pad[0x44];
    int strike17, strike18;
    int strike19;
    byte pad50[4];
    int strike21;
    byte pad58[8];
    int strike24;
} ActionView;
extern ActionView *strike_lists_by_kind[];
