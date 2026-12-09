#include <stdint.h>
#include <stdbool.h>
#include "picross_save.h"
#include "picross.h"
#include "picross_butano.h"
#include "picross_cell_filled.h"
#include "picross_cell_filled_solved.h"
#include "picross_cell_cross.h"
#include "picross_cell_cross_error.h"

#define WIDTH 240
#define HEIGHT 160
#define SAVE_MAGIC 0x53
#define MAX_GRID PICROSS_MAX_SIZE
#define GRID_X 105
#define GRID_Y 62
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

static picross::save::Data save_data;

typedef uint8_t Cell;
enum { UNKNOWN, MARKED, EMPTY };
typedef enum { TITLE, PLAY, PAUSE, WIN } Screen;

static const uint8_t grid_sizes[] = {5, 10, 15, 20};
static uint8_t size_index = 1;
static uint8_t grid_size = 10;
static picross::core::Difficulty difficulty = picross::core::Difficulty::medium;
static uint32_t puzzle[MAX_GRID];
static Cell board[MAX_GRID][MAX_GRID];
static uint8_t row_counts[PICROSS_MAX_SIZE];
static uint8_t col_counts[PICROSS_MAX_SIZE];
static uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
static uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
static Screen screen = TITLE;
static int cx, cy, mistakes, completed;
static bool saved;
static int error_x = -1, error_y = -1;

#define HISTORY_LIMIT 16
static uint8_t undo_history[HISTORY_LIMIT][MAX_GRID][MAX_GRID];
static uint8_t redo_history[HISTORY_LIMIT][MAX_GRID][MAX_GRID];
static uint8_t undo_count, redo_count;

static void save(void);
static void copy_board(uint8_t target[MAX_GRID][MAX_GRID]) {
    for(int row=0;row<grid_size;row++)
        for(int col=0;col<grid_size;col++)
            target[row][col]=(uint8_t)board[row][col];
}
static void restore_board(const uint8_t source[MAX_GRID][MAX_GRID]) {
    for(int row=0;row<grid_size;row++)
        for(int col=0;col<grid_size;col++)
            board[row][col]=(Cell)source[row][col];
}
static void push_snapshot(uint8_t history[HISTORY_LIMIT][MAX_GRID][MAX_GRID],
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
static void push_history(uint8_t history[HISTORY_LIMIT][MAX_GRID][MAX_GRID],
                         uint8_t *count) {
    uint8_t snapshot[MAX_GRID][MAX_GRID]={{0}};
    copy_board(snapshot);
    push_snapshot(history,count,snapshot);
}
static void clear_history(void) {
    undo_count=redo_count=0;
}
static void undo_move(void) {
    if(!undo_count)return;
    push_history(redo_history,&redo_count);
    restore_board(undo_history[--undo_count]);
    save();
}
static void redo_move(void) {
    if(!redo_count)return;
    push_history(undo_history,&undo_count);
    restore_board(redo_history[--redo_count]);
    save();
}

static void clear(uint16_t color) {
    picross::platform::clear(color);
}
static void rect(int x,int y,int w,int h,uint16_t color) {
    picross::platform::rect(x,y,w,h,color);
}
static void frame(int x,int y,int w,int h,uint16_t c) {
    rect(x,y,w,1,c); rect(x,y+h-1,w,1,c);
    rect(x,y,1,h,c); rect(x+w-1,y,1,h,c);
}
static void text(int x,int y,const char *value,uint16_t color,int scale) {
    (void)scale;
    picross::platform::text(x,y,value,color);
}
static void number(int x,int y,int value,uint16_t color) {
    picross::platform::number(x,y,value,color);
}
static uint32_t player_row(int row) {
    uint32_t bits=0;
    for(int col=0;col<grid_size;col++)
        if(board[row][col]==MARKED)bits|=(uint32_t)(1u<<(grid_size-1-col));
    return bits;
}
static uint32_t player_column(int col) {
    uint32_t bits=0;
    for(int row=0;row<grid_size;row++)
        if(board[row][col]==MARKED)bits|=(uint32_t)(1u<<(grid_size-1-row));
    return bits;
}
static int progress_percent(void) {
    int resolved=0;
    for(int row=0;row<grid_size;row++)
        for(int col=0;col<grid_size;col++)
            if(board[row][col]!=UNKNOWN)resolved++;
    return resolved*100/(grid_size*grid_size);
}
static int cell_size(void) {
    return BOARD_PIXELS / grid_size;
}
static void draw_clues(void) {
    int cell = cell_size();
    for(int row=0;row<grid_size;row++){
        int x=GRID_X-5-row_counts[row]*7;
        int y=GRID_Y+row*cell+(cell-5)/2;
        bool solved=picross::core::picross_line_matches(player_row(row),grid_size,
                                         row_clues[row],row_counts[row]);
        uint16_t color=row==cy?GOLD:(solved?GREEN:TEXT);
        for(int i=0;i<row_counts[row];i++){
            number(x,y,row_clues[row][i],color);
            x+=7;
        }
    }
    for(int col=0;col<grid_size;col++){
        int count=col_counts[col];
        int y=GRID_Y-count*6-2;
        bool solved=picross::core::picross_line_matches(player_column(col),grid_size,
                                         col_clues[col],col_counts[col]);
        uint16_t color=col==cx?GOLD:(solved?GREEN:TEXT);
        for(int i=0;i<count;i++)
            number(GRID_X+col*cell+(cell-3)/2,y+i*6,col_clues[col][i],color);
    }
}
static void draw_panel(int x, int y, int width, int height, int type, int border) {
    picross::platform::panel(x, y, width, height, type, border);
}
static void draw_banner(int x,int y) {
    picross::platform::banner(x,y);
}
static void draw_board(void) {
    bool row_solved[MAX_GRID], col_solved[MAX_GRID];
    for(int i=0;i<grid_size;i++) {
        row_solved[i]=picross::core::picross_line_matches(player_row(i),grid_size,row_clues[i],row_counts[i]);
        col_solved[i]=picross::core::picross_line_matches(player_column(i),grid_size,col_clues[i],col_counts[i]);
    }
    picross::platform::draw_board(GRID_X, GRID_Y, BOARD_PIXELS, grid_size, MAX_GRID, cx, cy,
                              (const uint8_t *)board, row_solved, col_solved,
                              error_x, error_y, picross_cell_filledBitmap,
                              picross_cell_filled_solvedBitmap, picross_cell_crossBitmap,
                              picross_cell_cross_errorBitmap, LINE, STONE, PANEL,
                              RGB(255,0,255));
}
static void draw_game(void) {
    picross::platform::text_begin();
    picross::platform::hide_panels();
    /* Remove a possible pause/victory panel without clearing the whole frame. */
    rect(43,58,154,46,BG);
    rect(0,0,WIDTH,12,PANEL);
    frame(0,0,WIDTH,12,LINE);
    text(7,3,"THE FORGE",GOLD,1);
    text(65,3,"PROG",MUTED,1);
    number(85,3,progress_percent(),GOLD);
    text(99,3,"%",GOLD,1);
    text(160,3,"FLOOR",TEXT,1);
    number(190,3,completed+1,GOLD);

    draw_panel(96,53,98,98,PANEL_STONE,23);
    draw_clues();
    draw_board();

    rect(5,145,230,13,PANEL);
    frame(5,145,230,13,LINE);
    text(9,149,"L UNDO R REDO",TEXT,1);
    text(68,149,"A FILL B CROSS",TEXT,1);
    text(180,149,"ERR",MUTED,1);
    number(204,149,mistakes,GOLD);
}
static void draw_title(void) {
    picross::platform::text_begin();
    clear(BG);
    draw_panel(18,18,204,126,PANEL_STONE,23);
    text(69,25,"DWARF PICROSS",GOLD,2);
    draw_banner(48,39);
    rect(40,93,160,1,LINE);
    text(35,100,"GRID",TEXT,1);
    draw_panel(97,95,50,17,PANEL_BRONZE,6);
    number(101,101,grid_size,GOLD);
    text(35,116,"RANK",TEXT,1);
    draw_panel(97,111,75,17,PANEL_IRON,6);
    if(difficulty==picross::core::Difficulty::easy)text(101,116,"EASY",GREEN,1);
    else if(difficulty==picross::core::Difficulty::medium)text(101,116,"MEDIUM",GREEN,1);
    else text(101,116,"HARD",GREEN,1);
    draw_panel(58,128,124,18,PANEL_GOLD,6);
    text(68,134,"START TO FORGE",RGB(69,26,3),1);
    if(saved)text(40,150,"A CONTINUE LEFT RIGHT SIZE UP DOWN RANK",MUTED,1);
    else text(48,150,"LEFT RIGHT SIZE UP DOWN RANK",MUTED,1);
}
static void draw_overlay(const char *heading,const char *hint) {
    draw_game();
    draw_panel(43,58,154,46,PANEL_GOLD,14);
    frame(43,58,154,46,GOLD);
    text(81,67,heading,GREEN,2);text(64,88,hint,TEXT,1);
}
static bool complete(void) {
    for(int row=0;row<grid_size;row++)
        if(!picross::core::picross_line_matches(player_row(row),grid_size,row_clues[row],row_counts[row]))
            return false;
    for(int col=0;col<grid_size;col++)
        if(!picross::core::picross_line_matches(player_column(col),grid_size,col_clues[col],col_counts[col]))
            return false;
    return true;
}
static void save(void) {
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
static void load(void) {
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
static void reset_board(void) {
    for(int row=0;row<grid_size;row++)
        for(int col=0;col<grid_size;col++)board[row][col]=UNKNOWN;
    cx=cy=mistakes=0;save();
}
static void prepare_puzzle(void) {
    uint32_t seed = 0x50494352u + (uint32_t)completed * 7919u + grid_size * 31u + (uint32_t)difficulty * 997u;
    if(!picross::core::picross_generate_puzzle(grid_size, seed, difficulty, puzzle)) return;
    picross::core::picross_extract_clues(puzzle, grid_size, row_counts, row_clues,
                          col_counts, col_clues);
}
static void next_puzzle(void) {
    clear_history();
    completed++;
    prepare_puzzle();
    reset_board();
    screen=PLAY;
}
static void mark_completed_lines(void) {
    for(int row=0;row<grid_size;row++) {
        if(!picross::core::picross_line_matches(player_row(row),grid_size,
                                 row_clues[row],row_counts[row])) continue;
        for(int col=0;col<grid_size;col++)
            if(board[row][col]==UNKNOWN)board[row][col]=EMPTY;
    }
    for(int col=0;col<grid_size;col++) {
        if(!picross::core::picross_line_matches(player_column(col),grid_size,
                                 col_clues[col],col_counts[col])) continue;
        for(int row=0;row<grid_size;row++)
            if(board[row][col]==UNKNOWN)board[row][col]=EMPTY;
    }
}
static void input_game(uint16_t keys) {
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
        if(keys&KEY_A) {
            if(previous==UNKNOWN) {
                if(!(puzzle[cy]&(1u<<(grid_size-1-cx)))) {
                    board[cy][cx]=EMPTY;
                    mistakes++;
                    error_x=cx;error_y=cy;
                } else board[cy][cx]=MARKED;
            }
        } else if(previous!=EMPTY) board[cy][cx]=EMPTY;
        if(board[cy][cx]!=previous) {
            push_snapshot(undo_history,&undo_count,before);
            redo_count=0;
        }
    }
    if(keys&KEY_START)screen=PAUSE;
    if(keys&KEY_SELECT){clear_history();reset_board();}
    mark_completed_lines();
    if(complete())screen=WIN;
    save();
}
int main(void) {
    bool redraw = true;
    picross::platform::init();
    picross::save::read(save_data);
    load();
    prepare_puzzle();

    while(1) {
        picross::platform::update();
        uint16_t keys=picross::platform::keys_down();
        Screen previous_screen=screen;

        switch(screen) {
        case TITLE:
            if(keys&KEY_LEFT)size_index=(size_index+3)%4;
            if(keys&KEY_RIGHT)size_index=(size_index+1)%4;
            if(keys&(KEY_LEFT|KEY_RIGHT)) {
                grid_size=grid_sizes[size_index];
                prepare_puzzle();
            }
            if(keys&KEY_UP) {
                difficulty=static_cast<picross::core::Difficulty>((static_cast<uint8_t>(difficulty)+2)%3);
                prepare_puzzle();
            }
            if(keys&KEY_DOWN) {
                difficulty=static_cast<picross::core::Difficulty>((static_cast<uint8_t>(difficulty)+1)%3);
                prepare_puzzle();
            }
            if((keys&KEY_A)&&saved) {
                clear_history();
                load();
                prepare_puzzle();
                screen=PLAY;
            }
            if(keys&KEY_START) {
                clear_history();
                grid_size=grid_sizes[size_index];
                prepare_puzzle();
                reset_board();
                screen=PLAY;
            }
            if(keys)redraw=true;
            break;
        case PLAY:
            if(keys) {
                input_game(keys);
                redraw=true;
            }
            break;
        case PAUSE:
            if(keys&KEY_START)screen=PLAY;
            if(keys&KEY_B)screen=TITLE;
            break;
        case WIN:
            if(keys&(KEY_START|KEY_A))next_puzzle();
            if(keys&KEY_B)screen=TITLE;
            break;
        }

        if(screen!=previous_screen)redraw=true;
        if(redraw) {
            switch(screen) {
            case TITLE: draw_title(); break;
            case PLAY:
                if(previous_screen==TITLE)clear(BG);
                draw_game();
                break;
            case PAUSE: draw_overlay("PAUSED","START RESUME"); break;
            case WIN: draw_overlay("WELL DONE","START NEXT FLOOR"); break;
            }
            redraw=false;
        }
    }
    return 0;
}
