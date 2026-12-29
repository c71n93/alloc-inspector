#include <iostream>
#include <optional>
#include "options.hpp"
#include "util.hpp"
#include "stack-inspector-launcher.hpp"
#include "valgrind-launcher.hpp"

enum ret_code {
    STACK_INSPECTOR_TIMEOUT = 1,
    VALGRIND_TIMEOUT = 2,
    STACK_INSPECTOR_PARSING_ERROR = 3,
    VALGRIND_PARSING_ERROR = 4,
    WRONG_ARGUMENTS = 5,
    LAUNCH_ERROR = 6,
};

using namespace inspector;
using util::stringFormat;
using stack_inspector::StackInspectorLauncher;
using valgrind::ValgrindLauncher;

int main(int argc, char *argv[]) {
    std::optional<options::Options> opts;
    try {
        opts.emplace(argc, argv);
    } catch (const options::options_error& e) {
        std::cerr << "error: " << e.what() << "\n"
                  << "usage: alloc_inspector [--csv] [--all-modules] [--timelimit=<seconds>] <executable> [-- <argument>...]" << std::endl;
        return ret_code::WRONG_ARGUMENTS;
    }
    try {
        results::InspectorResults result{
            StackInspectorLauncher{
                opts->timelimit(),
                DRRUN_EXECUTABLE,
                STACK_INSPECTOR,
                opts->command(),
                opts->onlyFromApp()
            }.launchWithResults(),
            ValgrindLauncher{
                opts->timelimit(),
                opts->command()
            }.launchWithResults()
        };
        if (opts->csv()) {
            std::cout << result.as_csv() << std::endl;
        } else {
            std::cout << result << std::endl;
        }
    } catch (const stack_inspector::stack_inspector_timeout_error& e) {
        std::cerr << "error: stack_inspector timeout:\n"
                  << "the error was caused by:\n" << e.what() << std::endl;
        return ret_code::STACK_INSPECTOR_TIMEOUT;
    } catch (const valgrind::valgrind_timeout_error& e) {
        std::cerr << "error: valgrind timeout:\n"
                  << "the error was caused by:\n" << e.what() << std::endl;
        return ret_code::VALGRIND_TIMEOUT;
    } catch (const stack_inspector::stack_inspector_out_format_error& e) {
        std::cerr << "error: unexpected output from stack_inspector:\n"
                  << "the error was caused by:\n" << e.what() << std::endl;
        return ret_code::STACK_INSPECTOR_PARSING_ERROR;
    } catch (const valgrind::valgrind_out_format_error& e) {
        std::cerr << "error: unexpected output from valgrind:\n"
                  << "the error was caused by:\n" << e.what() << std::endl;
        return ret_code::VALGRIND_PARSING_ERROR;
    } catch (const std::system_error& e) {
        std::cerr << "error: could not run the inspector tool: " << e.what() << std::endl;
        return ret_code::LAUNCH_ERROR;
    }
    return 0;
}
