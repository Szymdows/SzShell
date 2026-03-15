// ─────────────────────────────────────────────────────────────────────────────
//  SzShell — shell.cpp
// ─────────────────────────────────────────────────────────────────────────────
#include "shell.h"
#include "lexer.h"
#include "parser.h"
#include "platform.h"

#include <iomanip>

// Global environment pointer used by the Lexer for $VAR expansion.
sz::Environment* g_env = nullptr;

// Function-pointer used by the Lexer for $(...) subshell expansion.
// Using a plain function pointer avoids a circular shell.h <-> lexer.h include.
using EvalFn = std::string (*)(const std::string&);
EvalFn g_eval_fn = nullptr;

// File-scope Shell pointer used only by the eval_trampoline below.
static sz::Shell* g_shell_ptr = nullptr;

// Trampoline called by the Lexer via g_eval_fn for $(...) expansion.
// Defined outside namespace sz so it matches the forward-declared EvalFn type.
static std::string eval_trampoline(const std::string& line) {
    if (g_shell_ptr) g_shell_ptr->eval(line);
    return "";
}

namespace sz {

// ─────────────────────────────────────────────────────────────────────────────
//  Construction / Destruction
// ─────────────────────────────────────────────────────────────────────────────
Shell::Shell()
    : m_builtins(*this)
    , m_executor(*this)
{
    g_env      = &m_env;
    g_shell_ptr = this;
    g_eval_fn   = eval_trampoline;

    // Seed useful variables
    m_env.set("SHELL",   SHELL_NAME);
    m_env.set("VERSION", VERSION);
    m_env.set("PWD",     platform::get_cwd());
    m_env.set("HOME",    platform::get_home_dir());
    m_env.set("?",       "0");

    // History file
    m_history_path = platform::get_home_dir() + PATH_SEP_STR + ".szshell_history";
    m_history.load(m_history_path);

    // Load user rc file (~/.szshellrc)
    load_rc_file();
}

Shell::~Shell() {
    m_history.save(m_history_path);
    g_env       = nullptr;
    g_shell_ptr  = nullptr;
    g_eval_fn    = nullptr;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Exit control
// ─────────────────────────────────────────────────────────────────────────────
void Shell::request_exit(int code) {
    m_should_exit = true;
    m_exit_code   = code;
}

// ─────────────────────────────────────────────────────────────────────────────
//  RC file
// ─────────────────────────────────────────────────────────────────────────────
void Shell::load_rc_file() {
    std::string rc_path = platform::get_home_dir() + PATH_SEP_STR + ".szshellrc";
    std::ifstream f(rc_path);
    if (!f.is_open()) return;

    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty() && line[0] != '#')
            eval(line);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Prompt
// ─────────────────────────────────────────────────────────────────────────────
std::string Shell::build_prompt() const {
    using namespace platform::ansi;

    std::string user = platform::get_username();
    std::string host = platform::get_hostname();
    std::string cwd  = platform::get_cwd();

    // Replace HOME with ~
    std::string home = platform::get_home_dir();
    if (cwd.substr(0, home.size()) == home)
        cwd = "~" + cwd.substr(home.size());

    // colour: user@host in green, cwd in blue
    std::string prompt;
    prompt += std::string(GREEN) + BOLD + user + "@" + host + RESET;
    prompt += ":";
    prompt += std::string(BLUE)  + BOLD + cwd  + RESET;
    prompt += PROMPT_CHAR;
    return prompt;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Read a line (with basic line-editing support via std::getline)
// ─────────────────────────────────────────────────────────────────────────────
std::string Shell::read_line() {
    std::string line;
    std::getline(std::cin, line);
    return line;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Eval — lex → parse → execute one line / string
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Shell::eval(const std::string& line) {
    if (line.empty()) return {0, false};

    Lexer  lexer(line);
    auto   tokens = lexer.tokenize();

    Parser parser(std::move(tokens));
    Script script = parser.parse();

    if (script.empty()) return {0, false};

    return m_executor.run_script(script);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Interactive REPL
// ─────────────────────────────────────────────────────────────────────────────
int Shell::run_interactive() {
    using namespace platform::ansi;

    // Welcome banner
    std::cout << BOLD << CYAN
              << "  ____  ______   ____  _          _ _\n"
              << " / ___||___  /  / ___|| |__   ___| | |\n"
              << " \\___ \\   / /   \\___ \\| '_ \\ / _ \\ | |\n"
              << "  ___) | / /___  ___) | | | |  __/ | |\n"
              << " |____/ /______||____/|_| |_|\\___|_|_|\n"
              << RESET
              << "  " << YELLOW << "v" << VERSION << RESET
              << "  -- Cross-platform Bash-compatible shell\n"
              << "  Type " << BOLD << "help" << RESET
              << " for built-in commands, " << BOLD << "exit" << RESET << " to quit.\n"
              << "  This project was created by Szymdows and the community.\n\n";

    while (!m_should_exit) {
        // Print prompt
        std::cout << build_prompt() << std::flush;

        // Read line — handle EOF (Ctrl+D)
        if (std::cin.eof()) {
            std::cout << "\n";
            break;
        }

        std::string line = read_line();
        if (line.empty()) continue;

        // Add to history
        m_history.add(line);

        // Evaluate
        ExecResult result = eval(line);
        m_last_exit = result.exit_code;
        m_env.set("?", std::to_string(m_last_exit));

        if (result.should_exit) break;
    }

    m_history.save(m_history_path);
    return m_exit_code;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Script mode — run a .sh file
// ─────────────────────────────────────────────────────────────────────────────
int Shell::run_script(const std::string& path,
                      const std::vector<std::string>& args) {
    std::ifstream f(path);
    if (!f.is_open()) {
        std::cerr << SHELL_NAME << ": " << path << ": No such file or directory\n";
        return EXIT_CMD_NOT_FOUND;
    }

    // Set positional parameters $0 $1 $2 ...
    m_env.set("0", path);
    for (size_t i = 0; i < args.size(); ++i)
        m_env.set(std::to_string(i + 1), args[i]);

    // Read entire file (handles multi-line commands correctly)
    std::string content((std::istreambuf_iterator<char>(f)),
                         std::istreambuf_iterator<char>());

    // Strip shebang line if present
    if (content.size() >= 2 && content[0] == '#' && content[1] == '!') {
        auto nl = content.find('\n');
        if (nl != std::string::npos)
            content = content.substr(nl + 1);
    }

    ExecResult result = eval(content);
    return result.exit_code;
}

// ─────────────────────────────────────────────────────────────────────────────
//  -c mode — run a single command string passed as a CLI argument
// ─────────────────────────────────────────────────────────────────────────────
int Shell::run_command_string(const std::string& cmd) {
    ExecResult result = eval(cmd);
    return result.exit_code;
}

} // namespace sz
