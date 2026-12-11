#include "scenario_plan.h"

#include <algorithm>

#include "picross.h"
#include "picross_butano.h"
#include "picross_save.h"

namespace picross::scenario {
namespace {

using picross::core::Difficulty;

constexpr uint8_t CELL_MARKED = 1;
constexpr uint8_t CELL_EMPTY = 2;
constexpr uint8_t CELL_UNKNOWN = 0;

struct Board {
    uint8_t size = 0;
    uint8_t cells[PICROSS_MAX_SIZE * PICROSS_MAX_SIZE] = {};
    uint32_t rows[PICROSS_MAX_SIZE] = {};
    int x = 0;
    int y = 0;

    bool solution(int row, int col) const { return rows[row] & (1u << (size - 1 - col)); }
    uint8_t cell(int row, int col) const { return cells[row * PICROSS_MAX_SIZE + col]; }
};

// Decodes a board slot, regenerates its puzzle exactly like the game does and
// reads the cursor of that mode. Returns an error message on failure.
std::string load_board(const uint8_t* sram, bool run_slot, Board& board) {
    using namespace picross::save;
    const uint8_t* slot = sram + (run_slot ? RUN_BOARD_OFFSET : FREE_BOARD_OFFSET);
    uint8_t index = 0;
    uint8_t mistakes = 0;
    uint8_t difficulty = 0;
    if (!picross::core::picross_save_decode(slot, PICROSS_SAVE_DATA_SIZE, &index, &mistakes, &board.size,
                                            &difficulty, board.cells, PICROSS_MAX_SIZE))
        return std::string(run_slot ? "run" : "free") + " board slot is not a valid save";

    const uint8_t* extra = sram + EXTRA_OFFSET;
    bool extra_valid = extra[EXTRA_MAGIC] == EXTRA_MAGIC_VALUE;
    uint32_t nonce = 0;
    if (extra_valid) {
        for (int i = 3; i >= 0; --i) nonce = (nonce << 8) | extra[EXTRA_NONCE + i];
        int cursor = EXTRA_CURSOR + (run_slot ? 2 : 0);
        board.x = extra[cursor];
        board.y = extra[cursor + 1];
    }

    Difficulty level = static_cast<Difficulty>(difficulty);
    uint32_t seed = run_slot ? picross::core::picross_campaign_seed(nonce, index, board.size, level)
                             : picross::core::picross_puzzle_seed(index, board.size, level);
    uint8_t row_counts[PICROSS_MAX_SIZE];
    uint8_t row_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    uint8_t col_counts[PICROSS_MAX_SIZE];
    uint8_t col_clues[PICROSS_MAX_SIZE][PICROSS_MAX_SIZE];
    if (!picross::core::picross_prepare_puzzle(board.size, seed, level, board.rows, row_counts, row_clues,
                                               col_counts, col_clues))
        return "could not regenerate the puzzle";
    if (board.x >= board.size || board.y >= board.size)
        return "cursor (" + std::to_string(board.x) + "," + std::to_string(board.y) + ") is outside the " +
               std::to_string(board.size) + "x" + std::to_string(board.size) + " board";
    return "";
}

void move_to(Plan& plan, Board& board, int col, int row) {
    for (; board.y < row; ++board.y) plan.presses.push_back(KEY_DOWN);
    for (; board.y > row; --board.y) plan.presses.push_back(KEY_UP);
    for (; board.x < col; ++board.x) plan.presses.push_back(KEY_RIGHT);
    for (; board.x > col; --board.x) plan.presses.push_back(KEY_LEFT);
}

} // namespace

Plan plan_solve(const uint8_t* sram, bool run_slot) {
    Plan plan;
    Board board;
    plan.error = load_board(sram, run_slot, board);
    if (!plan.error.empty()) return plan;

    // Serpentine: every row with targets is walked in the opposite direction
    // of the previous one.
    bool forward = board.x * 2 < board.size;
    for (int row = 0; row < board.size; ++row) {
        std::vector<int> cols;
        for (int col = 0; col < board.size; ++col) {
            if (board.solution(row, col) && board.cell(row, col) != CELL_MARKED) cols.push_back(col);
        }
        if (cols.empty()) continue;
        if (!forward) std::reverse(cols.begin(), cols.end());
        forward = !forward;
        for (int col : cols) {
            move_to(plan, board, col, row);
            if (board.cell(row, col) == CELL_EMPTY) plan.presses.push_back(KEY_B);
            plan.presses.push_back(KEY_A);
            ++plan.cells;
        }
    }
    return plan;
}

Plan plan_mistakes(const uint8_t* sram, bool run_slot, int count) {
    Plan plan;
    Board board;
    plan.error = load_board(sram, run_slot, board);
    if (!plan.error.empty()) return plan;

    for (int row = 0; row < board.size && plan.cells < count; ++row) {
        for (int col = 0; col < board.size && plan.cells < count; ++col) {
            if (board.solution(row, col) || board.cell(row, col) != CELL_UNKNOWN) continue;
            move_to(plan, board, col, row);
            plan.presses.push_back(KEY_A);
            ++plan.cells;
        }
    }
    if (plan.cells < count) {
        plan.error = "only " + std::to_string(plan.cells) + " unknown cells are empty in the solution";
        plan.presses.clear();
    }
    return plan;
}

} // namespace picross::scenario
