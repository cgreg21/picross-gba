#ifndef PICROSS_GAME_STYLE_H
#define PICROSS_GAME_STYLE_H

#include <stdint.h>

#define WIDTH 240
#define HEIGHT 160
#define GRID_X 80
#define GRID_Y 56
#define BOARD_PIXELS 80
#define RGB(r,g,b) ((uint16_t)(((r)>>3) | (((g)>>3)<<5) | (((b)>>3)<<10)))
#define BG RGB(19,17,26)
#define PANEL RGB(48,39,43)
#define STONE RGB(91,77,70)
#define LINE RGB(145,122,91)
#define GOLD RGB(240,190,83)
#define TEXT RGB(242,226,190)
#define MUTED RGB(155,143,126)
#define FILLED RGB(191,123,53)
#define CROSSED RGB(95,76,69)
#define GREEN RGB(103,169,105)

#endif
