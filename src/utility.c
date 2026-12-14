extern int enemy_reset_words[];

void enemy_state_reset(void)
{
    enemy_reset_words[0] = 1;
    enemy_reset_words[1] = -1;
    enemy_reset_words[2] = 0;
    enemy_reset_words[3] = 0;
}
