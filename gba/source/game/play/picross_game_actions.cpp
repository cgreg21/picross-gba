#include <string.h>
#include "picross_game.h"
#include "picross_butano.h"

namespace core = picross::core;

void PicrossGame::begin_stroke(uint16_t key)
{
    uint8_t cell = board[cursor_y][cursor_x];
    bool error = errors[cursor_y] & (1u << cursor_x);
    if(key == KEY_A)
    {
        stroke = STROKE_FILL;
    }
    else if(cell == EMPTY)
    {
        // Crosses left by wrong fills stay: they mark a mistake.
        if(error)
        {
            return;
        }

        stroke = STROKE_UNCROSS;
    }
    else
    {
        stroke = STROKE_CROSS;
    }

    stroke_key = key;
    stroke_pushed = false;
    apply_stroke();
}

void PicrossGame::apply_stroke()
{
    uint8_t& cell = board[cursor_y][cursor_x];
    uint32_t bit = 1u << cursor_x;
    bool mistake = false;
    uint8_t next = cell;

    switch(stroke)
    {

    case STROKE_FILL:
        if(cell != UNKNOWN)
        {
            return;
        }

        mistake = ! core::picross_solution_cell(solution[cursor_y], grid_size, cursor_x);
        next = mistake ? EMPTY : MARKED;
        break;

    case STROKE_CROSS:
        if(cell != UNKNOWN)
        {
            return;
        }

        next = EMPTY;
        break;

    case STROKE_UNCROSS:
        if(cell != EMPTY || (errors[cursor_y] & bit))
        {
            return;
        }

        next = UNKNOWN;
        break;

    default:
        return;
    }

    if(! stroke_pushed)
    {
        push_undo();
        stroke_pushed = true;
    }

    cell = next;
    if(mistake)
    {
        sfx(picross::audio::SOUND_ERROR);
        errors[cursor_y] |= bit;
        if(mistakes < 255)
        {
            ++mistakes;
        }

        stroke = STROKE_NONE;
        if(mode == RUN)
        {
            core::picross_campaign_apply_mistakes(&expedition, 1, &defeated);
        }
    }
    else
    {
        sfx(next == MARKED ? picross::audio::SOUND_FILL : picross::audio::SOUND_CROSS);
    }

    after_change();
}

void PicrossGame::push_undo()
{
    core::picross_history_push(&undo_stack[0][0][0], &undo_count, HISTORY, &board[0][0], grid_size, MAX);
    redo_count = 0;
}

void PicrossGame::step_history(bool forward)
{
    uint8_t* from = forward ? &redo_stack[0][0][0] : &undo_stack[0][0][0];
    uint8_t* to = forward ? &undo_stack[0][0][0] : &redo_stack[0][0][0];
    uint8_t* from_count = forward ? &redo_count : &undo_count;
    uint8_t* to_count = forward ? &undo_count : &redo_count;
    if(! *from_count)
    {
        return;
    }

    stroke = STROKE_NONE;
    core::picross_history_push(to, to_count, HISTORY, &board[0][0], grid_size, MAX);
    core::picross_history_pop(from, from_count, HISTORY, &board[0][0], grid_size, MAX);
    sfx(picross::audio::SOUND_MOVE);

    // Mistakes are permanent: their crosses survive undo and redo.
    for(int row = 0; row < grid_size; ++row)
    {
        for(int col = 0; col < grid_size; ++col)
        {
            if(errors[row] & (1u << col))
            {
                board[row][col] = EMPTY;
            }
        }
    }

    after_change();
}

void PicrossGame::use_hint()
{
    if(mode == RUN && ! expedition.free_hints)
    {
        return;
    }

    core::HintResult hint{};
    if(! core::picross_find_smart_hint(&board[0][0], solution, grid_size, MAX, row_counts, row_clues,
            col_counts, col_clues, UNKNOWN, MARKED, EMPTY, static_cast<uint8_t>(ticks), &hint))
    {
        return;
    }

    if(mode == RUN)
    {
        --expedition.free_hints;
    }

    if(hints < 255)
    {
        ++hints;
    }

    stroke = STROKE_NONE;
    push_undo();
    sfx(picross::audio::SOUND_HINT);
    board[hint.row][hint.col] = hint.target;
    cursor_x = hint.col;
    cursor_y = hint.row;
    after_change();
}

void PicrossGame::after_change()
{
    core::picross_mark_completed_lines(&board[0][0], grid_size, MAX, UNKNOWN, MARKED, EMPTY, row_counts,
            row_clues, col_counts, col_clues);
    bool complete = ! defeated && core::picross_board_complete(&board[0][0], grid_size, MAX, MARKED, row_counts,
            row_clues, col_counts, col_clues);
    if(complete)
    {
        stroke = STROKE_NONE;
    }

    refresh_board(true);
    draw_hud_values();

    if(defeated)
    {
        lose_expedition();
    }
    else if(complete && mode == FREE)
    {
        finish_free();
    }
    else if(complete)
    {
        finish_floor();
    }
    else
    {
        save();
    }
}

void PicrossGame::finish_free()
{
    int size_index = grid_size / 5 - 1;
    uint16_t previous = stats.best_seconds[size_index][static_cast<int>(difficulty)];
    result_seconds = static_cast<uint16_t>(elapsed_seconds());
    result_best = previous == core::PICROSS_NO_TIME || result_seconds < previous;
    core::picross_stats_record_win(&stats, grid_size, difficulty, result_seconds, mistakes);

    puzzle_active = false;
    queue_next_free();
    save();
    sfx(picross::audio::SOUND_WIN);
    show(WIN);
}

void PicrossGame::finish_floor()
{
    result_seconds = static_cast<uint16_t>(elapsed_seconds());
    core::picross_campaign_complete_floor(&profile, &expedition, grid_size, difficulty, &reward);
    core::picross_stats_record_win(&stats, grid_size, difficulty, result_seconds, mistakes);

    puzzle_active = false;
    clear_slot(RUN);
    save();
    sfx(picross::audio::SOUND_WIN);
    show(CLEARED);
}

void PicrossGame::lose_expedition()
{
    result_seconds = static_cast<uint16_t>(elapsed_seconds());
    reward = {};
    reward.floor = expedition.floor;
    expedition_active = false;
    stroke = STROKE_NONE;

    puzzle_active = false;
    clear_slot(RUN);
    save();
    sfx(picross::audio::SOUND_LOSE);
    show(DEFEAT);
}
