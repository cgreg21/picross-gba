#ifndef SCENARIO_COMMAND_H
#define SCENARIO_COMMAND_H

#include <cstdint>
#include <string>
#include <vector>

namespace picross::scenario {

// Script syntax: one command per line, '#' starts a comment, keys are joined
// with '+' (A B SELECT START RIGHT LEFT UP DOWN R L). Numbers are decimal or
// 0x hexadecimal.
//   wait N                 N frames without keys
//   press KEYS [COUNT]     COUNT times: hold 3 frames, release 5 frames
//   hold KEYS N            hold N frames, then release 1 frame
//   shot NAME              save the next frame as <out>/<NN>-<NAME>.png
//   solve free|run         move to and fill every missing solution cell
//   mistake free|run [N]   fill N unknown cells that are empty in the solution
//   expect8 OFFSET VALUE   compare an SRAM byte
//   expect16 OFFSET VALUE  compare a little-endian SRAM uint16
//   end                    stop the scenario
enum class Op { wait, press, hold, shot, solve, mistake, expect8, expect16, end };

struct Command {
    int line = 0;
    std::string text;
    Op op = Op::end;
    uint16_t keys = 0;
    long count = 0;  // frames (wait, hold), repetitions (press), cells (mistake)
    bool run_slot = false;
    long offset = 0;
    long value = 0;
    std::string name;
};

// Parses a script file; every error is reported on stderr with its line.
bool parse_script(const std::string& path, std::vector<Command>& commands);

} // namespace picross::scenario

#endif
