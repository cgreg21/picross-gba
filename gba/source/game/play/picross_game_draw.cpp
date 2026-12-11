#include <stdint.h>
#include <stdbool.h>
#include "picross_game.h"
#include "picross_butano.h"
#include "picross_cell_filled.h"
#include "picross_cell_filled_solved.h"
#include "picross_cell_cross.h"
#include "picross_cell_cross_error.h"
#include "picross_title_background.h"
#include "picross_game_style.h"

void PicrossGame::clear(uint16_t color) {
    picross::butano::clear(color);
}
void PicrossGame::rect(int x,int y,int w,int h,uint16_t color) {
    picross::butano::rect(x,y,w,h,color);
}
void PicrossGame::frame(int x,int y,int w,int h,uint16_t c) {
    rect(x,y,w,1,c); rect(x,y+h-1,w,1,c);
    rect(x,y,1,h,c); rect(x+w-1,y,1,h,c);
}
void PicrossGame::text(int x,int y,const char *value,uint16_t color,int scale) {
    (void)scale;
    picross::butano::text(x,y,value,color);
}
void PicrossGame::number(int x,int y,int value,uint16_t color) {
    picross::butano::number(x,y,value,color);
}
int PicrossGame::progress_percent(void) {
    return picross::core::picross_board_progress_percent(
        (const uint8_t *)board, grid_size, MAX_GRID, UNKNOWN);
}
int PicrossGame::cell_size(void) {
    return BOARD_PIXELS / grid_size;
}
void PicrossGame::draw_clues(void) {
    int cell = cell_size();
    for(int row=0;row<grid_size;row++){
        int x=GRID_X-4-row_counts[row]*4;
        int y=GRID_Y+row*cell+(cell-5)/2;
        uint8_t line[MAX_GRID], completed_clues[MAX_GRID] = {0};
        for(int col=0;col<grid_size;col++) line[col]=(uint8_t)board[row][col];
        bool solved=false;
        picross::core::picross_line_clue_status(line,grid_size,row_clues[row],row_counts[row],
            MARKED,UNKNOWN,EMPTY,completed_clues,&solved);
        for(int i=0;i<row_counts[row];i++){
            uint16_t color=row==cy?GOLD:(completed_clues[i]?GREEN:TEXT);
            number(x,y,row_clues[row][i],color);
            x+=4;
        }
    }
    for(int col=0;col<grid_size;col++){
        int count=col_counts[col];
        int y=GRID_Y-count*4-2;
        uint8_t line[MAX_GRID], completed_clues[MAX_GRID] = {0};
        for(int row=0;row<grid_size;row++) line[row]=(uint8_t)board[row][col];
        bool solved=false;
        picross::core::picross_line_clue_status(line,grid_size,col_clues[col],count,
            MARKED,UNKNOWN,EMPTY,completed_clues,&solved);
        for(int i=0;i<count;i++) {
            uint16_t color=col==cx?GOLD:(completed_clues[i]?GREEN:TEXT);
            number(GRID_X+col*cell+(cell-3)/2,y+i*4,col_clues[col][i],color);
        }
    }
}
void PicrossGame::draw_panel(int x, int y, int width, int height, picross::butano::PanelStyle style, int border) {
    picross::butano::panel(x, y, width, height, style, border);
}
void PicrossGame::draw_banner(int x,int y) {
    picross::butano::banner(x,y);
}
void PicrossGame::draw_board(void) {
    bool row_solved[MAX_GRID], col_solved[MAX_GRID];
    for(int i=0;i<grid_size;i++) {
        row_solved[i]=picross::core::picross_line_matches(picross::core::picross_board_row_bits((const uint8_t *)board, grid_size, MAX_GRID, i, MARKED),grid_size,row_clues[i],row_counts[i]);
        col_solved[i]=picross::core::picross_line_matches(picross::core::picross_board_column_bits((const uint8_t *)board, grid_size, MAX_GRID, i, MARKED),grid_size,col_clues[i],col_counts[i]);
    }
    picross::butano::draw_board(GRID_X, GRID_Y, BOARD_PIXELS, grid_size, MAX_GRID, cx, cy,
                              (const uint8_t *)board, row_solved, col_solved,
                              error_x, error_y, picross_cell_filledBitmap,
                              picross_cell_filled_solvedBitmap, picross_cell_crossBitmap,
                              picross_cell_cross_errorBitmap, LINE, STONE, PANEL,
                              RGB(255,0,255));
}
void PicrossGame::draw_game(void) {
    picross::butano::text_begin();
    clear(BG);
    picross::butano::blit_scaled(0, 0, WIDTH, HEIGHT, picross_title_background, WIDTH, HEIGHT, 0xFFFF);

    rect(0,0,WIDTH,12,PANEL);
    frame(0,0,WIDTH,12,LINE);
    text(7,3,"DWARF PICROSS",GOLD,1);
    text(164,3,"FLOOR",MUTED,1);
    number(202,3,completed+1,GOLD);

    draw_panel(4,20,31,119,picross::butano::PanelStyle::stone,6);
    text(8,27,"THE",TEXT,1);
    text(8,36,"FORGE",GOLD,1);
    text(8,91,"GRID",MUTED,1);
    number(8,102,grid_size,TEXT);
    text(8,119,"PROG",MUTED,1);
    number(8,129,progress_percent(),GREEN);

    draw_panel(74,47,92,92,picross::butano::PanelStyle::stone,23);
    draw_clues();
    draw_board();

    draw_panel(187,24,49,48,picross::butano::PanelStyle::iron,6);
    text(196,32,"TIME",MUTED,1);
    number(193,48,(int)(elapsed_frames / 3600),GOLD);
    text(203,48,":",GOLD,1);
    int seconds = (int)((elapsed_frames / 60) % 60);
    if(seconds < 10) number(206,48,0,GOLD);
    number(210,48,seconds,GOLD);
    draw_panel(187,80,49,48,picross::butano::PanelStyle::bronze,6);
    text(191,89,"ERRORS",MUTED,1);
    number(202,106,mistakes,GOLD);

    rect(4,145,232,13,PANEL);
    frame(4,145,232,13,LINE);
    text(8,149,"L UNDO  R REDO",TEXT,1);
    text(113,149,"A FILL  B CROSS",TEXT,1);
}
void PicrossGame::draw_overlay(const char *heading,const char *hint) {
    draw_game();
    draw_panel(43,58,154,46,picross::butano::PanelStyle::gold,14);
    frame(43,58,154,46,GOLD);
    text(81,67,heading,GREEN,2);text(64,88,hint,TEXT,1);
}
void PicrossGame::draw_game_updates(void) {
    if(board_dirty) {
        draw_clues();
        draw_board();
        rect(7, 128, 26, 7, 0x4A52);
        number(8, 129, progress_percent(), GREEN);
        rect(200, 105, 24, 7, 0x2D2A);
        number(202, 106, mistakes, GOLD);
    } else if(cursor_dirty) {
        draw_clues();
        picross::butano::move_cursor(GRID_X, GRID_Y, BOARD_PIXELS, grid_size, cx, cy);
    }
    board_dirty = false;
    cursor_dirty = false;
}
