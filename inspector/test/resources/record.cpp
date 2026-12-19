#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>

int main(int argc, char* argv[]) {
    const char* directory = std::getenv("RECORD_DIRECTORY");
    if (directory == nullptr) {
        return 1;
    }
    std::string path = std::string(directory) + "/run-XXXXXX";
    int fd = mkstemp(path.data());
    if (fd < 0) {
        return 1;
    }
    for (int i = 1; i < argc; ++i) {
        if (write(fd, argv[i], std::strlen(argv[i]) + 1) < 0) {
            return 1;
        }
    }
    close(fd);
    return 0;
}
