// Re-encode Mode 2 sectors from one XA subheader and user bytes per sector.
// stdin is the verified source track. stdout is the reconstructed track.
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>

using Byte = uint8_t;
using Sector = std::array<Byte, 2352>;
static Byte forward_gf[256], inverse3[256];
static uint32_t crc[256];

static void tables() {
    for (int i = 0; i < 256; ++i) {
        forward_gf[i] = (i << 1) ^ ((i & 128) ? 0x11d : 0);
        inverse3[i ^ forward_gf[i]] = i;
        uint32_t v = i;
        for (int j = 0; j < 8; ++j)
            v = (v >> 1) ^ ((v & 1) ? 0xd8018001u : 0);
        crc[i] = v;
    }
}

static void parity(Byte *data, int rows, int cols, int step, int stride) {
    Byte *out = data + rows * cols;
    for (int row = 0; row < rows; ++row) {
        int pos = (row / 2) * step + row % 2;
        Byte a = 0, b = 0;
        for (int col = 0; col < cols; ++col) {
            Byte x = data[pos];
            b ^= x;
            a = forward_gf[a ^ x];
            pos = (pos + stride) % (rows * cols);
        }
        out[row] = inverse3[forward_gf[a] ^ b];
        out[row + rows] = out[row] ^ b;
    }
}

static int bcd(int n) { return n / 10 * 16 + n % 10; }

int main(int argc, char **argv) {
    if (argc != 2) return 1;
    FILE *exe = fopen(argv[1], "rb");
    if (!exe) return 2;
    tables();
    Sector raw;
    int differences = 0, form2 = 0;
    for (int lba = 0; lba < 228991; ++lba) {
        if (fread(raw.data(), 1, raw.size(), stdin) != raw.size()) return 3;
        Sector s{};
        std::fill_n(&s[1], 10, 255);
        std::copy_n(&raw[16], 4, &s[16]);
        std::copy_n(&raw[16], 4, &s[20]);
        bool xa = s[18] & 32;
        form2 += xa;
        int end = xa ? 2348 : 2072;
        if (23 <= lba && lba < 424) {
            if (xa || fread(&s[24], 1, 2048, exe) != 2048) return 4;
        } else {
            std::copy_n(&raw[24], end - 24, &s[24]);
        }
        // All Form 2 sectors on this pressing have zero EDC.
        if (!xa) {
            uint32_t edc = 0;
            for (int i = 16; i < end; ++i)
                edc = (edc >> 8) ^ crc[(edc ^ s[i]) & 255];
            for (int i = 0; i < 4; ++i) s[end+i] = edc >> (i*8);
            parity(&s[12], 86, 24, 2, 86);
            parity(&s[12], 52, 43, 86, 88);
        }
        int frame = lba + 150;
        s[12] = bcd(frame / 4500);
        s[13] = bcd(frame / 75 % 60);
        s[14] = bcd(frame % 75);
        s[15] = 2;
        if (s != raw && ++differences <= 5)
            fprintf(stderr, "LBA %d first difference %td\n", lba,
                    std::mismatch(s.begin(), s.end(), raw.begin()).first - s.begin());
        if (fwrite(s.data(), 1, s.size(), stdout) != s.size()) return 5;
    }
    fprintf(stderr, "Form 2 %d, differing sectors %d\n", form2, differences);
    return differences || fgetc(exe) != EOF || fgetc(stdin) != EOF || fflush(stdout);
}
