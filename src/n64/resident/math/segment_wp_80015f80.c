extern int random_word(void);

int random_uniform(unsigned int n)
{
    if (n == 0)
        return 0;
    return (unsigned int)random_word() % n + 1;
}
