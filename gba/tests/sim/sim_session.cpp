// Simulator session: configuration, scenario stepping, compositing, budgets.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

#include "scenario_runner.h"
#include "sim_state.h"

namespace picross::sim {
namespace {

// Mode 3 leaves the upper half of the sprite VRAM: 512 4bpp tiles.
constexpr int MAX_SPRITES = 128;
constexpr int MAX_SPRITE_TILES = 512;
constexpr int MAX_SPRITE_PALETTES = 16;
constexpr int TEXT_SPRITE_TILES = 4; // 32x8, 4bpp
constexpr int BANNER_SPRITES = Banner::FRAMES;
constexpr int BANNER_TILES = Banner::FRAMES * 64; // 64x64, 4bpp
constexpr long MAX_REPORTED_ERRORS = 10;

struct Session {
    scenario::Runner runner;
    std::string sram_path;
    std::vector<uint8_t> rgb = std::vector<uint8_t>(WIDTH * HEIGHT * 3, 0);
    int peak_sprites = 0;
    int peak_tiles = 0;
    int peak_palettes = 0;
    long error_frames = 0;
    bool started = false;
    bool finished = false;
};

Session& session() {
    static Session instance;
    return instance;
}

std::string env(const char* name) {
    const char* value = std::getenv(name);
    return value ? value : "";
}

[[noreturn]] void fatal(const std::string& message) {
    std::fprintf(stderr, "sim: %s\n", message.c_str());
    session().finished = true;
    std::exit(2);
}

void exit_guard() {
    if (!session().finished) {
        std::fprintf(stderr, "sim: FAIL the game exited before the scenario finished\n");
        std::fflush(stderr);
        std::_Exit(3);
    }
}

void load_sram(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return; // no save yet: SRAM stays erased (0xFF)
    std::vector<uint8_t>& sram = state().sram;
    file.read(reinterpret_cast<char*>(sram.data()), static_cast<std::streamsize>(sram.size()));
    std::fprintf(stderr, "sim: loaded %ld SRAM bytes from %s\n", static_cast<long>(file.gcount()), path.c_str());
}

bool save_sram(const std::string& path) {
    std::ofstream file(path, std::ios::binary);
    const std::vector<uint8_t>& sram = state().sram;
    file.write(reinterpret_cast<const char*>(sram.data()), static_cast<std::streamsize>(sram.size()));
    if (!file) std::fprintf(stderr, "sim: FAIL cannot write %s\n", path.c_str());
    return static_cast<bool>(file);
}

void put(std::vector<uint16_t>& frame, int x, int y, uint16_t color) {
    if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) frame[y * WIDTH + x] = color;
}

uint8_t expand(int channel) {
    return static_cast<uint8_t>(channel << 3 | channel >> 2);
}

// Bitmap first, then the banner, then the text sprites in call order.
void composite(std::vector<uint8_t>& rgb) {
    const State& state = sim::state();
    std::vector<uint16_t> frame = state.bitmap;
    if (state.banner_shown) {
        for (int index = 0; index < Banner::FRAMES; ++index) {
            // The ROM centers frame i at (x + 24 + 48 * i, y + 27).
            int left = state.banner_x + 24 + 48 * index - Banner::FRAME_SIZE / 2;
            int top = state.banner_y + 27 - Banner::FRAME_SIZE / 2;
            for (int y = 0; y < Banner::FRAME_SIZE; ++y) {
                for (int x = 0; x < Banner::FRAME_SIZE; ++x) {
                    uint16_t color = state.banner.pixel(index, x, y);
                    if (color != Banner::TRANSPARENT) put(frame, left + x, top + y, color);
                }
            }
        }
    }
    for (const TextItem& item : state.texts) {
        uint16_t shadow = text_shadow_color(item.color);
        for (const TextLayout::Glyph& glyph : item.layout.glyphs) {
            for (int y = 0; y < 8; ++y) {
                for (int x = 0; x < glyph.width; ++x) {
                    int index = state.font.index(glyph.tile, x, y);
                    if (index == 0) continue;
                    put(frame, item.x + glyph.x + x, item.y + y, index == FONT_SHADOW_INDEX ? shadow : item.color);
                }
            }
        }
    }
    for (size_t index = 0; index < frame.size(); ++index) {
        uint16_t color = frame[index];
        rgb[index * 3] = expand(color & 31);
        rgb[index * 3 + 1] = expand(color >> 5 & 31);
        rgb[index * 3 + 2] = expand(color >> 10 & 31);
    }
}

void check_budgets(long frame) {
    State& state = sim::state();
    Session& session = sim::session();
    std::string errors;
    int sprites = 0;
    std::vector<uint16_t> colors;
    for (const TextItem& item : state.texts) {
        sprites += item.layout.sprites;
        if (item.layout.sprites > 0 && std::find(colors.begin(), colors.end(), item.color) == colors.end()) {
            colors.push_back(item.color);
        }
        if (item.layout.unsupported > 0) errors += " unsupported character in \"" + item.value + "\";";
    }
    int tiles = sprites * TEXT_SPRITE_TILES;
    int palettes = static_cast<int>(colors.size());
    if (state.banner_shown) {
        sprites += BANNER_SPRITES;
        tiles += BANNER_TILES;
        ++palettes;
    }
    session.peak_sprites = std::max(session.peak_sprites, sprites);
    session.peak_tiles = std::max(session.peak_tiles, tiles);
    session.peak_palettes = std::max(session.peak_palettes, palettes);
    if (sprites > MAX_SPRITES) errors += " " + std::to_string(sprites) + " sprites (max 128);";
    if (tiles > MAX_SPRITE_TILES) errors += " " + std::to_string(tiles) + " sprite tiles (max 512);";
    if (palettes > MAX_SPRITE_PALETTES) errors += " " + std::to_string(palettes) + " sprite palettes (max 16);";
    for (uint16_t color : state.invalid_colors) {
        char text[48];
        std::snprintf(text, sizeof(text), " color 0x%04X above 0x7FFF;", color);
        errors += text;
    }
    state.invalid_colors.clear();
    if (errors.empty()) return;

    if (++session.error_frames <= MAX_REPORTED_ERRORS) {
        std::fprintf(stderr, "sim: ERROR frame %ld:%s\n", frame, errors.c_str());
    } else if (session.error_frames == MAX_REPORTED_ERRORS + 1) {
        std::fprintf(stderr, "sim: further frame errors are counted but not shown\n");
    }
}

[[noreturn]] void finish() {
    Session& session = sim::session();
    bool sram_saved = session.sram_path.empty() || save_sram(session.sram_path);
    int failures = session.runner.failures();
    std::fprintf(stderr,
                 "sim: %ld frames, %d shots, %d scenario failures, %ld frames with platform errors, %d sounds; "
                 "peaks: %d/%d sprites, %d/%d sprite tiles, %d/%d sprite palettes\n",
                 session.runner.frames(), session.runner.shots(), failures, session.error_frames,
                 state().sounds, session.peak_sprites, MAX_SPRITES, session.peak_tiles, MAX_SPRITE_TILES,
                 session.peak_palettes, MAX_SPRITE_PALETTES);
    session.finished = true;
    std::exit(failures == 0 && session.error_frames == 0 && sram_saved ? 0 : 1);
}

void next_frame() {
    Session& session = sim::session();
    state().keys = session.runner.begin_frame([](uint8_t* data, int size) {
        std::memcpy(data, state().sram.data(), static_cast<size_t>(std::min(size, SRAM_SIZE)));
    });
    if (session.runner.done()) finish();
}

} // namespace

void session_start() {
    Session& session = sim::session();
    if (session.started) fatal("init() called twice");
    session.started = true;
    std::atexit(exit_guard);

    std::string script = env("PICROSS_SIM_SCRIPT");
    std::string font = env("PICROSS_SIM_FONT");
    if (script.empty()) fatal("PICROSS_SIM_SCRIPT is not set");
    if (font.empty()) fatal("PICROSS_SIM_FONT is not set (butano/common/graphics/common_variable_8x8_font.bmp)");
    std::string error = state().font.load(font);
    if (!error.empty()) fatal(error);

    placeholder_banner(state().banner);
    std::string banner = env("PICROSS_SIM_BANNER");
    if (!banner.empty()) {
        error = load_banner(banner, state().banner);
        if (!error.empty()) std::fprintf(stderr, "sim: warning: %s; using the placeholder banner\n", error.c_str());
    }

    session.sram_path = env("PICROSS_SIM_SRAM");
    if (!session.sram_path.empty()) load_sram(session.sram_path);
    if (!session.runner.load(script)) fatal("invalid scenario " + script);
    std::string out = env("PICROSS_SIM_OUT");
    if (!session.runner.set_output_dir(out.empty() ? "." : out)) fatal("cannot use the shot directory " + out);
    next_frame();
}

void session_end_frame() {
    Session& session = sim::session();
    if (!session.started) fatal("update() called before init()");
    check_budgets(session.runner.frames() - 1);
    if (session.runner.wants_frame()) composite(session.rgb);
    session.runner.end_frame(session.rgb.data(), WIDTH, HEIGHT);
    next_frame();
}

} // namespace picross::sim
