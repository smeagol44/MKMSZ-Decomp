// Low-level reference for one N64 graphics task.
//
// The game's own boot and F3DLX.Rej microcode run on the cxd4 RSP
// interpreter (CC0). The RDP commands it produces go to paraLLEl-RDP (MIT),
// a Vulkan compute RDP that its author tests for bit-exact agreement with
// the Angrylion reference. Nothing here interprets the display list in
// software: the microcode does that, exactly as on the console's RSP.
//
//   lle_task rdram.bin task.txt out_dir
//
// Writes out_dir/lle_fb.rgba5551 (320x240 color image as console bytes) and
// prints the number of RDP commands and the RSP status.
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "context.hpp"
#include "device.hpp"
#include "rdp_device.hpp"

extern "C" {
#include "rsp.h"
extern int MF_SP_STATUS_TIMEOUT;  // cxd4: SP_STATUS reads before it assumes a CPU wait
}

namespace {
constexpr size_t RDRAM_SIZE = 8u << 20;
uint8_t *rdram;
// cxd4 addresses SP memory as one 8 KiB block: DMEM, then IMEM, as on the bus.
alignas(64) uint8_t sp_mem[0x2000];
uint8_t *const dmem = sp_mem;
uint8_t *const imem = sp_mem + 0x1000;
uint32_t mi_intr, sp_mem_addr, sp_dram_addr, sp_rd_len, sp_wr_len, sp_status, sp_dma_full,
    sp_dma_busy, sp_pc, sp_semaphore, dpc_start, dpc_end, dpc_current, dpc_status, dpc_clock,
    dpc_bufbusy, dpc_pipebusy, dpc_tmem;
RDP::CommandProcessor *processor;
unsigned commands, fullsyncs;
std::vector<uint32_t> pending;

uint32_t read_word(uint32_t address, bool xbus) {
    return xbus ? *reinterpret_cast<uint32_t *>(dmem + (address & 0xFFC))
                : *reinterpret_cast<uint32_t *>(rdram + (address & 0x7FFFFC));
}

// Command lengths in 64-bit units, indexed by the six-bit RDP opcode.
unsigned command_length(uint32_t op) {
    static const unsigned tri[8] = { 4, 6, 12, 14, 12, 14, 20, 22 };
    if (op >= 0x08 && op <= 0x0F) return tri[op - 0x08];
    if (op == 0x24 || op == 0x25) return 2;
    return 1;
}

unsigned interrupts;
void check_interrupts() { interrupts++; }

void process_rdp_list() {
    const bool xbus = dpc_status & 1;
    uint32_t cur = dpc_current ? dpc_current : dpc_start;
    while (cur < dpc_end) {
        pending.push_back(read_word(cur, xbus));
        pending.push_back(read_word(cur + 4, xbus));
        cur += 8;
        while (!pending.empty()) {
            const uint32_t op = (pending[0] >> 24) & 0x3F;
            const unsigned words = command_length(op) * 2;
            if (pending.size() < words) break;
            processor->enqueue_command(words, pending.data());
            commands++;
            if (op == 0x29) fullsyncs++;
            pending.erase(pending.begin(), pending.begin() + words);
        }
    }
    dpc_current = dpc_end;
    dpc_start = dpc_end;
}

std::vector<uint32_t> read_task(const char *path) {
    std::vector<uint32_t> words;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) words.push_back(std::stoul(line, nullptr, 16));
    return words;
}
}  // namespace

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: %s rdram.bin task.txt out_dir\n", argv[0]);
        return 2;
    }
    rdram = static_cast<uint8_t *>(aligned_alloc(1 << 16, RDRAM_SIZE));
    memset(rdram, 0, RDRAM_SIZE);
    FILE *f = fopen(argv[1], "rb");
    if (!f || fread(rdram, 1, 0x400000, f) != 0x400000) { fprintf(stderr, "bad rdram\n"); return 2; }
    fclose(f);
    std::vector<uint32_t> task = read_task(argv[2]);
    if (task.size() != 16) { fprintf(stderr, "bad task\n"); return 2; }

    if (!Vulkan::Context::init_loader(nullptr)) { fprintf(stderr, "no Vulkan loader\n"); return 3; }
    Vulkan::Context context;
    if (!context.init_instance_and_device(nullptr, 0, nullptr, 0)) { fprintf(stderr, "no device\n"); return 3; }
    Vulkan::Device device;
    device.set_context(context);
    RDP::CommandProcessor rdp(device, rdram, 0, RDRAM_SIZE, RDRAM_SIZE / 2, 0);
    if (!rdp.device_is_supported()) { fprintf(stderr, "paraLLEl-RDP unsupported\n"); return 3; }
    processor = &rdp;

    // What osSpTaskLoad does: physical task pointers into DMEM 0xFC0, the
    // boot microcode DMA'd to IMEM, PC at the start of IMEM.
    for (int i : { 2, 4, 6, 8, 10, 12, 14 })
        if (task[i]) task[i] &= 0x1FFFFFFF;
    task[11] &= 0x1FFFFFFF;  // output_buff_size is a pointer for this task type
    for (int i = 0; i < 16; i++) *reinterpret_cast<uint32_t *>(dmem + 0xFC0 + 4 * i) = task[i];
    memcpy(imem, rdram + task[2], (task[3] + 7) & ~7u);
    sp_status = 0;  // running, not halted
    sp_pc = 0;

    RSP_INFO info{};
    info.MemorySwapped = 1;
    info.RDRAM = rdram;
    info.DMEM = dmem;
    info.IMEM = imem;
    info.MI_INTR_REG = &mi_intr;
    info.SP_MEM_ADDR_REG = &sp_mem_addr;
    info.SP_DRAM_ADDR_REG = &sp_dram_addr;
    info.SP_RD_LEN_REG = &sp_rd_len;
    info.SP_WR_LEN_REG = &sp_wr_len;
    info.SP_STATUS_REG = &sp_status;
    info.SP_DMA_FULL_REG = &sp_dma_full;
    info.SP_DMA_BUSY_REG = &sp_dma_busy;
    info.SP_PC_REG = &sp_pc;
    info.SP_SEMAPHORE_REG = &sp_semaphore;
    info.DPC_START_REG = &dpc_start;
    info.DPC_END_REG = &dpc_end;
    info.DPC_CURRENT_REG = &dpc_current;
    info.DPC_STATUS_REG = &dpc_status;
    info.DPC_CLOCK_REG = &dpc_clock;
    info.DPC_BUFBUSY_REG = &dpc_bufbusy;
    info.DPC_PIPEBUSY_REG = &dpc_pipebusy;
    info.DPC_TMEM_REG = &dpc_tmem;
    info.CheckInterrupts = check_interrupts;
    info.ProcessRdpList = process_rdp_list;
    unsigned cycles = 0;
    InitiateRSP(info, &cycles);
    // InitiateRSP models power-on: halted, random DP pointers. Start as
    // osSpTaskStartGo leaves it: running, DP buffer pointers at zero.
    sp_status = 0;
    sp_pc = 0;
    dpc_start = dpc_end = dpc_current = 0;
    // The microcode polls SP_STATUS for a yield request on every command;
    // do not let the interpreter take repeated reads for a stalled CPU.
    MF_SP_STATUS_TIMEOUT = 0x7FFFFFFF;

    auto t0 = std::chrono::steady_clock::now();
    DoRspCycles(0x7FFFFFFF);
    rdp.wait_for_timeline(rdp.signal_timeline());
    auto t1 = std::chrono::steady_clock::now();

    printf("sp_status %08X broke %d pc %03X dpc %08X..%08X cur %08X st %08X\n", sp_status, (sp_status >> 1) & 1, sp_pc, dpc_start, dpc_end, dpc_current, dpc_status);
    if (getenv("LLE_DEBUG")) {
        printf("mi %08X sem %08X interrupts %u\n", mi_intr, sp_semaphore, interrupts);
        for (int i = 0; i < 0x1000; i += 4) { uint32_t w = *reinterpret_cast<uint32_t *>(dmem + i); if (i < 0x40 || (i >= 0x2B0 && i < 0x2C0) || i >= 0xFC0) printf("dmem %03X %08X\n", i, w); }
        for (int i = 0; i < 0x20; i += 4) printf("imem %03X %08X\n", i, *reinterpret_cast<uint32_t *>(imem + i));
    }
    printf("rdp_commands %u fullsync %u\n", commands, fullsyncs);
    printf("halted %d pending_words %zu\n", sp_status & 1, pending.size());
    printf("task_ms %.3f\n", std::chrono::duration<double, std::milli>(t1 - t0).count());
    // A reference only counts if the task ended the way the microcode ends it:
    // halted on a break, one full sync done and no partial RDP command left.
    const bool complete = (sp_status & 3) == 3 && fullsyncs >= 1 && pending.empty();
    if (!complete) {
        fprintf(stderr, "incomplete reference: no framebuffer written\n");
        return 4;
    }
    std::ofstream fb(std::string(argv[3]) + "/lle_fb.rgba5551", std::ios::binary);
    for (uint32_t i = 0; i < 320 * 240 * 2; i++) fb.put(char(rdram[(0x300000 + i) ^ 3]));
    return 0;
}
