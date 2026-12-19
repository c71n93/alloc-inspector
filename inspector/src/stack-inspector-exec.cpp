#include "iostream"
#include <optional>
#include "util.hpp"
#include "options.hpp"
#include "stack-inspector-launcher.hpp"

using namespace inspector;

int main(int argc, char* argv[]) {
    std::optional<options::Options> opts;
    try {
        opts.emplace(argc, argv);
    } catch (const options::options_error& e) {
        std::cerr << "error: " << e.what() << "\n"
                  << "usage: stack_inspector_exec [--all-modules] [--timelimit=<seconds>] <executable> [-- <argument>...]" << std::endl;
        return 1;
    }
    results::StackInspectorResults result = stack_inspector::StackInspectorLauncher{
            opts->timelimit(),
            DRRUN_EXECUTABLE,
            STACK_INSPECTOR,
            opts->command(),
            opts->onlyFromApp()
        }.launchWithResults();
    std::cout << result << std::endl;
    return 0;
}
