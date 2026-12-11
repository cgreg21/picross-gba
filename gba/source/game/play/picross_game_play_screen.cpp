#include "picross_game.h"
#include "picross_butano.h"
#include "picross_skin.h"

namespace bt = picross::butano;
namespace core = picross::core;

void PicrossGame::draw_play()
{
    picross::skin::backdrop();
    compute_layout();
    draw_hud();
    draw_board();
    if(prestart == PRESTART_CHOICE)
    {
        draw_prestart();
    }
}

void PicrossGame::input_play()
{
    if(prestart != PRESTART_NONE)
    {
        // The timer waits until the start help is over.
        input_prestart();
        return;
    }

    ++frames;
    if(pressed & KEY_START)
    {
        stroke = STROKE_NONE;
        save();
        show(PAUSE);
        return;
    }

    // A stroke lasts while its button is held.
    if(stroke != STROKE_NONE && ! (held & stroke_key))
    {
        stroke = STROKE_NONE;
    }

    if(pressed & KEY_L)
    {
        step_history(false);
    }
    else if(pressed & KEY_R)
    {
        step_history(true);
    }
    else if(pressed & KEY_SELECT)
    {
        use_hint();
    }
    else if(stroke == STROKE_NONE && (pressed & (KEY_A | KEY_B)))
    {
        begin_stroke(pressed & KEY_A ? KEY_A : KEY_B);
    }

    if(screen != PLAY)
    {
        return;
    }

    if(moves)
    {
        move_cursor();
    }

    if(screen == PLAY)
    {
        draw_timer();
    }
}

void PicrossGame::move_cursor()
{
    int dx = moves & KEY_RIGHT ? 1 : moves & KEY_LEFT ? -1 : 0;
    int dy = moves & KEY_DOWN ? 1 : moves & KEY_UP ? -1 : 0;
    if(stroke != STROKE_NONE)
    {
        // Strokes stop at the edges instead of wrapping around.
        int x = cursor_x + dx;
        int y = cursor_y + dy;
        dx = x < 0 || x >= grid_size ? 0 : dx;
        dy = y < 0 || y >= grid_size ? 0 : dy;
        if(! dx && ! dy)
        {
            return;
        }

        cursor_x = static_cast<uint8_t>(cursor_x + dx);
        cursor_y = static_cast<uint8_t>(cursor_y + dy);
        apply_stroke();
    }
    else
    {
        cursor_x = core::picross_move_cursor(cursor_x, grid_size, static_cast<int8_t>(dx));
        cursor_y = core::picross_move_cursor(cursor_y, grid_size, static_cast<int8_t>(dy));
    }

    if(screen == PLAY)
    {
        refresh_board(false);
    }
}
