// Headless mGBA 0.10 end-to-end harness: plays a scenario script on the real ROM
// and writes the requested PNG shots. Usage: mgba_e2e ROM SCRIPT OUTDIR
#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

// flags.h records how the packaged libmgba was built (struct layouts, color_t).
#if __has_include(<mgba/flags.h>)
#include <mgba/flags.h>
#endif
#include <mgba/core/core.h>
#include <mgba/core/log.h>

#include "scenario_runner.h"

namespace {

constexpr unsigned WIDTH = 240;
constexpr unsigned HEIGHT = 160;
constexpr int MAX_LOG_LINES = 50;

int log_lines = 0;

void log_errors(struct mLogger*, int category, enum mLogLevel level, const char* format, va_list args) {
    if (!(level & (mLOG_FATAL | mLOG_ERROR)) || log_lines >= MAX_LOG_LINES) return;
    ++log_lines;
    std::fprintf(stderr, "mgba: %s: ", mLogCategoryName(category));
    std::vfprintf(stderr, format, args);
    std::fputc('\n', stderr);
}

struct mLogger quiet_logger = {log_errors, nullptr};

#ifdef COLOR_16_BIT
uint8_t expand(unsigned value, int bits) {
    return static_cast<uint8_t>(value << (8 - bits) | value >> (2 * bits - 8));
}
#endif

// Mirrors mColorFrom555 (mgba/core/interface.h), which every renderer uses for output.
void to_rgb24(const std::vector<color_t>& pixels, std::vector<uint8_t>& rgb) {
    for (size_t index = 0; index < pixels.size(); ++index) {
        uint32_t color = pixels[index];
        uint8_t* out = &rgb[index * 3];
#ifndef COLOR_16_BIT
        // 32-bit color: red in the low byte, channels already expanded to 8 bits.
        out[0] = color & 0xFF;
        out[1] = color >> 8 & 0xFF;
        out[2] = color >> 16 & 0xFF;
#elif defined(COLOR_5_6_5)
        out[0] = expand(color >> 11 & 31, 5);
        out[1] = expand(color >> 5 & 63, 6);
        out[2] = expand(color & 31, 5);
#else
        out[0] = expand(color & 31, 5);
        out[1] = expand(color >> 5 & 31, 5);
        out[2] = expand(color >> 10 & 31, 5);
#endif
    }
}

// SRAM is detected on the game's first access; until then the clone is empty
// and the runner keeps its erased (0xFF) bytes.
size_t read_sram(struct mCore* core, uint8_t* data, int size) {
    void* sram = nullptr;
    size_t length = core->savedataClone(core, &sram);
    if (sram) {
        std::memcpy(data, sram, std::min(length, static_cast<size_t>(size)));
        std::free(sram);
    }
    return length;
}

void destroy(struct mCore* core) {
    mCoreConfigDeinit(&core->config);
    core->deinit(core);
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 4) {
        std::fprintf(stderr, "usage: %s ROM SCRIPT OUTDIR\n", argv[0]);
        return 2;
    }
    mLogSetDefaultLogger(&quiet_logger);

    picross::scenario::Runner runner;
    if (!runner.load(argv[2]) || !runner.set_output_dir(argv[3])) return 2;

    struct mCore* core = mCoreFind(argv[1]);
    if (!core || !core->init(core)) {
        std::fprintf(stderr, "mgba_e2e: no mGBA core can run %s\n", argv[1]);
        return 2;
    }
    mCoreInitConfig(core, nullptr);

    unsigned width = 0;
    unsigned height = 0;
    core->desiredVideoDimensions(core, &width, &height);
    if (width != WIDTH || height != HEIGHT) {
        std::fprintf(stderr, "mgba_e2e: unexpected %ux%u screen (not a GBA core)\n", width, height);
        destroy(core);
        return 2;
    }
    std::vector<color_t> pixels(static_cast<size_t>(width) * height);
    std::vector<uint8_t> rgb(pixels.size() * 3, 0);
    core->setVideoBuffer(core, pixels.data(), width);
    if (!mCoreLoadFile(core, argv[1])) {
        std::fprintf(stderr, "mgba_e2e: cannot load %s\n", argv[1]);
        destroy(core);
        return 2;
    }
    core->reset(core);

    const bool trace = std::getenv("MGBA_E2E_TRACE") != nullptr;
    uint32_t last_hash = 0;
    picross::scenario::SramReader reader = [core](uint8_t* data, int size) { read_sram(core, data, size); };
    while (true) {
        uint16_t keys = runner.begin_frame(reader);
        if (runner.done()) break;
        core->setKeys(core, keys);
        core->runFrame(core);
        if (trace) {
            // Logs every visible screen change, to spot frames where the game lags behind input.
            uint32_t hash = 2166136261u;
            for (color_t pixel : pixels) hash = (hash ^ static_cast<uint32_t>(pixel)) * 16777619u;
            if (hash != last_hash) std::fprintf(stderr, "trace: frame %ld keys %03x screen %08x\n", runner.frames(),
                                                keys, hash);
            last_hash = hash;
        }
        if (runner.wants_frame()) to_rgb24(pixels, rgb);
        runner.end_frame(rgb.data(), static_cast<int>(width), static_cast<int>(height));
    }

    std::vector<uint8_t> scratch(1);
    size_t sram_size = read_sram(core, scratch.data(), 1);
    std::fprintf(stderr, "mgba_e2e: %ld frames, %d shots, %d failures, %zu bytes of savedata\n", runner.frames(),
                 runner.shots(), runner.failures(), sram_size);
    destroy(core);
    return runner.failures() == 0 ? 0 : 1;
}
