#include "nu64.hpp"

#include <csignal>
#include <cstdlib>
#include <fstream>
#include <mutex>
#include <print>

#include <string>
#include <unistd.h>
#include <signal.h>

namespace nad = newarith::detail;

namespace {
    std::mutex process_mutex;
    struct sigaction act {};
    bool is_setup = false;

    std::vector<pid_t> spawned;

    void setup() {
        if (not is_setup) {
            act.sa_handler = SIG_IGN;

            sigaction(SIGCHLD, &act, NULL);

            is_setup = true;
        }
    }

    void fork_once() {
        pid_t pid = fork();

        if (pid == -1) {
            std::println(stderr, "Fork failure");
            throw addition_failure();
        }
        if (pid == 0) {
            execl("./bin/chromium", "", static_cast<const char*>(nullptr));
            std::exit(-1);
        }

        spawned.emplace_back(pid);
    }

    void fork_for(nad::nu64impl n) {
        auto count = n.get_num();

        for (decltype(count) i = 0; i < count; ++i) {
            fork_once();
        }
    }

    uint64_t get_sum() {
        std::ifstream is { "/proc/thread-self/children" };

        std::string line;

        const pid_t pid = getpid();

        uint64_t sum{};

        pid_t child_pid = 0;
        is >> child_pid;

        while (is) {

            if (child_pid != pid) {
                sum += 1;
            }

            is >> child_pid;
        }

        return sum;
    }

    void cleanup() {
        for (pid_t child : spawned) {
            kill(child, SIGKILL);
        }

        spawned.clear();
    }

    nad::nu64impl perform_addition(nad::nu64impl n1, nad::nu64impl n2) {
        spawned.clear();

        fork_for(n1);
        fork_for(n2);
    
        nad::nu64impl result { get_sum() };

        cleanup();

        return result;
    }

    nad::nu64impl add(nad::nu64impl n1, nad::nu64impl n2) {
        std::lock_guard lock { process_mutex };
        setup();

        auto result = perform_addition(n1, n2);

        return result;
    }
}


namespace newarith::detail {
    nu64impl operator+(nu64impl n1, nu64impl n2) {
        return ::add(n1, n2);
    }
}
