char *string_find_char(const char *text, int wanted)
{
    const char match = wanted;
    while (*text != match) {
        if (!*text)
            return 0;
        ++text;
    }
    return (char *)text;
}
