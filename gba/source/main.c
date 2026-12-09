#include <gba.h>
#include <stdint.h>
#include <stdbool.h>
#include "picross.h"
#include "picross_rust.h"
#include "picross_butano.h"
#include "picross_cell_filled.h"
#include "picross_cell_filled_solved.h"
#include "picross_cell_cross.h"
#include "picross_cell_cross_error.h"
#include "dwarf_ui_assets.h"

#define WIDTH 240
#define HEIGHT 160
#define FRAMEBUFFER ((volatile uint16_t *)0x06000000)
#define SAVE_MEMORY ((volatile uint8_t *)0x0E000000)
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
#define CURSOR RGB(255,236,128)
#define GREEN RGB(103,169,105)

typedef enum { UNKNOWN, MARKED, EMPTY } Cell;
typedef enum { TITLE, PLAY, PAUSE, WIN } Screen;

static const uint8_t grid_sizes[] = {5, 10, 15, 20};
static uint8_t size_index = 1;
static uint8_t grid_size = 10;
static PicrossDifficulty difficulty = PICROSS_MEDIUM;
static uint32_t puzzle[MAX_GRID];
static const uint8_t font[36][5] = {
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},
    {5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},
    {7,5,7,5,7},{7,5,7,1,7},
    {7,5,7,5,5},{6,5,6,5,6},{7,4,4,4,7},{6,5,5,5,6},
    {7,4,6,4,7},{7,4,6,4,4},{7,4,5,5,7},{5,5,7,5,5},
    {7,2,2,2,7},{1,1,1,5,7},{5,5,6,5,5},{4,4,4,4,7},
    {5,7,7,5,5},{5,7,7,7,5},{7,5,5,5,7},{7,5,7,4,4},
    {7,5,5,7,1},{7,5,7,6,5},{7,4,7,1,7},{7,2,2,2,2},
    {5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},
    {5,5,2,2,2},{7,1,2,4,7}
};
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
    for (int i=0;i<WIDTH*HEIGHT;i++) FRAMEBUFFER[i]=color;
}
static void rect(int x,int y,int w,int h,uint16_t color) {
    if(w<=0||h<=0)return;
    for(int j=0;j<h;j++) for(int i=0;i<w;i++)
        if(x+i>=0&&x+i<WIDTH&&y+j>=0&&y+j<HEIGHT)
            FRAMEBUFFER[(y+j)*WIDTH+x+i]=color;
}
static void frame(int x,int y,int w,int h,uint16_t c) {
    rect(x,y,w,1,c); rect(x,y+h-1,w,1,c);
    rect(x,y,1,h,c); rect(x+w-1,y,1,h,c);
}
static int glyph(char c) {
    if(c>='0'&&c<='9')return c-'0';
    if(c>='A'&&c<='Z')return 10+c-'A';
    return -1;
}
static void text(int x,int y,const char *s,uint16_t color,int scale) {
    while(*s) {
        int g=glyph(*s++);
        if(g>=0) for(int j=0;j<5;j++) for(int i=0;i<3;i++)
            if(font[g][j]&(1u<<(2-i)))rect(x+i*scale,y+j*scale,scale,scale,color);
        x+=4*scale;
    }
}
static void number(int x,int y,int n,uint16_t color) {
    char digits[8];int count=0;
    if(n==0)digits[count++]='0';
    while(n>0&&count<7){digits[count++]=(char)('0'+n%10);n/=10;}
    for(int i=count-1;i>=0;i--){char s[2]={digits[i],0};text(x,y,s,color,1);x+=4;}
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
        bool solved=picross_rs_line_matches(player_row(row),grid_size,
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
        bool solved=picross_rs_line_matches(player_column(col),grid_size,
                                         col_clues[col],col_counts[col]);
        uint16_t color=col==cx?GOLD:(solved?GREEN:TEXT);
        for(int i=0;i<count;i++)
            number(GRID_X+col*cell+(cell-3)/2,y+i*6,col_clues[col][i],color);
    }
}
static int slice_coord(int pos,int length,int border) {
    if(pos<border)return pos;
    if(pos>=length-border)return 96-(length-pos);
    return border+(pos-border)*(96-2*border)/(length-2*border);
}
static void draw_nine_slice(int x,int y,int width,int height,
                            const uint16_t *pixels,int border) {
    for(int dy=0;dy<height;dy++) {
        int sy=slice_coord(dy,height,border);
        for(int dx=0;dx<width;dx++) {
            int sx=slice_coord(dx,width,border);
            uint16_t color=pixels[sy*96+sx];
            if(color!=RGB(255,0,255) &&
               x+dx>=0 && x+dx<WIDTH && y+dy>=0 && y+dy<HEIGHT)
                FRAMEBUFFER[(y+dy)*WIDTH+x+dx]=color;
        }
    }
}
static void draw_asset(int x, int y, int width, int height,
                       const uint16_t *pixels) {
    for(int dy=0;dy<height;dy++) {
        int sy=dy*96/height;
        for(int dx=0;dx<width;dx++) {
            uint16_t color=pixels[sy*96+dx*96/width];
            if(color!=RGB(255,0,255))
                FRAMEBUFFER[(y+dy)*WIDTH+x+dx]=color;
        }
    }
}
static void draw_banner(int x,int y) {
    for(int dy=0;dy<54;dy++)for(int dx=0;dx<144;dx++) {
        uint16_t color=dwarf_forge_bannerBitmap[dy*144+dx];
        if(color!=RGB(255,0,255) &&
           x+dx>=0 && x+dx<WIDTH && y+dy>=0 && y+dy<HEIGHT)
            FRAMEBUFFER[(y+dy)*WIDTH+x+dx]=color;
    }
}
static void draw_board(void) {
    int cell=cell_size();
    bool row_solved[MAX_GRID], col_solved[MAX_GRID];
    for(int i=0;i<grid_size;i++) {
        row_solved[i]=picross_rs_line_matches(player_row(i),grid_size,row_clues[i],row_counts[i]);
        col_solved[i]=picross_rs_line_matches(player_column(i),grid_size,col_clues[i],col_counts[i]);
    }
    rect(GRID_X-1,GRID_Y-1,BOARD_PIXELS+2,BOARD_PIXELS+2,LINE);
    rect(GRID_X,GRID_Y,BOARD_PIXELS,BOARD_PIXELS,STONE);
    for(int row=0;row<grid_size;row++)for(int col=0;col<grid_size;col++){
        int x=GRID_X+col*cell+1,y=GRID_Y+row*cell+1;
        int width=cell-1,height=cell-1;
        rect(x,y,width,height,PANEL);
        if(board[row][col]==MARKED) {
            const uint16_t *sprite=(row_solved[row]&&col_solved[col])
                ? picross_cell_filled_solvedBitmap : picross_cell_filledBitmap;
            draw_asset(x,y,width,height,sprite);
        } else if(board[row][col]==EMPTY) {
            const uint16_t *sprite=(error_x==col&&error_y==row)
                ? picross_cell_cross_errorBitmap : picross_cell_crossBitmap;
            draw_asset(x,y,width,height,sprite);
        }
    }
    frame(GRID_X+cx*cell,GRID_Y+cy*cell,cell,cell,CURSOR);
}
static void draw_game(void) {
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

    draw_nine_slice(96,53,98,98,dwarf_stone_panelBitmap,23);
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
    clear(BG);
    draw_nine_slice(18,18,204,126,dwarf_stone_panelBitmap,23);
    text(69,25,"DWARF PICROSS",GOLD,2);
    draw_banner(48,39);
    rect(40,93,160,1,LINE);
    text(35,100,"GRID",TEXT,1);
    draw_nine_slice(97,95,50,17,dwarf_bronze_activeBitmap,6);
    number(101,101,grid_size,GOLD);
    text(35,116,"RANK",TEXT,1);
    draw_nine_slice(97,111,75,17,dwarf_iron_buttonBitmap,6);
    if(difficulty==PICROSS_EASY)text(101,116,"EASY",GREEN,1);
    else if(difficulty==PICROSS_MEDIUM)text(101,116,"MEDIUM",GREEN,1);
    else text(101,116,"HARD",GREEN,1);
    draw_nine_slice(58,128,124,18,dwarf_gold_buttonBitmap,6);
    text(68,134,"START TO FORGE",RGB(69,26,3),1);
    if(saved)text(40,150,"A CONTINUE LEFT RIGHT SIZE UP DOWN RANK",MUTED,1);
    else text(48,150,"LEFT RIGHT SIZE UP DOWN RANK",MUTED,1);
}
static void draw_overlay(const char *heading,const char *hint) {
    draw_game();
    draw_nine_slice(43,58,154,46,dwarf_gold_buttonBitmap,14);
    frame(43,58,154,46,GOLD);
    text(81,67,heading,GREEN,2);text(64,88,hint,TEXT,1);
}
static bool complete(void) {
    for(int row=0;row<grid_size;row++)
        if(!picross_rs_line_matches(player_row(row),grid_size,row_clues[row],row_counts[row]))
            return false;
    for(int col=0;col<grid_size;col++)
        if(!picross_rs_line_matches(player_column(col),grid_size,col_clues[col],col_counts[col]))
            return false;
    return true;
}
static void save(void) {
    SAVE_MEMORY[0]=SAVE_MAGIC;
    SAVE_MEMORY[1]=(uint8_t)completed;
    SAVE_MEMORY[2]=(uint8_t)mistakes;
    SAVE_MEMORY[3]=grid_size;
    SAVE_MEMORY[4]=(uint8_t)difficulty;
    for(int row=0;row<grid_size;row++)for(int col=0;col<grid_size;col++){
        int index=row*grid_size+col;
        int offset=5+index/4,shift=(index%4)*2;
        uint8_t value=SAVE_MEMORY[offset];
        SAVE_MEMORY[offset]=(uint8_t)((value&~(3u<<shift))|((uint8_t)board[row][col]<<shift));
    }
    saved=true;
}
static void load(void) {
    if(SAVE_MEMORY[0]!=SAVE_MAGIC)return;
    uint8_t stored_size=SAVE_MEMORY[3];
    uint8_t stored_difficulty=SAVE_MEMORY[4];
    if(stored_difficulty>PICROSS_HARD)return;
    for(size_index=0;size_index<sizeof(grid_sizes);size_index++)
        if(grid_sizes[size_index]==stored_size)break;
    if(size_index>=sizeof(grid_sizes))return;
    grid_size=stored_size;
    difficulty=(PicrossDifficulty)stored_difficulty;
    saved=true;completed=SAVE_MEMORY[1];mistakes=SAVE_MEMORY[2];
    for(int row=0;row<grid_size;row++)for(int col=0;col<grid_size;col++){
        int index=row*grid_size+col;
        int offset=5+index/4,shift=(index%4)*2;
        board[row][col]=(Cell)((SAVE_MEMORY[offset]>>shift)&3);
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
    picross_rs_prepare_puzzle(grid_size, seed, (uint8_t)difficulty, puzzle,
                              row_counts, row_clues, col_counts, col_clues);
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
        if(!picross_rs_line_matches(player_row(row),grid_size,
                                 row_clues[row],row_counts[row])) continue;
        for(int col=0;col<grid_size;col++)
            if(board[row][col]==UNKNOWN)board[row][col]=EMPTY;
    }
    for(int col=0;col<grid_size;col++) {
        if(!picross_rs_line_matches(player_column(col),grid_size,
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
    picross_butano_init();
    SetMode(MODE_3|BG2_ENABLE);
    load();
    prepare_puzzle();

    while(1) {
        picross_butano_update();
        scanKeys();
        uint16_t keys=keysDown();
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
                difficulty=(PicrossDifficulty)((difficulty+2)%3);
                prepare_puzzle();
            }
            if(keys&KEY_DOWN) {
                difficulty=(PicrossDifficulty)((difficulty+1)%3);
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
