#pragma once

// ─────────────────────────────────────────────────────────────────────────────
//  SzShell — common.h
//  Shared types, constants, and platform detection used across all modules.
// ─────────────────────────────────────────────────────────────────────────────

#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <iostream>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <memory>
#include <optional>
#include <filesystem>

// ── Platform headers ──────────────────────────────────────────────────────────
#ifdef SZSHELL_WINDOWS
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
    #include <direct.h>
    #include <io.h>
    #define PATH_SEP '\\'
    #define PATH_SEP_STR "\\"
#else
    #include <unistd.h>
    #include <sys/types.h>
    #include <sys/wait.h>
    #include <sys/stat.h>
    #include <fcntl.h>
    #include <dirent.h>
    #include <pwd.h>
    #include <signal.h>
    #define PATH_SEP '/'
    #define PATH_SEP_STR "/"
#endif

namespace sz {

// ── Version ───────────────────────────────────────────────────────────────────
constexpr const char* VERSION      = "1.0.0";
constexpr const char* SHELL_NAME   = "SzShell";
constexpr const char* PROMPT_CHAR  = "$ ";

// ── Exit codes ────────────────────────────────────────────────────────────────
constexpr int EXIT_OK              = 0;
constexpr int EXIT_FAILURE_CODE    = 1;
constexpr int EXIT_MISUSE          = 2;
constexpr int EXIT_CMD_NOT_FOUND   = 127;

// ── Token types produced by the Lexer ────────────────────────────────────────
enum class TokenType {
    WORD,           // a regular word / command argument
    PIPE,           // |
    REDIRECT_IN,    // <
    REDIRECT_OUT,   // >
    REDIRECT_APPEND,// >>
    REDIRECT_ERR,   // 2>
    AND,            // &&
    OR,             // ||
    SEMICOLON,      // ;
    BACKGROUND,     // &
    NEWLINE,
    END_OF_INPUT
};

struct Token {
    TokenType   type;
    std::string value;
};

// ── A single command after parsing ───────────────────────────────────────────
struct Command {
    std::vector<std::string> args;          // argv[0] is the program name
    std::string              input_file;    // < file
    std::string              output_file;   // > file
    std::string              error_file;    // 2> file
    bool                     append_output = false; // >>
    bool                     background    = false; // &
};

// ── A pipeline: one or more commands joined by pipes ─────────────────────────
struct Pipeline {
    std::vector<Command> commands;
    bool                 background = false;
};

// ── A "job list": pipelines separated by ; && || ─────────────────────────────
enum class Connector { NONE, SEMICOLON, AND, OR };

struct Statement {
    Pipeline  pipeline;
    Connector next_connector = Connector::NONE;
};

using Script = std::vector<Statement>;

// ── Result returned by built-ins and executor ────────────────────────────────
struct ExecResult {
    int  exit_code = 0;
    bool should_exit = false;   // set by the 'exit' builtin
};

} // namespace sz
