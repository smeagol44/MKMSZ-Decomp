/* Compatibility execution for code that cannot yet use host C (including
 * switches to stacks inside process records). Only the stage's user-mode
 * subset. No translation to executable memory, firmware or OS services. */
#include "context.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

void fail(Stage *s, const char *reason, Word detail)
{
    snprintf(s->error, sizeof(s->error), "step %u PC %08x RA %08x: %s %08x", s->state.step + 1, s->pc,
             s->cpu.r[31], reason, detail);
    context_leave(s, 0);
    abort();
}

static double pair(const Word *f, Word n)
{
    uint64_t bits = ((uint64_t)f[n | 1] << 32) | f[n & ~1u];
    double v;
    memcpy(&v, &bits, 8);
    return v;
}

static void set_pair(Word *f, Word n, double v)
{
    uint64_t bits;
    memcpy(&bits, &v, 8);
    f[n & ~1u] = (Word)bits;
    f[n | 1] = (Word)(bits >> 32);
}

static void fp(Stage *s, Word op)
{
    Registers *c = &s->cpu;
    Word t = op >> 16 & 31, a = op >> 11 & 31, d = op >> 6 & 31;
    float x = real32(c->f[a]), y = real32(c->f[t]);
    switch (op >> 21 & 31) {
    case 0:
        c->r[t] = c->f[a];
        return;
    case 4:
        c->f[a] = c->r[t];
        return;
    case 17: {
        double u = pair(c->f, a), v = pair(c->f, t);
        switch (op & 63) {
        case 0:
            set_pair(c->f, d, u + v);
            return;
        case 1:
            set_pair(c->f, d, u - v);
            return;
        case 2:
            set_pair(c->f, d, u * v);
            return;
        case 3:
            set_pair(c->f, d, u / v);
            return;
        case 6:
            set_pair(c->f, d, u);
            return;
        case 7:
            set_pair(c->f, d, -u);
            return;
        case 13:
            if (u >= -2147483648.0 && u < 2147483648.0) {
                c->f[d] = (Word)(Signed)u;
                return;
            }
            break;
        case 32:
            c->f[d] = bits32((float)u);
            return;
        case 50:
            c->condition = u == v;
            return;
        case 60:
            c->condition = u < v;
            return;
        case 62:
            c->condition = u <= v;
            return;
        }
        break;
    }
    case 20:
        if ((op & 63) == 33) {
            set_pair(c->f, d, (Signed)c->f[a]);
            return;
        }
        if ((op & 63) == 32) {
            c->f[d] = bits32((float)(Signed)c->f[a]);
            return;
        }
        break;
    case 16:
        switch (op & 63) {
        case 0:
            c->f[d] = bits32(x + y);
            return;
        case 1:
            c->f[d] = bits32(x - y);
            return;
        case 2:
            c->f[d] = bits32(x * y);
            return;
        case 3:
            c->f[d] = bits32(x / y);
            return;
        case 4:
            c->f[d] = bits32(sqrtf(x));
            return;
        case 5:
            c->f[d] = bits32(fabsf(x));
            return;
        case 6:
            c->f[d] = c->f[a];
            return;
        case 7:
            c->f[d] = bits32(-x);
            return;
        case 13:
            if (x >= -2147483648.0f && x < 2147483648.0f) {
                c->f[d] = (Word)(Signed)x;
                return;
            }
            break;
        case 33:
            set_pair(c->f, d, x);
            return;
        case 50:
            c->condition = x == y;
            return;
        case 60:
            c->condition = x < y;
            return;
        case 62:
            c->condition = x <= y;
            return;
        }
    }
    fail(s, "unsupported float", op);
}

/* Keep one pending PC. Ordinary branches execute the following instruction.
 * A false branch-likely discards it. No host pointer fits in a guest word. */
Word execute(Stage *s, Word start)
{
    return execute_until(s, start, 0x80000000u + RETURN_PC);
}

/* Like execute, for a call that returns to `stop` in its caller's frame. */
Word execute_until(Stage *s, Word start, Word stop)
{
    Registers *c = &s->cpu;
    Word *r = c->r, pc = start, next = pc + 4;
    const Word frame = r[29];
    const bool host = stop == 0x80000000u + RETURN_PC;
    for (;;) {
        s->pc = pc;
        if (!s->budget--) fail(s, "step budget", pc);
        r[0] = 0;
        Word off = pc - 0x80000000u;
        if (pc == stop && (host || r[29] == frame)) return RETURN_PC;
        if ((off & 3) || off >= RAM_SIZE) fail(s, "instruction address", pc);
        if (off < sizeof(s->hooks) * 4 && s->hooks[off / 4]) {
            if ((off == FRAME || off == 0x142cc) && s->armed) return off;
            if (off == TITLE) return off;
            if (off == SPIN && half_at(s, 0x802ecd44) < 2) return off;
            if (service(s, pc)) {
                pc = r[31];
                next = pc + 4;
                continue;
            }
        }
#ifdef AURORA_WATCH
        aurora_watch(s, pc);
#endif
        Word op = big32(s->ram + off), kind = op >> 26;
        pc = next;
        next += 4;
        if (!op) continue;
        Word rs = op >> 21 & 31, rt = op >> 16 & 31, rd = op >> 11 & 31, sa = op >> 6 & 31;
        Word a = r[rs], b = r[rt], imm = (Word)(int16_t)op, address = a + imm;
        Word mask, shift;
        bool take = false, likely = false;
        switch (kind) {
        case 0:
            switch (op & 63) {
            case 0:
                r[rd] = b << sa;
                break;
            case 2:
                r[rd] = b >> sa;
                break;
            case 3:
                r[rd] = (Word)((Signed)b >> sa);
                break;
            case 4:
                r[rd] = b << (a & 31);
                break;
            case 6:
                r[rd] = b >> (a & 31);
                break;
            case 7:
                r[rd] = (Word)((Signed)b >> (a & 31));
                break;
            case 8:
                next = a;
                break;
            case 9:
                r[rd] = next;
                next = a;
                break;
            case 16:
                r[rd] = c->hi;
                break;
            case 17:
                c->hi = a;
                break;
            case 18:
                r[rd] = c->lo;
                break;
            case 19:
                c->lo = a;
                break;
            case 24:
            case 25: {
                uint64_t product = (op & 1) ? (uint64_t)a * b : (uint64_t)((int64_t)(Signed)a * (Signed)b);
                c->lo = (Word)product;
                c->hi = (Word)(product >> 32);
                break;
            }
            case 26:
                if (!b || (a == 0x80000000u && b == UINT32_MAX)) fail(s, "division", b);
                c->lo = (Word)((Signed)a / (Signed)b);
                c->hi = (Word)((Signed)a % (Signed)b);
                break;
            case 27:
                if (!b) fail(s, "division", b);
                c->lo = a / b;
                c->hi = a % b;
                break;
            case 33:
                r[rd] = a + b;
                break;
            case 35:
                r[rd] = a - b;
                break;
            case 36:
                r[rd] = a & b;
                break;
            case 37:
                r[rd] = a | b;
                break;
            case 38:
                r[rd] = a ^ b;
                break;
            case 39:
                r[rd] = ~(a | b);
                break;
            case 42:
                r[rd] = (Signed)a < (Signed)b;
                break;
            case 43:
                r[rd] = a < b;
                break;
            default:
                fail(s, "unsupported special", op);
            }
            break;
        case 1:
            if (rt & 12) fail(s, "unsupported regimm", op);
            if (rt & 16) r[31] = next;
            likely = !!(rt & 2);
            take = ((Signed)a >= 0) == !!(rt & 1);
            goto branch;
        case 2:
        case 3:
            if (kind == 3) r[31] = next;
            next = (pc & 0xf0000000u) | ((op & 0x3ffffff) << 2);
            break;
        case 4:
        case 20:
            take = a == b;
            goto branch;
        case 5:
        case 21:
            take = a != b;
            goto branch;
        case 6:
        case 22:
            take = (Signed)a <= 0;
            goto branch;
        case 7:
        case 23:
            take = (Signed)a > 0;
            goto branch;
        case 17:
            if (rs != 8) {
                fp(s, op);
                break;
            }
            likely = !!(rt & 2);
            take = c->condition == (rt & 1);
        branch:
            if (take)
                next = pc + (imm << 2);
            else if (likely || kind >= 20) {
                pc = next;
                next += 4;
            }
            break;
        case 9:
            r[rt] = address;
            break;
        case 10:
            r[rt] = (Signed)a < (Signed)imm;
            break;
        case 11:
            r[rt] = a < imm;
            break;
        case 12:
            r[rt] = a & (op & 65535);
            break;
        case 13:
            r[rt] = a | (op & 65535);
            break;
        case 14:
            r[rt] = a ^ (op & 65535);
            break;
        case 15:
            r[rt] = op << 16;
            break;
        case 32:
            r[rt] = (Word)(int8_t)byte_at(s, address);
            break;
        case 33:
            r[rt] = (Word)(int16_t)half_at(s, address);
            break;
        case 34:
            shift = (address & 3) * 8;
            r[rt] = (word_at(s, address & ~3u) << shift) | (b & ~(UINT32_MAX << shift));
            break;
        case 35:
            r[rt] = word_at(s, address);
            break;
        case 36:
            r[rt] = byte_at(s, address);
            break;
        case 37:
            r[rt] = half_at(s, address);
            break;
        case 38:
            shift = (3 - (address & 3)) * 8;
            r[rt] = (word_at(s, address & ~3u) >> shift) | (b & ~(UINT32_MAX >> shift));
            break;
        case 40:
            put8(s, address, b);
            break;
        case 41:
            put16(s, address, b);
            break;
        case 42:
            shift = (address & 3) * 8;
            mask = UINT32_MAX >> shift;
            put32(s, address & ~3u, (word_at(s, address & ~3u) & ~mask) | (b >> shift));
            break;
        case 43:
            put32(s, address, b);
            break;
        case 46:
            shift = (3 - (address & 3)) * 8;
            mask = UINT32_MAX << shift;
            put32(s, address & ~3u, (word_at(s, address & ~3u) & ~mask) | (b << shift));
            break;
        case 49:
            c->f[rt] = word_at(s, address);
            break;
        case 53:
            c->f[rt | 1] = word_at(s, address);
            c->f[rt & ~1u] = word_at(s, address + 4);
            break;
        case 61:
            put32(s, address, c->f[rt | 1]);
            put32(s, address + 4, c->f[rt & ~1u]);
            break;
        case 57:
            put32(s, address, c->f[rt]);
            break;
        default:
            fail(s, "unsupported instruction", op);
        }
    }
}
