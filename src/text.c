typedef unsigned char byte;
typedef struct { unsigned short width; byte pad[14]; } Glyph;
extern unsigned short width_space;
extern unsigned short width_comma;
extern unsigned short width_dash;
extern unsigned short width_dot;
extern unsigned short width_apostrophe;
extern unsigned short width_question;
extern Glyph glyphs[];

/* High byte of the texture width. Space alone uses an unsigned width
 * and omits the inter-character adjustment. GCC swaps the character
 * and total registers without the explicit binding. */
int text_width(signed char *text, int spacing)
{
    int total = 0;
    int space = width_space >> 8;
    register int c __asm__("$7");
    int i;
    while ((c = *text++)) {
        if (c == ' ') total += space;
        else if (c == ',') total += (signed char)(width_comma >> 8) + spacing;
        else if (c == '-') total += (signed char)(width_dash >> 8) + spacing;
        else if (c == '.') total += (signed char)(width_dot >> 8) + spacing;
        else if (c == 39) total += (signed char)(width_apostrophe >> 8) + spacing;
        else if (c == '?') total += (signed char)(width_question >> 8) + spacing;
        else {
            if (c >= '0' && c <= '9') i = c + 0x3BC;
            else i = c + 0x391;
            total += (signed char)(glyphs[i].width >> 8) + spacing;
        }
    }
    return total;
}
