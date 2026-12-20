/* Only the low byte of the first word is forwarded. Size is the fifth
 * argument on the O32 stack. No stock decoder target is assumed. */
typedef int (*AudioDecode)(unsigned char, void *, unsigned, void *, unsigned);
extern AudioDecode field_800BA594;
extern int wess_decode_block(unsigned char, void *, unsigned, void *, unsigned);
