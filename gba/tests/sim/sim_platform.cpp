// Host implementation of the platform layer (picross_butano.h, picross_save.h).
#include <algorithm>
#include <cstring>

#include "picross_audio.h"
#include "picross_butano.h"
#include "picross_save.h"
#include "sim_state.h"

#if __has_include("picross_title_background.h")
#include "picross_title_background.h"
#define SIM_HAS_TITLE_BACKGROUND 1
#endif

namespace picross::sim {

State& state() {
    static State instance;
    return instance;
}

namespace {

// The ROM builds bn::color values, which assert on bit 15.
uint16_t checked(uint16_t color) {
    if (color > 0x7FFF) state().invalid_colors.push_back(color);
    return color & 0x7FFF;
}

void fill(int x, int y, int width, int height, uint16_t color) {
    int left = std::max(x, 0);
    int top = std::max(y, 0);
    int right = std::min(x + width, WIDTH);
    int bottom = std::min(y + height, HEIGHT);
    if (left >= right || top >= bottom) return;
    std::vector<uint16_t>& bitmap = state().bitmap;
    for (int row = top; row < bottom; ++row) {
        std::fill(bitmap.begin() + row * WIDTH + left, bitmap.begin() + row * WIDTH + right, color);
    }
}

} // namespace
} // namespace picross::sim

namespace picross::butano {

void init(void) {
    sim::session_start();
}

void update(void) {
    sim::session_end_frame();
}

uint16_t keys_held(void) {
    return sim::state().keys;
}

void sprites_clear(void) {
    sim::state().texts.clear();
    sim::state().banner_shown = false;
}

void text(int x, int y, const char* value, uint16_t color) {
    if (!value || !*value) return;
    sim::state().texts.push_back({x, y, sim::checked(color), value, sim::layout_text(value)});
}

int text_width(const char* value) {
    return value ? sim::layout_text(value).width : 0;
}

void banner(int x, int y) {
    sim::State& state = sim::state();
    state.banner_shown = true;
    state.banner_x = x;
    state.banner_y = y;
}

void clear(uint16_t color) {
    std::fill(sim::state().bitmap.begin(), sim::state().bitmap.end(), sim::checked(color));
}

void background(void) {
    std::vector<uint16_t>& bitmap = sim::state().bitmap;
#ifdef SIM_HAS_TITLE_BACKGROUND
    std::copy(picross_title_background, picross_title_background + sim::WIDTH * sim::HEIGHT, bitmap.begin());
#else
    // Placeholder until gba/tools/generate_butano_graphics.py has been run.
    for (int y = 0; y < sim::HEIGHT; ++y) {
        int red = 46 - y * 24 / (sim::HEIGHT - 1);
        int green = 32 - y * 16 / (sim::HEIGHT - 1);
        int blue = 24 - y * 12 / (sim::HEIGHT - 1);
        uint16_t color = static_cast<uint16_t>(red >> 3 | (green >> 3) << 5 | (blue >> 3) << 10);
        std::fill(bitmap.begin() + y * sim::WIDTH, bitmap.begin() + (y + 1) * sim::WIDTH, color);
    }
#endif
}

void rect(int x, int y, int width, int height, uint16_t color) {
    if (width <= 0 || height <= 0) return;
    sim::fill(x, y, width, height, sim::checked(color));
}

void checker(int x, int y, int width, int height, uint16_t color) {
    uint16_t value = sim::checked(color);
    for (int row = 0; row < height; ++row) {
        for (int col = row & 1; col < width; col += 2) sim::fill(x + col, y + row, 1, 1, value);
    }
}

void glyph(int x, int y, const uint8_t* rows, int width, int height, uint16_t color, int scale) {
    if (!rows || width <= 0 || width > 8 || height <= 0 || scale <= 0) return;
    uint16_t value = sim::checked(color);
    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            if (rows[row] & (1u << (width - 1 - col))) {
                sim::fill(x + col * scale, y + row * scale, scale, scale, value);
            }
        }
    }
}

void image(int x, int y, const uint16_t* pixels, int stride, int width, int height) {
    if (!pixels || width <= 0 || height <= 0 || stride < width) return;
    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            uint16_t value = pixels[row * stride + col];
            if (value & 0x8000) sim::fill(x + col, y + row, 1, 1, value & 0x7FFF);
        }
    }
}

void screen_image(const uint16_t* pixels) {
    if (pixels) image(0, 0, pixels, sim::WIDTH, sim::WIDTH, sim::HEIGHT);
}

} // namespace picross::butano

namespace picross::audio {

namespace {
bool sounds_enabled = false;
}

void configure(bool music, bool sounds) {
    sim::state().music = music;
    sounds_enabled = sounds;
}

void play(Sound sound) {
    if (sounds_enabled && sound < SOUND_COUNT) ++sim::state().sounds;
}

void hush(void) {
    // The ROM mixes two silent frames.
    sim::session_end_frame();
    sim::session_end_frame();
}

void tick(void) {}

} // namespace picross::audio

namespace picross::save {

void read(Data& data) {
    std::memcpy(&data, sim::state().sram.data(), sizeof(Data));
}

void write(const Data& data) {
    std::memcpy(sim::state().sram.data(), &data, sizeof(Data));
}

} // namespace picross::save
