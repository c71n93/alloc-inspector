#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>

#include "timed-process.hpp"

using inspector::process::Output;
using inspector::process::runWithTimeout;
using namespace std::chrono_literals;

namespace {

bool alive(pid_t pid) {
    std::ifstream stat{"/proc/" + std::to_string(pid) + "/status"};
    std::string line;
    while (std::getline(stat, line)) {
        if (line.starts_with("State:")) {
            return !line.starts_with("State:\tZ") && !line.starts_with("State:\tX");
        }
    }
    return false;
}

void testInheritedPipe(Output output) {
    char path[] = "/tmp/alloc-inspector-child-XXXXXX";
    const int file = mkstemp(path);
    if (file == -1) {
        throw std::runtime_error("Could not create the PID file");
    }
    close(file);

    // The shell exits immediately; its child keeps both pipes open.
    const auto result = runWithTimeout(
        {"/bin/sh", "-c", "sleep 10 & printf '%s\\n' \"$!\" > \"$1\"", "sh", path},
        1, output);
    pid_t pid = 0;
    std::ifstream{path} >> pid;
    unlink(path);
    if (pid <= 0) {
        throw std::runtime_error("The shell did not report its child PID");
    }
    const auto limit = std::chrono::steady_clock::now() + 2s;
    while (alive(pid) && std::chrono::steady_clock::now() < limit) {
        std::this_thread::sleep_for(10ms);
    }
    if (alive(pid)) {
        kill(pid, SIGKILL);
        throw std::runtime_error("The forked child survived the deadline");
    }
    if (result) {
        throw std::runtime_error("The inherited output pipe should have caused a timeout");
    }
}

}  // namespace

int main() {
    try {
        testInheritedPipe(Output::standard);
        testInheritedPipe(Output::error);

        const auto output = runWithTimeout(
            {"/bin/sh", "-c", "head -c 131072 /dev/zero; printf measured >&2; exit 9"},
            5, Output::error);
        if (output != "measured") {
            throw std::runtime_error("Expected stderr from a tool that completed before its deadline");
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
