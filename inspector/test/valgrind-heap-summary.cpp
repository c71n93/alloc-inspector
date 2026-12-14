#include <iostream>
#include <limits>

#include "valgrind-launcher.hpp"

using inspector::valgrind::ParsedValgrindOutput;
using inspector::valgrind::valgrind_out_format_error;

int main() {
    try {
        ParsedValgrindOutput{"total heap usage: 1 allocs, 1 frees, 16\n"
                             "ERROR SUMMARY: 0 errors\n"};
        std::cerr << "Accepted a heap summary with a missing suffix\n";
        return 1;
    } catch (const valgrind_out_format_error&) {
    }

    ParsedValgrindOutput parsed{
        "total heap usage: 2,147,483,649 allocs, 2,147,483,648 frees, "
        "18,446,744,073,709,551,615 bytes allocated\n"
        "ERROR SUMMARY: 0 errors\n"};
    const auto& results = parsed.take();
    if (results.heap_allocs() != 2147483649ULL ||
        results.heap_frees() != 2147483648ULL ||
        results.heap_memory() != std::numeric_limits<unsigned long long>::max()) {
        std::cerr << "Incorrect heap totals: " << results.heap_allocs() << ", "
                  << results.heap_frees() << ", " << results.heap_memory() << '\n';
        return 1;
    }
}
