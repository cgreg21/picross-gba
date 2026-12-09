#include <stdint.h>
#include <stdbool.h>
#include "picross_game.h"
#include "picross_butano.h"
#include "picross_cell_filled.h"
#include "picross_cell_filled_solved.h"
#include "picross_cell_cross.h"
#include "picross_cell_cross_error.h"
#include "picross_title_background.h"

#define WIDTH 240
#define HEIGHT 160
#define SAVE_MAGIC 0x53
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

void PicrossGame::copy_board(uint8_t target[MAX_GRID][MAX_GRID]) {
    for(int row=0;row<grid_size;row++)
        for(int col=0;col<grid_size;col++)
            target[row][col]=(uint8_t)board[row][col];
}
void PicrossGame::restore_board(const uint8_t source[MAX_GRID][MAX_GRID]) {
    for(int row=0;row<grid_size;row++)
        for(int col=0;col<grid_size;col++)
            board[row][col]=(Cell)source[row][col];
}
void PicrossGame::push_snapshot(uint8_t history[HISTORY_LIMIT][MAX_GRID][MAX_GRID],
                          uint8_t *count,
                          const uint8_t snapshot[MAX_GRID][MAX_GRID]) {
    if(*count==HISTORY_LIMIT) {
        for(int i=1;i<HISTORY_LIMIT;i++)
            for(int row=0;row<grid_size;row++)
                for(int col=0;col<grid_size;col++)
                    history[i-1][row][col]=history[i][row][col];
        (*count)--;
    }
    for(int row=0;row<grid_size;row++)
        for(int col=0;col<grid_size;col++)
            history[*count][row][col]=snapshot[row][col];
    (*count)++;
}
void PicrossGame::push_history(uint8_t history[HISTORY_LIMIT][MAX_GRID][MAX_GRID],
                         uint8_t *count) {
    uint8_t snapshot[MAX_GRID][MAX_GRID]={{0}};
    copy_board(snapshot);
    push_snapshot(history,count,snapshot);
}
void PicrossGame::clear_history(void) {
    undo_count=redo_count=0;
}
void PicrossGame::undo_move(void) {
    if(!undo_count)return;
    push_history(redo_history,&redo_count);
    restore_board(undo_history[--undo_count]);
    save();
}
void PicrossGame::redo_move(void) {
    if(!redo_count)return;
    push_history(undo_history,&undo_count);
    restore_board(redo_history[--redo_count]);
    save();
}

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
        bool solved=picross::core::picross_line_matches(picross::core::picross_board_row_bits((const uint8_t *)board, grid_size, MAX_GRID, row, MARKED),grid_size,
                                         row_clues[row],row_counts[row]);
        uint16_t color=row==cy?GOLD:(solved?GREEN:TEXT);
        for(int i=0;i<row_counts[row];i++){
            number(x,y,row_clues[row][i],color);
            x+=4;
        }
    }
    for(int col=0;col<grid_size;col++){
        int count=col_counts[col];
        int y=GRID_Y-count*4-2;
        bool solved=picross::core::picross_line_matches(picross::core::picross_board_column_bits((const uint8_t *)board, grid_size, MAX_GRID, col, MARKED),grid_size,
                                         col_clues[col],col_counts[col]);
        uint16_t color=col==cx?GOLD:(solved?GREEN:TEXT);
        for(int i=0;i<count;i++)
            number(GRID_X+col*cell+(cell-3)/2,y+i*4,col_clues[col][i],color);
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
void PicrossGame::draw_title(void) {
    picross::butano::text_begin();
    clear(BG);
    picross::butano::blit_scaled(0, 0, WIDTH, HEIGHT, picross_title_background, WIDTH, HEIGHT, 0xFFFF);

    draw_panel(8, 12, 224, 136, picross::butano::PanelStyle::stone, 23);
    draw_banner(18, 24);
    text(18, 82, "DWARF", GOLD, 2);
    text(18, 98, "PICROSS GBA", TEXT, 1);
    text(18, 119, "A DIG, B MARK", MUTED, 1);

    draw_panel(112, 22, 108, 116, picross::butano::PanelStyle::iron, 18);
    text(132, 28, "MAIN MENU", GOLD, 1);
    const char *items[4] = {"NEW GAME", "CONTINUE", "OPTIONS", "CREDITS"};
    for(int i = 0; i < 4; i++) {
        int y = 47 + i * 21;
        picross::butano::PanelStyle style = i == menu_index
            ? picross::butano::PanelStyle::gold
            : picross::butano::PanelStyle::bronze;
        draw_panel(120, y, 92, 18, style, 6);
        uint16_t color = i == menu_index ? RGB(69,26,3) : TEXT;
        if(i == 1 && !saved) color = MUTED;
        text(130, y + 6, items[i], color, 1);
    }
    text(18, 151, "UP DOWN SELECT", TEXT, 1);
}
void PicrossGame::draw_options(void) {
    picross::butano::text_begin();
    clear(BG);
    picross::butano::blit_scaled(0, 0, WIDTH, HEIGHT, picross_title_background, WIDTH, HEIGHT, 0xFFFF);
    draw_panel(20, 15, 200, 130, picross::butano::PanelStyle::stone, 23);
    text(88, 25, "OPTIONS", GOLD, 2);
    text(42, 59, "GRID SIZE", TEXT, 1);
    draw_panel(119, 53, 65, 20, picross::butano::PanelStyle::bronze, 6);
    number(144, 60, grid_size, GOLD);
    text(42, 88, "DIFFICULTY", TEXT, 1);
    draw_panel(119, 82, 75, 20, picross::butano::PanelStyle::iron, 6);
    if(difficulty == picross::core::Difficulty::easy) text(129, 89, "EASY", GREEN, 1);
    else if(difficulty == picross::core::Difficulty::medium) text(129, 89, "MEDIUM", GREEN, 1);
    else text(129, 89, "HARD", GREEN, 1);
    text(42, 119, "LEFT RIGHT / UP DOWN", MUTED, 1);
    text(85, 151, "B BACK", TEXT, 1);
}
void PicrossGame::draw_credits(void) {
    picross::butano::text_begin();
    clear(BG);
    picross::butano::blit_scaled(0, 0, WIDTH, HEIGHT, picross_title_background, WIDTH, HEIGHT, 0xFFFF);
    draw_panel(20, 15, 200, 130, picross::butano::PanelStyle::stone, 23);
    text(91, 28, "CREDITS", GOLD, 2);
    text(48, 62, "DWARF PICROSS GBA", TEXT, 1);
    text(63, 81, "BUILT WITH BUTANO", MUTED, 1);
    text(63, 99, "THANKS FOR PLAYING", GREEN, 1);
    text(85, 151, "B BACK", TEXT, 1);
}
void PicrossGame::draw_overlay(const char *heading,const char *hint) {
    draw_game();
    draw_panel(43,58,154,46,picross::butano::PanelStyle::gold,14);
    frame(43,58,154,46,GOLD);
    text(81,67,heading,GREEN,2);text(64,88,hint,TEXT,1);
}
bool PicrossGame::complete(void) {
    return picross::core::picross_board_complete(
        (const uint8_t *)board, grid_size, MAX_GRID, MARKED,
        row_counts, row_clues, col_counts, col_clues);
}
void PicrossGame::save(void) {
    save_data.bytes[0]=SAVE_MAGIC;
    save_data.bytes[1]=(uint8_t)completed;
    save_data.bytes[2]=(uint8_t)mistakes;
    save_data.bytes[3]=grid_size;
    save_data.bytes[4]=(uint8_t)difficulty;
    for(int row=0;row<grid_size;row++)for(int col=0;col<grid_size;col++){
        int index=row*grid_size+col;
        int offset=5+index/4,shift=(index%4)*2;
        uint8_t value=save_data.bytes[offset];
        save_data.bytes[offset]=(uint8_t)((value&~(3u<<shift))|((uint8_t)board[row][col]<<shift));
    }
    saved=true;
    picross::save::write(save_data);
}
void PicrossGame::load(void) {
    if(save_data.bytes[0]!=SAVE_MAGIC)return;
    uint8_t stored_size=save_data.bytes[3];
    uint8_t stored_difficulty=save_data.bytes[4];
    if(stored_difficulty>static_cast<uint8_t>(picross::core::Difficulty::hard))return;
    for(size_index=0;size_index<sizeof(grid_sizes);size_index++)
        if(grid_sizes[size_index]==stored_size)break;
    if(size_index>=sizeof(grid_sizes))return;
    grid_size=stored_size;
    difficulty=(picross::core::Difficulty)stored_difficulty;
    saved=true;completed=save_data.bytes[1];mistakes=save_data.bytes[2];
    for(int row=0;row<grid_size;row++)for(int col=0;col<grid_size;col++){
        int index=row*grid_size+col;
        int offset=5+index/4,shift=(index%4)*2;
        board[row][col]=(Cell)((save_data.bytes[offset]>>shift)&3);
        if(board[row][col]>EMPTY)board[row][col]=UNKNOWN;
    }
}
void PicrossGame::reset_board(void) {
    for(int row=0;row<grid_size;row++)
        for(int col=0;col<grid_size;col++)board[row][col]=UNKNOWN;
    cx=cy=mistakes=0;save();
}
void PicrossGame::prepare_puzzle(void) {
    uint32_t seed = 0x50494352u + (uint32_t)completed * 7919u + grid_size * 31u + (uint32_t)difficulty * 997u;
    if(!picross::core::picross_generate_puzzle(grid_size, seed, difficulty, puzzle)) return;
    picross::core::picross_extract_clues(puzzle, grid_size, row_counts, row_clues,
                          col_counts, col_clues);
}
void PicrossGame::next_puzzle(void) {
    clear_history();
    elapsed_frames=0;
    completed++;
    prepare_puzzle();
    reset_board();
    screen=SCREEN_PLAY;
}
void PicrossGame::mark_completed_lines(void) {
    picross::core::picross_mark_completed_lines(
        (uint8_t *)board, grid_size, MAX_GRID, UNKNOWN, MARKED, EMPTY,
        row_counts, row_clues, col_counts, col_clues);
}
void PicrossGame::input_game(uint16_t keys) {
    if(keys&KEY_UP){cy=(cy+grid_size-1)%grid_size;error_x=error_y=-1;}
    if(keys&KEY_DOWN){cy=(cy+1)%grid_size;error_x=error_y=-1;}
    if(keys&KEY_LEFT){cx=(cx+grid_size-1)%grid_size;error_x=error_y=-1;}
    if(keys&KEY_RIGHT){cx=(cx+1)%grid_size;error_x=error_y=-1;}
    if(keys&KEY_L)undo_move();
    if(keys&KEY_R)redo_move();
    if(keys&(KEY_A|KEY_B)) {
        uint8_t before[MAX_GRID][MAX_GRID]={{0}};
        copy_board(before);
        Cell previous=board[cy][cx];
        picross::core::CellActionResult result = picross::core::picross_apply_cell_action(
            (uint8_t *)&board[cy][cx], (keys & KEY_A) != 0,
            picross::core::picross_solution_cell(puzzle[cy], grid_size, cx),
            UNKNOWN, MARKED, EMPTY);
        if(result == picross::core::CellActionResult::mistake) {
            mistakes++;
            error_x=cx;error_y=cy;
        }
        if(result != picross::core::CellActionResult::unchanged) {
            push_snapshot(undo_history,&undo_count,before);
            redo_count=0;
        }
    }
    if(keys&KEY_START)screen=SCREEN_PAUSE;
    if(keys&KEY_SELECT){clear_history();reset_board();}
    mark_completed_lines();
    if(complete())screen=SCREEN_WIN;
    save();
}
void PicrossGame::run() {
    bool redraw = true;
    picross::butano::init();
    picross::save::read(save_data);
    load();
    prepare_puzzle();

    while(1) {
        picross::butano::update();
        if(screen==SCREEN_PLAY) ++elapsed_frames;
        uint16_t keys=picross::butano::keys_down();
        Screen previous_screen=screen;

        switch(screen) {
        case SCREEN_TITLE:
            if(keys&KEY_UP)menu_index=(menu_index+3)%4;
            if(keys&KEY_DOWN)menu_index=(menu_index+1)%4;
            if(keys&KEY_A) {
                switch(menu_index) {
                case 0:
                    elapsed_frames=0;
                    clear_history();
                    grid_size=grid_sizes[size_index];
                    prepare_puzzle();
                    reset_board();
                    screen=SCREEN_PLAY;
                    break;
                case 1:
                    if(saved) {
                        elapsed_frames=0;
                        clear_history();
                        load();
                        prepare_puzzle();
                        screen=SCREEN_PLAY;
                    }
                    break;
                case 2: screen=SCREEN_OPTIONS; break;
                case 3: screen=SCREEN_CREDITS; break;
                default: break;
                }
            }
            if(keys&KEY_START) {
                elapsed_frames=0;
                menu_index=0;
                clear_history();
                grid_size=grid_sizes[size_index];
                prepare_puzzle();
                reset_board();
                screen=SCREEN_PLAY;
            }
            if(keys)redraw=true;
            break;
        case SCREEN_PLAY:
            if(keys) {
                input_game(keys);
                redraw=true;
            }
            break;
        case SCREEN_OPTIONS:
            if(keys&KEY_LEFT)size_index=(size_index+3)%4;
            if(keys&KEY_RIGHT)size_index=(size_index+1)%4;
            if(keys&KEY_UP) difficulty=static_cast<picross::core::Difficulty>((static_cast<uint8_t>(difficulty)+2)%3);
            if(keys&KEY_DOWN) difficulty=static_cast<picross::core::Difficulty>((static_cast<uint8_t>(difficulty)+1)%3);
            if(keys&(KEY_LEFT|KEY_RIGHT|KEY_UP|KEY_DOWN)) {
                grid_size=grid_sizes[size_index];
                prepare_puzzle();
            }
            if(keys&KEY_B)screen=SCREEN_TITLE;
            if(keys)redraw=true;
            break;
        case SCREEN_CREDITS:
            if(keys&KEY_B)screen=SCREEN_TITLE;
            if(keys)redraw=true;
            break;
        case SCREEN_PAUSE:
            if(keys&KEY_START)screen=SCREEN_PLAY;
            if(keys&KEY_B)screen=SCREEN_TITLE;
            break;
        case SCREEN_WIN:
            if(keys&(KEY_START|KEY_A))next_puzzle();
            if(keys&KEY_B)screen=SCREEN_TITLE;
            break;
        }

        if(screen!=previous_screen)redraw=true;
        if(redraw) {
            switch(screen) {
            case SCREEN_TITLE: draw_title(); break;
            case SCREEN_OPTIONS: draw_options(); break;
            case SCREEN_CREDITS: draw_credits(); break;
            case SCREEN_PLAY:
                if(previous_screen==SCREEN_TITLE)clear(BG);
                draw_game();
                break;
            case SCREEN_PAUSE: draw_overlay("PAUSED","START RESUME"); break;
            case SCREEN_WIN: draw_overlay("WELL DONE","START NEXT FLOOR"); break;
            default: break;
            }
            redraw=false;
        }
    }
}
