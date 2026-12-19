#pragma once

#include <stdexcept>
#include <string>
#include <vector>

namespace inspector::options {

class options_error final : public std::invalid_argument {
public:
    options_error(const std::string& msg) : std::invalid_argument(msg) {}
};

class Options final {
public:
    Options(int argc, char* argv[]) {
        for (int i = 1; i < argc; ++i) {
            std::string arg{argv[i]};
            if (arg == "--") {
                command_.insert(command_.end(), argv + i + 1, argv + argc);
                break;
            } else if (arg == "--csv") {
                csv_ = true;
            } else if (arg == "--all-modules") {
                only_from_app_ = false;
            } else if (arg.rfind("--timelimit=", 0) == 0) {
                timelimit_ = parseTimelimit(arg.substr(std::string("--timelimit=").size()));
            } else if (arg.rfind("--", 0) == 0) {
                throw options_error("unknown option: " + arg);
            } else if (command_.empty()) {
                command_.push_back(arg);
            } else {
                throw options_error("only one executable file is expected, but got also: " + arg);
            }
        }
        if (command_.empty()) {
            throw options_error("executable file is required");
        }
    }

    const std::vector<std::string>& command() const {
        return command_;
    }
    bool csv() const {
        return csv_;
    }
    bool onlyFromApp() const {
        return only_from_app_;
    }
    size_t timelimit() const {
        return timelimit_;
    }

private:
    static size_t parseTimelimit(const std::string& value) {
        size_t pos = 0;
        unsigned long seconds = 0;
        try {
            seconds = std::stoul(value, &pos);
        } catch (const std::logic_error&) {
            pos = 0;
        }
        if (pos == 0 || pos != value.size() || seconds == 0) {
            throw options_error("time limit must be a positive number of seconds, but got: " + value);
        }
        return seconds;
    }

    std::vector<std::string> command_;
    bool csv_ = false;
    bool only_from_app_ = true;
    size_t timelimit_ = 100;
};

}
