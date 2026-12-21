/* Private Mupen64Plus-Next instrumentation for trace_selector.py.
 * Included in r4300_core.c. The cached interpreter advances the guest PC
 * by four before the memory helper, even for an instruction in a delay slot.
 * Observe aligned physical words after translation, including byte masks. */
#include <stdio.h>

#define AZ_POOL 0xeed80u
#define AZ_SIZE 0x720u
#define AZ_END (AZ_POOL + 65 * AZ_SIZE)
#define AZ_FIRST 0x9f988u
#define AZ_LAST 0x9fa7cu
#define AZ_PLAYER 0x2c1ac0u
#define AZ_OTHER 0x2ecd90u
#define AZ_MAP_A 0x2e7dfcu
#define AZ_MAP_B 0x291c08u

static int az_started;
static unsigned az_max_depth, az_stack;

static inline unsigned az_ram(struct r4300_core *cpu, unsigned addr)
{
    return *mem_base_u32(cpu->mem->base, addr);
}

static int az_overlap(unsigned lo, unsigned hi)
{
    return (lo < AZ_END && hi > AZ_POOL) || (lo < AZ_LAST && hi > AZ_FIRST)
        || (lo < AZ_MAP_A + 4 && hi > AZ_MAP_A) || (lo < AZ_MAP_B + 4 && hi > AZ_MAP_B);
}

/* Record destination ranges for core PI, SI and SP RDRAM transfers. */
void az_dma(unsigned source, unsigned addr, unsigned n)
{
    unsigned lo = addr & 0x7fffff;
    unsigned hi = lo + n;
    if (!az_started) return;
    if (az_overlap(lo, hi) || (hi > 0x800000 && az_overlap(0, hi - 0x800000)))
        fprintf(stderr, "az dma %x %x %x\n", source, lo, n);
    else
        fprintf(stderr, "az transfer %x\n", source);
}

static inline void az_store(struct r4300_core *cpu, unsigned addr, unsigned mask)
{
    if (!az_started) {
        if (addr != 0x2c1a84 || *r4300_pc(cpu) != 0x800282ac) return;
        az_started = 1;
        fprintf(stderr, "az init %x %x %x\n", cpu->emumode,
                az_ram(cpu, AZ_MAP_A), az_ram(cpu, AZ_MAP_B));
    }
    if (addr >= AZ_POOL && addr < AZ_END) {
        unsigned off = (addr - AZ_POOL) % AZ_SIZE;
        /* The global current pointer can move while the old stack is
         * still in use. Identify the stack by its last context restore. */
        unsigned cur = az_stack;
        unsigned sp = (unsigned)r4300_regs(cpu)[29] - 0x80000000;
        if (cur >= AZ_POOL && cur < AZ_END && sp >= AZ_POOL && sp <= cur + 0x628) {
            unsigned depth = cur + 0x628 - sp;
            if (depth > az_max_depth) {
                az_max_depth = depth;
                fprintf(stderr, "az depth %x %x %x\n", depth, cur, *r4300_pc(cpu) - 4);
            }
        }
        if (off == 0x6a8 && (mask & 65535) && (az_ram(cpu, addr) & 65535) == 0x502 &&
            addr - off + 0x80000000u == az_ram(cpu, AZ_PLAYER))
            fprintf(stderr, "az action502 %x %x\n", addr - off,
                    az_ram(cpu, addr - off + 0x654) >> 16);
        if (off == 8) {
            if (az_ram(cpu, addr) != 0x80028f3c) return;
        } else if (off != 0x6dc || !(mask >> 16)) return;
    } else if ((addr < AZ_FIRST || addr >= AZ_LAST) && addr != AZ_PLAYER && addr != AZ_OTHER
               && addr != AZ_MAP_A && addr != AZ_MAP_B) return;
    fprintf(stderr, "az w %x %x %x %x %x %x\n", *r4300_pc(cpu) - 4, addr, mask,
            az_ram(cpu, addr), az_ram(cpu, 0x9a910), (unsigned)r4300_regs(cpu)[31]);
}

static inline void az_read(struct r4300_core *cpu, unsigned addr, unsigned value)
{
    if (!az_started) return;
    unsigned pc = *r4300_pc(cpu) - 4;
    if (pc == 0x8007cab4 || pc == 0x8007cb40 || pc == 0x8007cb9c) {
        az_stack = addr - 12;
        if (az_stack >= AZ_POOL && az_stack < AZ_END &&
            ((az_stack - AZ_POOL) % AZ_SIZE || value < 0x80000000u + az_stack ||
             value > 0x80000628u + az_stack))
            fprintf(stderr, "az invalid_stack %x %x\n", az_stack, value);
    } else if (pc == 0x80015728) {
        int64_t *regs = r4300_regs(cpu);
        unsigned src = (unsigned)regs[2];
        unsigned request = src & 2 ? value & 65535 : value >> 16;
        fprintf(stderr, "az map %x %x %x %x %x %x\n", (unsigned)regs[19] & 65535,
                (unsigned)regs[18] & 65535, src, (unsigned)regs[17], addr, request);
    } else if (pc == 0x80028f7c) {
        fprintf(stderr, "az entry %x %x %x %x\n", addr, value >> 16,
                (unsigned)r4300_regs(cpu)[2],
                addr >= AZ_POOL && addr < AZ_END ? az_ram(cpu, addr - 0x2c) >> 16 : ~0u);
    } else if (pc == 0x80028fa0) {
        fprintf(stderr, "az slot %x %x\n", addr, value);
    }
}
