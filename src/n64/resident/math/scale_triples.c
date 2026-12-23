/* Scale unsigned byte triples in place. Use the low product word as a
 * signed dividend, rounding towards zero before truncation to a byte. */
#define SCALE(i) (bytes[i] = (int)(bytes[i] * (unsigned)factor) / 128)
#define TRIPLE(i) { SCALE(i); SCALE((i) + 1); SCALE((i) + 2); }

void scale_single_byte_triple(unsigned char *bytes, int factor)
{
    TRIPLE(4);
}

void palette_scale_triples_12(unsigned char *bytes, int factor)
{
    TRIPLE(4);
    TRIPLE(16);
    TRIPLE(28);
    TRIPLE(40);
}

void palette_scale_triples_8(unsigned char *bytes, int factor)
{
    TRIPLE(4);
    TRIPLE(12);
    TRIPLE(20);
    TRIPLE(28);
}
