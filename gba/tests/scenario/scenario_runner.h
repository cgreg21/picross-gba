#ifndef SCENARIO_RUNNER_H
#define SCENARIO_RUNNER_H

#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <vector>

#include "scenario_command.h"

namespace picross::scenario {

// Copies `size` bytes of SRAM, from offset 0, into `data`. The buffer is
// pre-filled with 0xFF, so a reader may leave unavailable bytes untouched.
using SramReader = std::function<void(uint8_t* data, int size)>;

// Drives a game with a scenario script, one frame at a time:
//   uint16_t keys = runner.begin_frame(reader);
//   if (runner.done()) stop;            // do not run this frame
//   run one frame holding `keys`;
//   runner.end_frame(rgb24, width, height);
class Runner {
public:
    static constexpr long FRAME_CAP = 200000;

    bool load(const std::string& script_path);
    // Creates the shot directory if needed (default: current directory).
    bool set_output_dir(const std::string& path);

    uint16_t begin_frame(const SramReader& read_sram);
    // True when end_frame() will save this frame, so rendering can be skipped otherwise.
    bool wants_frame() const { return !pending_shot_.empty(); }
    void end_frame(const uint8_t* rgb, int width, int height);

    bool done() const { return finished_; }
    int failures() const { return failures_; }
    int shots() const { return shots_written_; }
    // Frames started so far: the frame in progress has index frames() - 1.
    long frames() const { return frame_; }

private:
    struct Step {
        uint16_t keys;
        long frames;
        std::string shot;
    };

    void execute(const Command& command, const SramReader& read_sram);
    void queue_press(uint16_t keys, long count);
    void queue_shot(const std::string& name);
    void fail(const Command& command, const std::string& message);

    std::vector<Command> commands_;
    std::deque<Step> steps_;
    std::string output_dir_ = ".";
    std::string pending_shot_;
    size_t next_command_ = 0;
    long frame_ = 0;
    int failures_ = 0;
    int shots_queued_ = 0;
    int shots_written_ = 0;
    bool finished_ = false;
};

} // namespace picross::scenario

#endif
