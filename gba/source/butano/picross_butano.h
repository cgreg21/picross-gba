#ifndef PICROSS_BUTANO_H
#define PICROSS_BUTANO_H

#include <stdbool.h>
#include <stdint.h>

enum {
    KEY_A = 0x0001, KEY_B = 0x0002, KEY_SELECT = 0x0004,
    KEY_START = 0x0008, KEY_RIGHT = 0x0010, KEY_LEFT = 0x0020,
    KEY_UP = 0x0040, KEY_DOWN = 0x0080, KEY_R = 0x0100, KEY_L = 0x0200
};

namespace picross::butano {

enum class PanelStyle : uint8_t { stone, bronze, iron, gold };

void init(void);
void update(void);
void text_begin(void);
void text(int x, int y, const char* value, uint16_t color);
void number(int x, int y, int value, uint16_t color);
uint16_t keys_down(void);
void clear(uint16_t color);
void banner(int x, int y);
void panel(int x, int y, int width, int height, PanelStyle style, int border);
void hide_panels(void);
void move_cursor(int x, int y, int pixels, int grid_size, int cursor_x, int cursor_y);
void draw_board(int x, int y, int pixels, int grid_size,
                              int cells_stride, int cursor_x, int cursor_y,
                              const uint8_t *cells, const bool *row_solved,
                              const bool *col_solved, int error_x, int error_y,
                              const uint16_t *filled, const uint16_t *filled_solved,
                              const uint16_t *cross, const uint16_t *cross_error,
                              uint16_t line_color, uint16_t stone_color,
                              uint16_t cell_color, uint16_t transparent);
void rect(int x, int y, int width, int height, uint16_t color);
void plot(int x, int y, uint16_t color);
void blit_scaled(int x, int y, int width, int height,
                                const uint16_t *pixels, int source_width,
                                int source_height, uint16_t transparent);

} // namespace picross::butano

#endif
