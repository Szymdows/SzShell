#pragma once
#include "common.h"

namespace sz {
namespace platform {

// ─────────────────────────────────────────────────────────────────────────────
//  Platform — thin cross-platform wrappers so the rest of the shell never
//  needs to #ifdef for Windows vs Unix directly.
// ─────────────────────────────────────────────────────────────────────────────

// ── Process ───────────────────────────────────────────────────────────────────

struct ProcessResult {
    int  exit_code;
    bool started; // false if the binary couldn't be found / launched
};

// Spawn a child process.  argv[0] is the program name.
// Handles redirections described by the Command struct.
ProcessResult spawn(const Command& cmd,
                    int            stdin_fd  = -1,   // -1 = inherit
                    int            stdout_fd = -1,   // -1 = inherit
                    int            stderr_fd = -1);  // -1 = inherit

// ── Pipe ─────────────────────────────────────────────────────────────────────

struct Pipe {
    int read_fd;
    int write_fd;
};

bool   create_pipe(Pipe& p);
void   close_fd(int fd);

// ── File system ───────────────────────────────────────────────────────────────
std::string get_cwd();
bool        set_cwd(const std::string& path);
std::string get_home_dir();
std::string get_hostname();
std::string get_username();

// Resolve a program name to its full path (searches PATH).
std::optional<std::string> which(const std::string& name);

// Returns true if the file at path is executable.
bool is_executable(const std::string& path);

// ── Terminal ──────────────────────────────────────────────────────────────────
// Enable/disable ANSI colour codes on Windows (no-op on Unix).
void enable_ansi_colors();

// ANSI helpers
namespace ansi {
    constexpr const char* RESET   = "\033[0m";
    constexpr const char* BOLD    = "\033[1m";
    constexpr const char* RED     = "\033[31m";
    constexpr const char* GREEN   = "\033[32m";
    constexpr const char* YELLOW  = "\033[33m";
    constexpr const char* BLUE    = "\033[34m";
    constexpr const char* MAGENTA = "\033[35m";
    constexpr const char* CYAN    = "\033[36m";
    constexpr const char* WHITE   = "\033[37m";
}

} // namespace platform
} // namespace sz
