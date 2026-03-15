// ─────────────────────────────────────────────────────────────────────────────
//  SzShell — main.cpp
//  Entry point. Handles CLI arguments and delegates to Shell.
// ─────────────────────────────────────────────────────────────────────────────
#include "shell.h"
#include "platform.h"

#include <iostream>
#include <string>
#include <vector>

static void print_usage(const char* argv0) {
    std::cout << "Usage:\n"
              << "  " << argv0 << "                     Start interactive shell\n"
              << "  " << argv0 << " <script.sh> [args]  Run a shell script\n"
              << "  " << argv0 << " -c <command>        Execute a command string\n"
              << "  " << argv0 << " --version           Print version\n"
              << "  " << argv0 << " --help              Show this help\n";
}

int main(int argc, char* argv[]) {
    // Enable ANSI colours on Windows (no-op elsewhere)
    sz::platform::enable_ansi_colors();

    sz::Shell shell;

    // ── No arguments → interactive REPL ─────────────────────────────────────
    if (argc == 1) {
        return shell.run_interactive();
    }

    std::string first_arg = argv[1];

    // ── --version ────────────────────────────────────────────────────────────
    if (first_arg == "--version" || first_arg == "-v") {
        std::cout << sz::SHELL_NAME << " version " << sz::VERSION << "\n";
        return 0;
    }

    // ── --help ───────────────────────────────────────────────────────────────
    if (first_arg == "--help" || first_arg == "-h") {
        print_usage(argv[0]);
        return 0;
    }

    // ── -c "command string" ──────────────────────────────────────────────────
    if (first_arg == "-c") {
        if (argc < 3) {
            std::cerr << "szshell: -c requires a command argument\n";
            return sz::EXIT_MISUSE;
        }
        return shell.run_command_string(argv[2]);
    }

    // ── script file ──────────────────────────────────────────────────────────
    std::vector<std::string> script_args;
    for (int i = 2; i < argc; ++i) {
        script_args.emplace_back(argv[i]);
    }
    return shell.run_script(first_arg, script_args);
}
