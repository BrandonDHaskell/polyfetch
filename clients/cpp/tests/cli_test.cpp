// The command line, run as a real process: flag errors exit 2 with a message,
// --help exits 0, and an empty targets file gives an empty report. Needs no
// network: no case fetches anything.
//
// Usage: cli_test PATH/TO/polyfetch

#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "check.hpp"

namespace {

struct Result {
    int exit_code = -1;  // -1 if it didn't exit normally
    std::string out;
    std::string err;
};

std::string program;

// Runs the program directly (no shell), so empty arguments arrive as given.
// Reads stdout and stderr together, so neither pipe can fill and block it.
Result run(const std::vector<std::string>& args) {
    Result result;
    int out_pipe[2], err_pipe[2];
    if (pipe(out_pipe) != 0 || pipe(err_pipe) != 0) {
        std::perror("pipe");
        std::exit(1);
    }
    pid_t pid = fork();
    if (pid < 0) {
        std::perror("fork");
        std::exit(1);
    }
    if (pid == 0) {
        dup2(out_pipe[1], STDOUT_FILENO);
        dup2(err_pipe[1], STDERR_FILENO);
        close(out_pipe[0]);
        close(out_pipe[1]);
        close(err_pipe[0]);
        close(err_pipe[1]);
        std::vector<char*> argv;
        argv.push_back(const_cast<char*>(program.c_str()));
        for (const auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
        argv.push_back(nullptr);
        execv(program.c_str(), argv.data());
        std::perror("execv");
        _exit(127);
    }
    close(out_pipe[1]);
    close(err_pipe[1]);
    pollfd fds[2] = {{out_pipe[0], POLLIN, 0}, {err_pipe[0], POLLIN, 0}};
    std::string* sinks[2] = {&result.out, &result.err};
    int open_count = 2;
    while (open_count > 0) {
        if (poll(fds, 2, -1) < 0) {
            if (errno == EINTR) continue;
            std::perror("poll");
            std::exit(1);
        }
        for (int i = 0; i < 2; ++i) {
            if (fds[i].fd < 0 || fds[i].revents == 0) continue;
            char buf[4096];
            ssize_t n = read(fds[i].fd, buf, sizeof buf);
            if (n > 0) {
                sinks[i]->append(buf, static_cast<std::size_t>(n));
            } else {
                close(fds[i].fd);
                fds[i].fd = -1;
                --open_count;
            }
        }
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
    }
    if (WIFEXITED(status)) result.exit_code = WEXITSTATUS(status);
    return result;
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// A usage error: exit 2, nothing on stdout, and the message on stderr.
void expect_usage_error(const std::vector<std::string>& args, const std::string& message) {
    Result r = run(args);
    std::string shown;
    for (const auto& a : args) shown += " [" + a + "]";
    if (r.exit_code != 2 || !r.out.empty() || !contains(r.err, message)) {
        check::fail(__FILE__, __LINE__,
                    "args" + shown + ": expected exit 2 and \"" + message + "\", got exit " +
                        std::to_string(r.exit_code) + ", stderr: " + r.err);
    }
}

const std::string kEmptySummary = "{\"summary\":true,\"total\":0,\"ok\":0,\"errors\":0,\"total_bytes\":0}\n";

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: cli_test PATH/TO/polyfetch\n");
        return 2;
    }
    program = argv[1];

    // A targets file with only blank lines and comments: nothing to fetch.
    std::filesystem::path dir = std::filesystem::temp_directory_path() /
                                ("polyfetch-cli-test-" + std::to_string(getpid()));
    std::filesystem::create_directories(dir);
    std::string empty_targets = (dir / "targets.txt").string();
    {
        std::ofstream f(empty_targets);
        f << "# no targets\n\n   \n# still none\n";
    }

    expect_usage_error({"--bogus"}, "unknown flag: --bogus");
    expect_usage_error({"--concurrency"}, "missing value for --concurrency");
    expect_usage_error({"--timeout"}, "missing value for --timeout");
    expect_usage_error({"--targets"}, "missing value for --targets");
    expect_usage_error({"--concurrency", ""}, "--concurrency must be an integer >= 1");
    expect_usage_error({"--concurrency", "0"}, "--concurrency must be an integer >= 1");
    expect_usage_error({"--concurrency", "-3"}, "--concurrency must be an integer >= 1");
    expect_usage_error({"--concurrency", "abc"}, "--concurrency must be an integer >= 1");
    expect_usage_error({"--concurrency", "3x"}, "--concurrency must be an integer >= 1");
    expect_usage_error({"--timeout", "abc"}, "--timeout must be an integer >= 0");
    expect_usage_error({"--timeout", "-1"}, "--timeout must be an integer >= 0");
    expect_usage_error({"--targets", (dir / "missing.txt").string()}, "cannot read targets file");

    {
        Result r = run({"--help"});
        CHECK_EQ(r.exit_code, 0);
        CHECK(contains(r.out, "usage: polyfetch"));
    }
    {
        Result r = run({"--targets", empty_targets, "--concurrency", "4", "--timeout", "1000"});
        CHECK_EQ(r.exit_code, 0);
        CHECK_EQ(r.out, kEmptySummary);
        CHECK_EQ(r.err, std::string());
    }
    {
        // Flags may come in any order.
        Result r = run({"--timeout", "0", "--targets", empty_targets});
        CHECK_EQ(r.exit_code, 0);
        CHECK_EQ(r.out, kEmptySummary);
    }

    std::filesystem::remove_all(dir);
    return check::finish("cli_test");
}
