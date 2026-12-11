#ifndef PICROSS_GAME_STYLE_H
#define PICROSS_GAME_STYLE_H

#include <stdint.h>

// Parchment and forge-wood palette shared by every screen (BGR555 colors).
namespace picross::style {

constexpr uint16_t rgb(int r, int g, int b)
{
    return static_cast<uint16_t>((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10));
}

constexpr uint16_t INK = rgb(30, 34, 58);
constexpr uint16_t INK_MUTED = rgb(120, 100, 76);
constexpr uint16_t PARCHMENT = rgb(240, 222, 180);
constexpr uint16_t PARCH_DARK = rgb(214, 188, 140);
constexpr uint16_t PARCH_ALT = rgb(228, 208, 162);
constexpr uint16_t PARCH_EDGE = rgb(170, 130, 82);
constexpr uint16_t HILITE = rgb(255, 236, 160);
constexpr uint16_t WOOD = rgb(92, 56, 30);
constexpr uint16_t WOOD_MID = rgb(112, 70, 38);
constexpr uint16_t WOOD_LIGHT = rgb(140, 90, 48);
constexpr uint16_t WOOD_DARK = rgb(52, 30, 16);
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
