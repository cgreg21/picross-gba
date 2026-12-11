#ifndef PICROSS_GAME_STYLE_H
#define PICROSS_GAME_STYLE_H

#include <stdint.h>

// Parchment, navy and gold palette of the sprite sheet (BGR555 colors).
// PARCHMENT and PANEL match the centers of the skin frames.
namespace picross::style {

constexpr uint16_t rgb(int r, int g, int b)
{
    return static_cast<uint16_t>((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10));
}

constexpr uint16_t INK = rgb(30, 34, 58);
constexpr uint16_t INK_MUTED = rgb(120, 100, 76);
constexpr uint16_t PARCHMENT = rgb(252, 216, 156);
constexpr uint16_t PARCH_DARK = rgb(222, 180, 118);
constexpr uint16_t PARCH_ALT = rgb(240, 200, 138);
constexpr uint16_t PARCH_EDGE = rgb(170, 120, 60);
constexpr uint16_t HILITE = rgb(255, 236, 160);
constexpr uint16_t PANEL = rgb(18, 37, 85);
constexpr uint16_t PANEL_MID = rgb(58, 52, 150);
constexpr uint16_t PANEL_LIGHT = rgb(96, 92, 190);
constexpr uint16_t PANEL_DARK = rgb(8, 16, 42);
constexpr uint16_t GOLD = rgb(248, 196, 72);
constexpr uint16_t GOLD_DARK = rgb(176, 112, 24);
constexpr uint16_t ORANGE = rgb(255, 140, 26);
constexpr uint16_t RED = rgb(230, 72, 50);
constexpr uint16_t GREEN = rgb(112, 184, 88);
constexpr uint16_t TEXT = rgb(250, 236, 204);
constexpr uint16_t MUTED = rgb(170, 150, 120);
constexpr uint16_t LINE = rgb(196, 166, 120);
constexpr uint16_t GUIDE = rgb(110, 72, 40);
constexpr uint16_t ERROR_BG = rgb(244, 186, 160);
constexpr uint16_t STEEL = rgb(150, 160, 176);
constexpr uint16_t SHADOW = rgb(24, 14, 8);

// Play screen: HUD column on the left, board region on the right.
constexpr int HUD_WIDTH = 56;
constexpr int BOARD_LEFT = HUD_WIDTH;
constexpr int BOARD_WIDTH = 240 - HUD_WIDTH;

} // namespace picross::style

#endif
