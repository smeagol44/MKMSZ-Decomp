int password_step_letter(char *s, int i, int d)
{
    int c = s[i] + d;

    if (c < 'B')
        return 'Z';
    if (c > 'Z')
        return 'B';
    switch (c) {
    case 'E':
    case 'I':
    case 'O':
    case 'U':
        s[i] += d;
        break;
    }
    return s[i] + d;
}
