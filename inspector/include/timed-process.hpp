#pragma once

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <fcntl.h>
#include <optional>
#include <poll.h>
#include <spawn.h>
#include <string>
#include <system_error>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace inspector::process {

enum class Output { standard, error };

namespace detail {

inline void check(int error, const std::string& operation) {
    if (error != 0) {
        throw std::system_error(error, std::generic_category(), operation);
    }
}

struct OutputPipe {
    int read_end;
    int write_end;

    OutputPipe() {
        int ends[2];
        check(pipe2(ends, O_CLOEXEC) == -1 ? errno : 0, "pipe2");
        for (int& fd : ends) {
            if (fd <= STDERR_FILENO) {
                const int replacement = fcntl(fd, F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
                if (replacement == -1) {
                    const int error = errno;
                    close(ends[0]);
                    close(ends[1]);
                    check(error, "fcntl inspector output");
                }
                close(fd);
                fd = replacement;
            }
        }
        read_end = ends[0];
        write_end = ends[1];
    }

    ~OutputPipe() {
        close(read_end);
        if (write_end != -1) {
            close(write_end);
        }
    }

    void closeWriter() {
        close(write_end);
        write_end = -1;
    }
};

inline pid_t spawn(
        const std::vector<std::string>& command, const OutputPipe& captured,
        const std::optional<OutputPipe>& discarded) {
    std::vector<char*> args;
    args.reserve(command.size() + 1);
    for (const auto& arg : command) {
        args.push_back(const_cast<char*>(arg.c_str()));
    }
    args.push_back(nullptr);

    posix_spawnattr_t attributes;
    check(posix_spawnattr_init(&attributes), "posix_spawnattr_init");
    posix_spawn_file_actions_t actions;
    int error = posix_spawn_file_actions_init(&actions);
    if (error != 0) {
        posix_spawnattr_destroy(&attributes);
        check(error, "posix_spawn_file_actions_init");
    }

    const int capture = discarded ? STDERR_FILENO : STDOUT_FILENO;
    pid_t pid = -1;
    if ((error = posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETPGROUP)) == 0 &&
        (error = posix_spawnattr_setpgroup(&attributes, 0)) == 0 &&
        (error = posix_spawn_file_actions_adddup2(&actions, captured.write_end, capture)) == 0 &&
        (!discarded ||
         (error = posix_spawn_file_actions_adddup2(&actions, discarded->write_end, STDOUT_FILENO)) == 0)) {
        error = posix_spawnp(&pid, args.front(), &actions, &attributes, args.data(), environ);
    }
    posix_spawn_file_actions_destroy(&actions);
    posix_spawnattr_destroy(&attributes);
    if (error != 0) {
        check(error, "cannot launch " + command.front());
    }
    return pid;
}

struct ProcessGroup {
    pid_t leader;

    ~ProcessGroup() {
        // Keep the leader unreaped until after signaling so its ID cannot be reused.
        kill(-leader, SIGKILL);
        kill(leader, SIGKILL);
        while (waitpid(leader, nullptr, 0) == -1 && errno == EINTR) {}
    }

    bool exited() const {
        siginfo_t info{};
        while (waitid(P_PID, leader, &info, WEXITED | WNOHANG | WNOWAIT) == -1) {
            if (errno != EINTR) {
                check(errno, "waitid");
            }
        }
        return info.si_pid != 0;
    }
};

}  // namespace detail

// An empty optional means the deadline fired. Exit codes are independent of the deadline.
inline std::optional<std::string> runWithTimeout(
        const std::vector<std::string>& command, size_t seconds, Output output) {
    using namespace std::chrono;
    detail::OutputPipe pipe;
    std::optional<detail::OutputPipe> discarded;
    if (output == Output::error) {
        discarded.emplace();
    }
    const detail::ProcessGroup group{detail::spawn(command, pipe, discarded)};
    pipe.closeWriter();
    if (discarded) {
        discarded->closeWriter();
    }
    const auto start = steady_clock::now();

    std::string captured;
    std::array<pollfd, 2> readers{{
        {pipe.read_end, POLLIN, 0},
        {discarded ? discarded->read_end : -1, POLLIN, 0}
    }};
    for (;;) {
        // Avoid converting an arbitrarily large command-line limit to clock ticks.
        const auto elapsed = duration_cast<milliseconds>(steady_clock::now() - start);
        if (static_cast<size_t>(elapsed.count() / 1000) >= seconds) {
            return std::nullopt;
        }
        if (readers[0].fd == -1 && readers[1].fd == -1 && group.exited()) {
            return captured;
        }

        // After EOF, poll also provides a short sleep while waiting for the leader.
        const int interval = std::min(50, 1000 - static_cast<int>(elapsed.count() % 1000));
        const int ready = poll(readers.data(), readers.size(), interval);
        if (ready == -1 && errno != EINTR) {
            detail::check(errno, "poll inspector output");
        }
        if (ready <= 0) {
            continue;
        }
        for (auto& reader : readers) {
            if (reader.revents == 0) {
                continue;
            }
            char buffer[8192];
            const auto size = read(reader.fd, buffer, sizeof(buffer));
            if (size > 0 && &reader == &readers.front()) {
                captured.append(buffer, static_cast<size_t>(size));
            } else if (size == 0) {
                reader.fd = -1;
            } else if (size == -1 && errno != EINTR) {
                detail::check(errno, "read inspector output");
            }
        }
    }
}

}  // namespace inspector::process
