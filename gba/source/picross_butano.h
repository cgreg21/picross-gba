#ifndef PICROSS_BUTANO_H
#define PICROSS_BUTANO_H

#include <stdbool.h>
#include <stdint.h>

enum {
    PANEL_STONE = 0, PANEL_BRONZE = 1, PANEL_IRON = 2, PANEL_GOLD = 3
};

enum {
    KEY_A = 0x0001, KEY_B = 0x0002, KEY_SELECT = 0x0004,
    KEY_START = 0x0008, KEY_RIGHT = 0x0010, KEY_LEFT = 0x0020,
    KEY_UP = 0x0040, KEY_DOWN = 0x0080, KEY_R = 0x0100, KEY_L = 0x0200
};

void picross_butano_init(void);
void picross_butano_update(void);
void picross_butano_text_begin(void);
void picross_butano_text(int x, int y, const char* value, uint16_t color);
void picross_butano_number(int x, int y, int value, uint16_t color);
uint16_t picross_butano_keys_down(void);
void picross_butano_clear(uint16_t color);
void picross_butano_banner(int x, int y);
void picross_butano_panel(int x, int y, int width, int height, int type, int border);
void picross_butano_hide_panels(void);
void picross_butano_draw_board(int x, int y, int pixels, int grid_size,
                              int cells_stride, int cursor_x, int cursor_y,
                              const uint8_t *cells, const bool *row_solved,
                              const bool *col_solved, int error_x, int error_y,
                              const uint16_t *filled, const uint16_t *filled_solved,
                              const uint16_t *cross, const uint16_t *cross_error,
                              uint16_t line_color, uint16_t stone_color,
                              uint16_t cell_color, uint16_t transparent);
void picross_butano_rect(int x, int y, int width, int height, uint16_t color);
void picross_butano_plot(int x, int y, uint16_t color);
void picross_butano_blit_scaled(int x, int y, int width, int height,
                                const uint16_t *pixels, int source_width,
                                int source_height, uint16_t transparent);

#endif
