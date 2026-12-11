#ifndef SIM_STATE_H
#define SIM_STATE_H

#include <cstdint>
#include <string>
#include <vector>

#include "picross_butano.h"
#include "sim_banner.h"
#include "sim_font.h"

namespace picross::sim {

constexpr int WIDTH = picross::butano::SCREEN_WIDTH;
constexpr int HEIGHT = picross::butano::SCREEN_HEIGHT;
constexpr int SRAM_SIZE = 32768;

struct TextItem {
    int x;
    int y;
    uint16_t color;
    std::string value;
    TextLayout layout;
};

// Everything the platform functions draw into; composited at update().
struct State {
    std::vector<uint16_t> bitmap = std::vector<uint16_t>(WIDTH * HEIGHT, 0);
    std::vector<TextItem> texts;
    bool banner_shown = false;
    int banner_x = 0;
    int banner_y = 0;
    uint16_t keys = 0;
    std::vector<uint8_t> sram = std::vector<uint8_t>(SRAM_SIZE, 0xFF);
    std::vector<uint16_t> invalid_colors; // values above 0x7FFF since the last frame
    int sounds = 0;                       // sound effects played (audio enabled)
    bool music = false;                   // background theme enabled
    Font font;
    Banner banner;
};

State& state();

// Called by picross::butano::init() and update().
void session_start();
void session_end_frame();

} // namespace picross::sim

#endif
