#ifndef SCENARIO_PLAN_H
#define SCENARIO_PLAN_H

#include <cstdint>
#include <string>
#include <vector>

namespace picross::scenario {

// Key presses (one KEY_* mask each) computed from an SRAM image.
struct Plan {
    std::vector<uint16_t> presses;
    int cells = 0;
    std::string error; // empty when the plan is valid
};

// `sram` holds picross::save::DATA_SIZE bytes; `run_slot` selects the
// expedition board instead of the free play one. The cursor moves along a
// direct path (no wrap), one D-pad press per cell, and never holds A or B
// while moving.
Plan plan_solve(const uint8_t* sram, bool run_slot);
Plan plan_mistakes(const uint8_t* sram, bool run_slot, int count);

} // namespace picross::scenario

#endif
