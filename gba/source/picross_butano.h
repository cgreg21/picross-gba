#ifndef PICROSS_BUTANO_H
#define PICROSS_BUTANO_H

#include <stdint.h>

enum {
    PANEL_STONE = 0, PANEL_BRONZE = 1, PANEL_IRON = 2, PANEL_GOLD = 3
};

enum {
    KEY_A = 0x0001, KEY_B = 0x0002, KEY_SELECT = 0x0004,
    KEY_START = 0x0008, KEY_RIGHT = 0x0010, KEY_LEFT = 0x0020,
    KEY_UP = 0x0040, KEY_DOWN = 0x0080, KEY_R = 0x0100, KEY_L = 0x0200
};

#ifdef __cplusplus
extern "C" {
#endif

void picross_butano_init(void);
void picross_butano_update(void);
uint16_t picross_butano_keys_down(void);
void picross_butano_clear(uint16_t color);
void picross_butano_banner(int x, int y);
void picross_butano_panel(int x, int y, int width, int height, int type, int border);
void picross_butano_hide_panels(void);
void picross_butano_rect(int x, int y, int width, int height, uint16_t color);
void picross_butano_plot(int x, int y, uint16_t color);
void picross_butano_blit_scaled(int x, int y, int width, int height,
                                const uint16_t *pixels, int source_width,
                                int source_height, uint16_t transparent);

#ifdef __cplusplus
}
#endif

#endif
