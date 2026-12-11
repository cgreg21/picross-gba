#include "scenario_runner.h"

#include <cstdio>
#include <filesystem>
#include <system_error>

#include "picross_save.h"
#include "scenario_plan.h"
#include "scenario_png.h"

namespace picross::scenario {
namespace {

constexpr long PRESS_FRAMES = 3;
constexpr long RELEASE_FRAMES = 5;

std::vector<uint8_t> read_sram_image(const SramReader& read_sram) {
    std::vector<uint8_t> sram(picross::save::DATA_SIZE, 0xFF);
    if (read_sram) read_sram(sram.data(), static_cast<int>(sram.size()));
    return sram;
}

std::string hex(long value) {
    char text[16];
    std::snprintf(text, sizeof(text), "0x%02lX", value);
    return text;
}

} // namespace

bool Runner::load(const std::string& script_path) {
    commands_.clear();
    steps_.clear();
    next_command_ = 0;
    finished_ = false;
    return parse_script(script_path, commands_);
}

bool Runner::set_output_dir(const std::string& path) {
    output_dir_ = path.empty() ? "." : path;
    std::error_code error;
    std::filesystem::create_directories(output_dir_, error);
    if (error) {
        std::fprintf(stderr, "scenario: cannot create %s: %s\n", output_dir_.c_str(), error.message().c_str());
        return false;
    }
    return true;
}

uint16_t Runner::begin_frame(const SramReader& read_sram) {
    pending_shot_.clear();
    while (!finished_ && steps_.empty()) {
        if (next_command_ >= commands_.size()) {
            finished_ = true;
        } else {
            execute(commands_[next_command_++], read_sram);
        }
    }
    if (finished_) return 0;

    if (frame_ >= FRAME_CAP) {
        ++failures_;
        std::fprintf(stderr, "scenario: FAIL frame cap of %ld frames reached\n", FRAME_CAP);
        finished_ = true;
        return 0;
    }

    Step& step = steps_.front();
    uint16_t keys = step.keys;
    pending_shot_ = step.shot;
    if (--step.frames <= 0) steps_.pop_front();
    ++frame_;
    return keys;
}

void Runner::end_frame(const uint8_t* rgb, int width, int height) {
    if (pending_shot_.empty()) return;
    std::string path = output_dir_ + "/" + pending_shot_ + ".png";
    pending_shot_.clear();
    if (!write_png(path, rgb, width, height)) {
        ++failures_;
        std::fprintf(stderr, "scenario: FAIL cannot write %s\n", path.c_str());
        return;
    }
    ++shots_written_;
    std::fprintf(stderr, "scenario: wrote %s\n", path.c_str());
}

void Runner::execute(const Command& command, const SramReader& read_sram) {
    std::fprintf(stderr, "scenario: frame %ld line %d: %s\n", frame_, command.line, command.text.c_str());
    switch (command.op) {
    case Op::wait:
        if (command.count > 0) steps_.push_back({0, command.count, ""});
        break;
    case Op::press:
        queue_press(command.keys, command.count);
        break;
    case Op::hold:
        steps_.push_back({command.keys, command.count, ""});
        steps_.push_back({0, 1, ""});
        break;
    case Op::shot:
        queue_shot(command.name);
        break;
    case Op::solve:
    case Op::mistake: {
        std::vector<uint8_t> sram = read_sram_image(read_sram);
        Plan plan = command.op == Op::solve
                        ? plan_solve(sram.data(), command.run_slot)
                        : plan_mistakes(sram.data(), command.run_slot, static_cast<int>(command.count));
        if (!plan.error.empty()) {
            fail(command, plan.error);
            break;
        }
        std::fprintf(stderr, "scenario:   %d cells, %zu presses\n", plan.cells, plan.presses.size());
        for (uint16_t keys : plan.presses) queue_press(keys, 1);
        break;
    }
    case Op::expect8:
    case Op::expect16: {
        std::vector<uint8_t> sram = read_sram_image(read_sram);
        long actual = sram[command.offset];
        if (command.op == Op::expect16) actual |= static_cast<long>(sram[command.offset + 1]) << 8;
        if (actual != command.value) {
            fail(command, "expected " + hex(command.value) + " (" + std::to_string(command.value) + "), got " +
                              hex(actual) + " (" + std::to_string(actual) + ")");
        }
        break;
    }
    case Op::end:
        finished_ = true;
        break;
    }
}

void Runner::queue_press(uint16_t keys, long count) {
    for (long i = 0; i < count; ++i) {
        steps_.push_back({keys, PRESS_FRAMES, ""});
        steps_.push_back({0, RELEASE_FRAMES, ""});
    }
}

void Runner::queue_shot(const std::string& name) {
    char prefix[16];
    std::snprintf(prefix, sizeof(prefix), "%02d-", ++shots_queued_);
    steps_.push_back({0, 1, prefix + name});
}

void Runner::fail(const Command& command, const std::string& message) {
    ++failures_;
    std::fprintf(stderr, "scenario: FAIL line %d (%s): %s\n", command.line, command.text.c_str(), message.c_str());
    queue_shot("fail-L" + std::to_string(command.line));
}

} // namespace picross::scenario
