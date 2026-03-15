// ─────────────────────────────────────────────────────────────────────────────
//  SzShell — platform.cpp
//  All platform-specific code lives here so the rest stays clean.
// ─────────────────────────────────────────────────────────────────────────────
#include "platform.h"

#include <cstring>
#include <array>

#ifdef SZSHELL_WINDOWS
    #include <fcntl.h>   // _O_RDONLY for MinGW
#endif

namespace sz {
namespace platform {

// ─────────────────────────────────────────────────────────────────────────────
//  ANSI colours on Windows
// ─────────────────────────────────────────────────────────────────────────────
void enable_ansi_colors() {
#ifdef SZSHELL_WINDOWS
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD mode = 0;
    if (!GetConsoleMode(h, &mode)) return;
    mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(h, mode);
#endif
}

// ─────────────────────────────────────────────────────────────────────────────
//  Current working directory
// ─────────────────────────────────────────────────────────────────────────────
std::string get_cwd() {
#ifdef SZSHELL_WINDOWS
    std::array<char, MAX_PATH> buf{};
    if (_getcwd(buf.data(), MAX_PATH)) return buf.data();
#else
    std::array<char, 4096> buf{};
    if (::getcwd(buf.data(), buf.size())) return buf.data();
#endif
    return ".";
}

bool set_cwd(const std::string& path) {
#ifdef SZSHELL_WINDOWS
    return _chdir(path.c_str()) == 0;
#else
    return ::chdir(path.c_str()) == 0;
#endif
}

// ─────────────────────────────────────────────────────────────────────────────
//  Home directory
// ─────────────────────────────────────────────────────────────────────────────
std::string get_home_dir() {
#ifdef SZSHELL_WINDOWS
    const char* home = ::getenv("USERPROFILE");
    if (!home) home = ::getenv("HOMEDRIVE");
    return home ? home : "C:\\";
#else
    const char* home = ::getenv("HOME");
    if (home) return home;
    struct passwd* pw = ::getpwuid(::getuid());
    return pw ? pw->pw_dir : "/";
#endif
}

// ─────────────────────────────────────────────────────────────────────────────
//  Hostname / username
// ─────────────────────────────────────────────────────────────────────────────
std::string get_hostname() {
#ifdef SZSHELL_WINDOWS
    std::array<char, 256> buf{};
    DWORD sz = static_cast<DWORD>(buf.size());
    if (GetComputerNameA(buf.data(), &sz)) return buf.data();
    return "windows";
#else
    std::array<char, 256> buf{};
    if (::gethostname(buf.data(), buf.size()) == 0) return buf.data();
    return "localhost";
#endif
}

std::string get_username() {
#ifdef SZSHELL_WINDOWS
    std::array<char, 256> buf{};
    DWORD sz = static_cast<DWORD>(buf.size());
    if (GetUserNameA(buf.data(), &sz)) return buf.data();
    return "user";
#else
    const char* u = ::getenv("USER");
    if (u) return u;
    struct passwd* pw = ::getpwuid(::getuid());
    return pw ? pw->pw_name : "user";
#endif
}

// ─────────────────────────────────────────────────────────────────────────────
//  Pipe
// ─────────────────────────────────────────────────────────────────────────────
bool create_pipe(Pipe& p) {
#ifdef SZSHELL_WINDOWS
    SECURITY_ATTRIBUTES sa{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE r, w;
    if (!CreatePipe(&r, &w, &sa, 0)) return false;
    p.read_fd  = _open_osfhandle(reinterpret_cast<intptr_t>(r), _O_RDONLY);
    p.write_fd = _open_osfhandle(reinterpret_cast<intptr_t>(w), 0);
    return true;
#else
    int fds[2];
    if (::pipe(fds) != 0) return false;
    p.read_fd  = fds[0];
    p.write_fd = fds[1];
    return true;
#endif
}

void close_fd(int fd) {
    if (fd < 0) return;
#ifdef SZSHELL_WINDOWS
    _close(fd);
#else
    ::close(fd);
#endif
}

// ─────────────────────────────────────────────────────────────────────────────
//  is_executable / which
// ─────────────────────────────────────────────────────────────────────────────
bool is_executable(const std::string& path) {
#ifdef SZSHELL_WINDOWS
    // On Windows check common executable extensions
    std::vector<std::string> exts = {".exe", ".bat", ".cmd", ".com"};
    for (auto& ext : exts) {
        std::string p = path;
        // If path already has extension, check directly
        if (p.size() >= ext.size() &&
            _stricmp(p.c_str() + p.size() - ext.size(), ext.c_str()) == 0) {
            return GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES;
        }
    }
    // Try appending extensions
    for (auto& ext : exts) {
        std::string p = path + ext;
        if (GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES)
            return true;
    }
    return false;
#else
    return ::access(path.c_str(), X_OK) == 0;
#endif
}

std::optional<std::string> which(const std::string& name) {
    // If it already looks like a path, resolve it directly
    if (name.find(PATH_SEP) != std::string::npos) {
        if (is_executable(name)) return name;
        return std::nullopt;
    }

    const char* path_env = ::getenv("PATH");
    if (!path_env) return std::nullopt;

    std::string path_str(path_env);
#ifdef SZSHELL_WINDOWS
    char sep = ';';
    std::vector<std::string> exts = {".exe", ".bat", ".cmd", ".com", ""};
#else
    char sep = ':';
    std::vector<std::string> exts = {""};
#endif

    std::istringstream ss(path_str);
    std::string dir;
    while (std::getline(ss, dir, sep)) {
        if (dir.empty()) continue;
        for (auto& ext : exts) {
            std::string full = dir + PATH_SEP_STR + name + ext;
            if (is_executable(full)) return full;
        }
    }
    return std::nullopt;
}

// ─────────────────────────────────────────────────────────────────────────────
//  spawn — launch a child process
// ─────────────────────────────────────────────────────────────────────────────

#ifdef SZSHELL_WINDOWS

ProcessResult spawn(const Command& cmd, int stdin_fd, int stdout_fd, int stderr_fd) {
    if (cmd.args.empty()) return {0, false};

    // Resolve binary
    std::optional<std::string> bin = which(cmd.args[0]);
    if (!bin) {
        std::cerr << "szshell: " << cmd.args[0] << ": command not found\n";
        return {EXIT_CMD_NOT_FOUND, false};
    }

    // Build command line string
    std::string cmdline;
    for (size_t i = 0; i < cmd.args.size(); ++i) {
        if (i > 0) cmdline += ' ';
        bool needs_quote = cmd.args[i].find(' ') != std::string::npos;
        if (needs_quote) cmdline += '"';
        cmdline += cmd.args[i];
        if (needs_quote) cmdline += '"';
    }

    STARTUPINFOA si{};
    si.cb        = sizeof(si);
    si.dwFlags   = STARTF_USESTDHANDLES;

    // Helper: get HANDLE for fd or inherit
    auto fd_to_handle = [](int fd, DWORD std_type) -> HANDLE {
        if (fd >= 0) return reinterpret_cast<HANDLE>(_get_osfhandle(fd));
        return GetStdHandle(std_type);
    };

    si.hStdInput  = fd_to_handle(stdin_fd,  STD_INPUT_HANDLE);
    si.hStdOutput = fd_to_handle(stdout_fd, STD_OUTPUT_HANDLE);
    si.hStdError  = fd_to_handle(stderr_fd, STD_ERROR_HANDLE);

    // Handle redirections
    HANDLE hIn  = INVALID_HANDLE_VALUE;
    HANDLE hOut = INVALID_HANDLE_VALUE;
    HANDLE hErr = INVALID_HANDLE_VALUE;

    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};

    if (!cmd.input_file.empty()) {
        hIn = CreateFileA(cmd.input_file.c_str(), GENERIC_READ, FILE_SHARE_READ,
                          &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        si.hStdInput = hIn;
    }
    if (!cmd.output_file.empty()) {
        DWORD creation = cmd.append_output ? OPEN_ALWAYS : CREATE_ALWAYS;
        hOut = CreateFileA(cmd.output_file.c_str(), GENERIC_WRITE, 0,
                           &sa, creation, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (cmd.append_output) SetFilePointer(hOut, 0, nullptr, FILE_END);
        si.hStdOutput = hOut;
    }
    if (!cmd.error_file.empty()) {
        hErr = CreateFileA(cmd.error_file.c_str(), GENERIC_WRITE, 0,
                           &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        si.hStdError = hErr;
    }

    PROCESS_INFORMATION pi{};
    BOOL ok = CreateProcessA(
        nullptr,
        const_cast<char*>(cmdline.c_str()),
        nullptr, nullptr, TRUE, 0, nullptr, nullptr,
        &si, &pi
    );

    if (hIn  != INVALID_HANDLE_VALUE) CloseHandle(hIn);
    if (hOut != INVALID_HANDLE_VALUE) CloseHandle(hOut);
    if (hErr != INVALID_HANDLE_VALUE) CloseHandle(hErr);

    if (!ok) {
        std::cerr << "szshell: failed to start " << cmd.args[0] << "\n";
        return {EXIT_CMD_NOT_FOUND, false};
    }

    if (!cmd.background) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD exit_code = 0;
        GetExitCodeProcess(pi.hProcess, &exit_code);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        return {static_cast<int>(exit_code), true};
    } else {
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        return {0, true};
    }
}

#else // ── Unix (Linux / macOS) ───────────────────────────────────────────────

ProcessResult spawn(const Command& cmd, int stdin_fd, int stdout_fd, int stderr_fd) {
    if (cmd.args.empty()) return {0, false};

    std::optional<std::string> bin = which(cmd.args[0]);
    if (!bin) {
        std::cerr << "szshell: " << cmd.args[0] << ": command not found\n";
        return {sz::EXIT_CMD_NOT_FOUND, false};
    }

    pid_t pid = ::fork();
    if (pid < 0) {
        perror("szshell: fork");
        return {1, false};
    }

    if (pid == 0) {
        // ── Child ────────────────────────────────────────────────────────────

        // Pipe overrides
        if (stdin_fd  >= 0) { ::dup2(stdin_fd,  STDIN_FILENO);  ::close(stdin_fd);  }
        if (stdout_fd >= 0) { ::dup2(stdout_fd, STDOUT_FILENO); ::close(stdout_fd); }
        if (stderr_fd >= 0) { ::dup2(stderr_fd, STDERR_FILENO); ::close(stderr_fd); }

        // File redirections
        if (!cmd.input_file.empty()) {
            int fd = ::open(cmd.input_file.c_str(), O_RDONLY);
            if (fd < 0) { perror(cmd.input_file.c_str()); _exit(1); }
            ::dup2(fd, STDIN_FILENO); ::close(fd);
        }
        if (!cmd.output_file.empty()) {
            int flags = O_WRONLY | O_CREAT | (cmd.append_output ? O_APPEND : O_TRUNC);
            int fd = ::open(cmd.output_file.c_str(), flags, 0644);
            if (fd < 0) { perror(cmd.output_file.c_str()); _exit(1); }
            ::dup2(fd, STDOUT_FILENO); ::close(fd);
        }
        if (!cmd.error_file.empty()) {
            int fd = ::open(cmd.error_file.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) { perror(cmd.error_file.c_str()); _exit(1); }
            ::dup2(fd, STDERR_FILENO); ::close(fd);
        }

        // Build argv
        std::vector<char*> argv;
        for (auto& a : cmd.args)
            argv.push_back(const_cast<char*>(a.c_str()));
        argv.push_back(nullptr);

        ::execv(bin->c_str(), argv.data());
        // execv only returns on error
        std::cerr << "szshell: " << cmd.args[0] << ": " << std::strerror(errno) << "\n";
        _exit(127);
    }

    // ── Parent ───────────────────────────────────────────────────────────────
    if (cmd.background) {
        std::cout << "[" << pid << "]\n";
        return {0, true};
    }

    int status = 0;
    ::waitpid(pid, &status, 0);

    int exit_code = WIFEXITED(status)   ? WEXITSTATUS(status)
                  : WIFSIGNALED(status) ? 128 + WTERMSIG(status)
                  : 1;
    return {exit_code, true};
}

#endif

} // namespace platform
} // namespace sz
