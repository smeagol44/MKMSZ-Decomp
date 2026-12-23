extern int enemy_reset_words[];

void enemy_state_reset(void)
{
    enemy_reset_words[0] = 1;
    enemy_reset_words[1] = -1;
    enemy_reset_words[2] = 0;
    enemy_reset_words[3] = 0;
}

extern int debug_discard_text(unsigned char *);

int func_80003138(unsigned char *message)
{
    return debug_discard_text(message);
}

/* Empty in this revision. The context switch still calls both sites. */
void func_800008D4(void) {}
void func_800008DC(void) {}
