// Headless libretro companion to trace_stage_lifetime.py. Use a fresh process
// and temporary directory per boot. No states or RDRAM files are persisted.
#include <libretro.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>
#include <unistd.h>

static std::map<std::string, std::string> options{
    {"mupen64plus-rdp-plugin", "angrylion"},
    {"mupen64plus-rsp-plugin", "parallel"},
    {"mupen64plus-angrylion-multithread", "2"}
};

static void discard_log(enum retro_log_level, const char *, ...) {}

static bool environment(unsigned command, void *data)
{
    switch (command) {
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        static_cast<retro_log_callback *>(data)->log = discard_log;
        return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
        *static_cast<bool *>(data) = true;
        return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
        *static_cast<const char **>(data) = ".";
        return true;
    case RETRO_ENVIRONMENT_SET_VARIABLES:
        for (auto *v = static_cast<retro_variable *>(data); v->key; ++v) {
            std::string spec = v->value;
            auto i = spec.find("; ");
            if (i != std::string::npos)
                options.emplace(v->key, spec.substr(i + 2, spec.find('|') - (i + 2)));
        }
        return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        auto *v = static_cast<retro_variable *>(data);
        auto it = options.find(v->key);
        v->value = it == options.end() ? nullptr : it->second.c_str();
        return v->value != nullptr;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        *static_cast<bool *>(data) = false;
        return true;
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
    case RETRO_ENVIRONMENT_SET_GEOMETRY:
        return true;
    default:
        return false;
    }
}

static unsigned buttons;
static int16_t input(unsigned port, unsigned device, unsigned index, unsigned id)
{
    if (port) return 0;
    if (device == RETRO_DEVICE_ANALOG && index == RETRO_DEVICE_INDEX_ANALOG_RIGHT &&
        id == RETRO_DEVICE_ID_ANALOG_X)
        return (buttons & 0x10000) ? -32767 : (buttons & 0x20000) ? 32767 : 0;
    if (device == RETRO_DEVICE_ANALOG && index == RETRO_DEVICE_INDEX_ANALOG_RIGHT &&
        id == RETRO_DEVICE_ID_ANALOG_Y && (buttons & 0x40000)) return 32767;
    if (device != RETRO_DEVICE_JOYPAD) return 0;
    if (id == RETRO_DEVICE_ID_JOYPAD_MASK) return static_cast<int16_t>(buttons);
    return id < 16 ? (buttons >> id) & 1 : 0;
}

int main(int argc, char **argv)
{
    if (argc != 4) return 1;
    FILE *out = fdopen(std::atoi(argv[2]), "wb");
    bool synthetic = !std::strcmp(argv[3], "synthetic");
    std::ifstream file(argv[1], std::ios::binary);
    if (!out || !file) return 2;
    std::vector<char> rom((std::istreambuf_iterator<char>(file)), {});
    retro_set_environment(environment);
    retro_set_video_refresh([](const void *, unsigned, unsigned, size_t) {});
    retro_set_audio_sample([](int16_t, int16_t) {});
    retro_set_audio_sample_batch([](const int16_t *, size_t n) { return n; });
    retro_set_input_poll([]() {});
    retro_set_input_state(input);
    retro_init();
    retro_game_info game{argv[1], rom.data(), rom.size(), nullptr};
    if (!retro_load_game(&game)) return 3;
    for (unsigned p = 0; p < 4; ++p)
        retro_set_controller_port_device(p, p ? RETRO_DEVICE_NONE : RETRO_DEVICE_JOYPAD);

    unsigned frames, sample;
    while (std::scanf("%u %u %u", &frames, &buttons, &sample) == 3) {
        for (unsigned i = 0; i < frames; ++i) retro_run();
        if (!sample) continue;
        auto *ram = static_cast<uint32_t *>(retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM));
        if (!ram || retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM) < 0x400000) return 4;
        if (std::fwrite(ram, 1, 0x400000, out) != 0x400000 || std::fflush(out)) return 5;
        if (sample == 2) {
            // Optional counterfactual, once, AFTER reporting ordinary inventory.
            // Recreate only the scheduler and pending Start release seen in
            // the late-callback probe. No changes to ROM, CPU code or links.
            if (!synthetic || ram[0x2ECE18/4] >> 16 != 0x16 ||
                ram[0x2ECE2C/4] >> 16 || ram[0xC11D4/4] != 0x800C1310 ||
                (ram[0xBF2EC/4] & 0xffff) != 0x100 || !ram[0x2C0F98/4])
                return 6;
            ram[0x2ECE2C/4] |= 0x10000;
            ram[0xC1310/4] = (11 << 16) | (ram[0xC1310/4] & 0xffff);
            ram[0xC11D4/4] += 2;
            synthetic = false;
        }
    }
    retro_unload_game();
    retro_deinit();
    return synthetic ? 7 : 0;
}
