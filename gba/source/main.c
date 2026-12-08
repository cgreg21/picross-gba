#include <gba.h>
#include <stdint.h>
#include <stdbool.h>
#include "picross.h"

#define WIDTH 240
#define HEIGHT 160
#define FRAMEBUFFER ((volatile uint16_t *)0x06000000)
#define SAVE_MEMORY ((volatile uint8_t *)0x0E000000)
#define SAVE_MAGIC 0x4B
#define GRID 10
#define CELL 9
#define GRID_X 78
#define GRID_Y 48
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

static const uint16_t puzzle[GRID] = {
    0x0180,0x03C0,0x07E0,0x0FF0,0x1FF8,
    0x3FFC,0x7FFE,0x7FFE,0x3FFC,0x1FF8
};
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
static Cell board[GRID][GRID];
static Screen screen = TITLE;
static int cx, cy, mistakes, completed;
static bool saved;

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
static uint32_t column(int col) {
    uint32_t bits=0;
    for(int row=0;row<GRID;row++)
        if(puzzle[row]&(1u<<(GRID-1-col)))bits|=(uint32_t)(1u<<(GRID-1-row));
    return bits;
}
static uint32_t player_row(int row) {
    uint32_t bits=0;
    for(int col=0;col<GRID;col++)
        if(board[row][col]==MARKED)bits|=(uint32_t)(1u<<(GRID-1-col));
    return bits;
}
static uint32_t player_column(int col) {
    uint32_t bits=0;
    for(int row=0;row<GRID;row++)
        if(board[row][col]==MARKED)bits|=(uint32_t)(1u<<(GRID-1-row));
    return bits;
}
static bool line_matches_puzzle(uint32_t player, uint32_t target) {
    uint8_t expected[PICROSS_MAX_SIZE], actual[PICROSS_MAX_SIZE];
    uint8_t expected_count=picross_compute_clues(target,GRID,expected);
    return picross_line_matches(player,GRID,expected,expected_count) &&
           picross_compute_clues(player,GRID,actual)==expected_count;
}
static void draw_clues(void) {
    uint8_t values[PICROSS_MAX_SIZE];
    for(int row=0;row<GRID;row++){
        int n=picross_compute_clues(puzzle[row],GRID,values),x=43;
        for(int i=0;i<n;i++){number(x,GRID_Y+row*CELL+2,values[i],TEXT);x+=7;}
    }
    for(int col=0;col<GRID;col++){
        int n=picross_compute_clues(column(col),GRID,values),y=GRID_Y-n*6-2;
        for(int i=0;i<n;i++)number(GRID_X+col*CELL+2,y+i*6,values[i],TEXT);
    }
}
static void draw_board(void) {
    rect(GRID_X-2,GRID_Y-2,GRID*CELL+4,GRID*CELL+4,LINE);
    rect(GRID_X,GRID_Y,GRID*CELL,GRID*CELL,STONE);
    for(int row=0;row<GRID;row++)for(int col=0;col<GRID;col++){
        int x=GRID_X+col*CELL+1,y=GRID_Y+row*CELL+1;
        rect(x,y,CELL-2,CELL-2,PANEL);
        if(board[row][col]==MARKED){
            rect(x+1,y+1,CELL-4,CELL-4,FILLED);
            rect(x+2,y+2,2,2,GOLD);
        }else if(board[row][col]==EMPTY){
            for(int k=1;k<CELL-2;k++){
                rect(x+k,y+k,1,1,CROSSED);
                rect(x+CELL-3-k,y+k,1,1,CROSSED);
            }
        }
    }
    frame(GRID_X+cx*CELL,GRID_Y+cy*CELL,CELL,CELL,CURSOR);
}
static void draw_game(void) {
    clear(BG);rect(0,0,WIDTH,12,PANEL);
    text(7,3,"PICROSS",GOLD,1);text(177,3,"MINE 01",TEXT,1);
    draw_clues();draw_board();rect(5,145,230,13,PANEL);
    text(9,149,"A FILL B CROSS START MENU",TEXT,1);
    number(216,149,mistakes,GOLD);
}
static void draw_title(void) {
    clear(BG);rect(18,19,204,121,PANEL);frame(18,19,204,121,LINE);
    text(69,37,"DWARF PICROSS",GOLD,2);
    text(65,63,"THE FORGE OF LOGIC",TEXT,1);
    rect(48,84,144,1,LINE);text(62,101,"PRESS START",GREEN,1);
    text(72,119,"A NEW ADVENTURE",MUTED,1);
}
static void draw_overlay(const char *heading,const char *hint) {
    draw_game();rect(43,58,154,46,PANEL);frame(43,58,154,46,GOLD);
    text(81,67,heading,GREEN,2);text(64,88,hint,TEXT,1);
}
static bool complete(void) {
    uint8_t clues[PICROSS_MAX_SIZE];
    for(int row=0;row<GRID;row++){
        uint8_t count=picross_compute_clues(puzzle[row],GRID,clues);
        if(!picross_line_matches(player_row(row),GRID,clues,count))return false;
    }
    for(int col=0;col<GRID;col++){
        uint8_t count=picross_compute_clues(column(col),GRID,clues);
        if(!picross_line_matches(player_column(col),GRID,clues,count))return false;
    }
    return true;
}
static void save(void) {
    SAVE_MEMORY[0]=SAVE_MAGIC;SAVE_MEMORY[1]=(uint8_t)completed;SAVE_MEMORY[2]=(uint8_t)mistakes;
    for(int row=0;row<GRID;row++)for(int col=0;col<GRID;col++){
        int offset=3+row*3+col/4,shift=(col%4)*2;
        uint8_t value=SAVE_MEMORY[offset];
        SAVE_MEMORY[offset]=(uint8_t)((value&~(3u<<shift))|((uint8_t)board[row][col]<<shift));
    }
    saved=true;
}
static void load(void) {
    if(SAVE_MEMORY[0]!=SAVE_MAGIC)return;
    saved=true;completed=SAVE_MEMORY[1];mistakes=SAVE_MEMORY[2];
    for(int row=0;row<GRID;row++)for(int col=0;col<GRID;col++){
        int offset=3+row*3+col/4,shift=(col%4)*2;
        board[row][col]=(Cell)((SAVE_MEMORY[offset]>>shift)&3);
        if(board[row][col]>EMPTY)board[row][col]=UNKNOWN;
    }
}
static void reset_board(void) {
    for(int row=0;row<GRID;row++)for(int col=0;col<GRID;col++)board[row][col]=UNKNOWN;
    cx=cy=mistakes=0;save();
}
static void next_puzzle(void) {
    completed++;reset_board();screen=PLAY;
}
static void input_game(uint16_t keys) {
    if(keys&KEY_UP)cy=(cy+GRID-1)%GRID;
    if(keys&KEY_DOWN)cy=(cy+1)%GRID;
    if(keys&KEY_LEFT)cx=(cx+GRID-1)%GRID;
    if(keys&KEY_RIGHT)cx=(cx+1)%GRID;
    if(keys&KEY_A)board[cy][cx]=MARKED;
    if(keys&KEY_B)board[cy][cx]=EMPTY;
    if(keys&KEY_START)screen=PAUSE;
    if(keys&KEY_SELECT)reset_board();
    if(complete())screen=WIN;
    save();
}
int main(void) {
    irqInit();irqEnable(IRQ_VBLANK);SetMode(MODE_3|BG2_ENABLE);load();
    while(1){
        VBlankIntrWait();uint16_t keys=keysDown();
        switch(screen){
        case TITLE:
            draw_title();
            if(keys&KEY_START){screen=PLAY;if(!saved)reset_board();}
            break;
        case PLAY:input_game(keys);draw_game();break;
        case PAUSE:
            draw_overlay("PAUSED","START RESUME");
            if(keys&KEY_START)screen=PLAY;
            if(keys&KEY_B)screen=TITLE;
            break;
        case WIN:
            draw_overlay("WELL DONE","START NEXT FLOOR");
            if(keys&(KEY_START|KEY_A))next_puzzle();
            if(keys&KEY_B)screen=TITLE;
            break;
        }
    }
    return 0;
}
