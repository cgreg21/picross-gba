#include "scenario_command.h"

#include <cctype>
#include <cstdio>
#include <fstream>
#include <sstream>

#include "picross_butano.h"
#include "picross_save.h"

namespace picross::scenario {
namespace {

constexpr long MAX_FRAMES = 200000;

struct KeyName {
    const char* name;
    uint16_t bit;
};

constexpr KeyName KEY_NAMES[] = {
    {"A", KEY_A}, {"B", KEY_B}, {"SELECT", KEY_SELECT}, {"START", KEY_START},
    {"RIGHT", KEY_RIGHT}, {"LEFT", KEY_LEFT}, {"UP", KEY_UP}, {"DOWN", KEY_DOWN},
    {"R", KEY_R}, {"L", KEY_L}};

bool parse_number(const std::string& token, long min, long max, long& value) {
    size_t start = 0;
    int base = 10;
    if (token.size() > 2 && token[0] == '0' && (token[1] == 'x' || token[1] == 'X')) {
        start = 2;
        base = 16;
    }
    if (start >= token.size()) return false;
    long result = 0;
    for (size_t i = start; i < token.size(); ++i) {
        int c = std::tolower(static_cast<unsigned char>(token[i]));
        int digit = std::isdigit(c) ? c - '0' : (base == 16 && c >= 'a' && c <= 'f') ? c - 'a' + 10 : -1;
        if (digit < 0) return false;
        result = result * base + digit;
        if (result > max) return false;
    }
    if (result < min) return false;
    value = result;
    return true;
}

bool parse_keys(const std::string& token, uint16_t& keys) {
    keys = 0;
    std::stringstream stream(token);
    std::string part;
    while (std::getline(stream, part, '+')) {
        for (char& c : part) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        bool found = false;
        for (const KeyName& key : KEY_NAMES) {
            if (part == key.name) {
                keys |= key.bit;
                found = true;
            }
        }
        if (!found) return false;
    }
    return keys != 0;
}

bool parse_slot(const std::string& token, bool& run_slot) {
    if (token != "free" && token != "run") return false;
    run_slot = token == "run";
    return true;
}

bool valid_name(const std::string& name) {
    for (char c : name) {
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_' && c != '.') return false;
    }
    return !name.empty();
}

// Returns an error message, or an empty string when the command is valid.
std::string parse_words(const std::vector<std::string>& words, Command& command) {
    const std::string& op = words[0];
    const size_t args = words.size() - 1;
    if (op == "wait") {
        command.op = Op::wait;
        if (args != 1 || !parse_number(words[1], 0, MAX_FRAMES, command.count)) return "usage: wait FRAMES";
    } else if (op == "press") {
        command.op = Op::press;
        command.count = 1;
        if (args < 1 || args > 2 || !parse_keys(words[1], command.keys) ||
            (args == 2 && !parse_number(words[2], 1, MAX_FRAMES, command.count)))
            return "usage: press KEY[+KEY...] [COUNT]";
    } else if (op == "hold") {
        command.op = Op::hold;
        if (args != 2 || !parse_keys(words[1], command.keys) ||
            !parse_number(words[2], 1, MAX_FRAMES, command.count))
            return "usage: hold KEY[+KEY...] FRAMES";
    } else if (op == "shot") {
        command.op = Op::shot;
        if (args != 1 || !valid_name(words[1])) return "usage: shot NAME (letters, digits, - _ .)";
        command.name = words[1];
    } else if (op == "solve") {
        command.op = Op::solve;
        if (args != 1 || !parse_slot(words[1], command.run_slot)) return "usage: solve free|run";
    } else if (op == "mistake") {
        command.op = Op::mistake;
        command.count = 1;
        if (args < 1 || args > 2 || !parse_slot(words[1], command.run_slot) ||
            (args == 2 && !parse_number(words[2], 1, 400, command.count)))
            return "usage: mistake free|run [COUNT]";
    } else if (op == "expect8" || op == "expect16") {
        bool wide = op == "expect16";
        command.op = wide ? Op::expect16 : Op::expect8;
        long last_offset = picross::save::DATA_SIZE - (wide ? 2 : 1);
        if (args != 2 || !parse_number(words[1], 0, last_offset, command.offset) ||
            !parse_number(words[2], 0, wide ? 0xFFFF : 0xFF, command.value))
            return "usage: " + op + " OFFSET VALUE (offset 0.." + std::to_string(last_offset) + ")";
    } else if (op == "end") {
        command.op = Op::end;
        if (args != 0) return "usage: end";
    } else {
        return "unknown command '" + op + "'";
    }
    return "";
}

} // namespace

bool parse_script(const std::string& path, std::vector<Command>& commands) {
    std::ifstream file(path);
    if (!file) {
        std::fprintf(stderr, "scenario: cannot open %s\n", path.c_str());
        return false;
    }

    bool ok = true;
    std::string line;
    int number = 0;
    while (std::getline(file, line)) {
        ++number;
        size_t comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);
        std::stringstream stream(line);
        std::vector<std::string> words;
        std::string word;
        while (stream >> word) words.push_back(word);
        if (words.empty()) continue;

        Command command;
        command.line = number;
        for (const std::string& part : words) command.text += (command.text.empty() ? "" : " ") + part;
        std::string error = parse_words(words, command);
        if (!error.empty()) {
            std::fprintf(stderr, "%s:%d: %s\n", path.c_str(), number, error.c_str());
            ok = false;
            continue;
        }
        commands.push_back(command);
    }
    return ok;
}

} // namespace picross::scenario
