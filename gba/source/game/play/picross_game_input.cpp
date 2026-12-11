#include <stdint.h>
#include <stdbool.h>
#include "picross_game.h"
#include "picross_butano.h"

void PicrossGame::input_game(uint16_t keys) {
    if(keys&KEY_UP){cy=picross::core::picross_move_cursor(cy,grid_size,-1);error_x=error_y=-1;cursor_dirty=true;}
    if(keys&KEY_DOWN){cy=picross::core::picross_move_cursor(cy,grid_size,1);error_x=error_y=-1;cursor_dirty=true;}
    if(keys&KEY_LEFT){cx=picross::core::picross_move_cursor(cx,grid_size,-1);error_x=error_y=-1;cursor_dirty=true;}
    if(keys&KEY_RIGHT){cx=picross::core::picross_move_cursor(cx,grid_size,1);error_x=error_y=-1;cursor_dirty=true;}
    if(keys&KEY_L)undo_move();
    if(keys&KEY_R)redo_move();
    if((keys&(KEY_A|KEY_B)) && !(keys&KEY_SELECT)) {
        uint8_t before[MAX_GRID][MAX_GRID]={{0}};
        for(int row=0;row<grid_size;row++)
            for(int col=0;col<grid_size;col++)
                before[row][col]=(uint8_t)board[row][col];
        picross::core::CellActionResult result = picross::core::picross_apply_cell_action(
            &board[cy][cx], (keys & KEY_A) != 0,
            picross::core::picross_solution_cell(puzzle[cy], grid_size, cx),
            UNKNOWN, MARKED, EMPTY);
        if(result == picross::core::CellActionResult::mistake) {
            mistakes++;
            board_dirty = true;
            error_x=cx;error_y=cy;
            if(campaign_active) {
                bool defeated = false;
                picross::core::picross_campaign_apply_mistakes(&campaign_run, 1, &defeated);
                if(defeated) {
                    campaign_active = false;
                    screen = SCREEN_CAMPAIGN;
                }
            }
        }
        if(result != picross::core::CellActionResult::unchanged) {
            board_dirty = true;
            picross::core::picross_history_push((uint8_t *)undo_history, &undo_count,
                HISTORY_LIMIT, (const uint8_t *)before, grid_size, MAX_GRID);
            redo_count=0;
        }
    }
    if(keys&KEY_START)screen=SCREEN_PAUSE;
    if((keys&KEY_SELECT) && (keys&KEY_B)) {clear_history();reset_board();}
    else if(keys&KEY_SELECT) use_hint();
    mark_completed_lines();
    if(complete()) {
        if(campaign_active) {
            if(picross::core::picross_campaign_complete_floor(&campaign_profile, &campaign_run,
                grid_size, difficulty, &campaign_reward)) {
                record_win();
                screen = SCREEN_WIN;
            }
        } else {
            record_win();
            screen=SCREEN_WIN;
        }
    }
    if(board_dirty) { cursor_dirty = true; }
    save();
}
