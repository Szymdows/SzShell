#pragma once
#include "common.h"
#include "environment.h"
#include "history.h"
#include "builtins.h"
#include "executor.h"

namespace sz {

// ─────────────────────────────────────────────────────────────────────────────
//  Shell — the top-level object that owns all state and drives the REPL.
// ─────────────────────────────────────────────────────────────────────────────
class Shell {
public:
    Shell();
    ~Shell();

    // Entry points
    int run_interactive();              // REPL
    int run_script(const std::string& path, const std::vector<std::string>& args = {});
    int run_command_string(const std::string& cmd); // szshell -c "..."

    // Accessors used by Executor / Builtins
    Environment& env()          { return m_env; }
    History&     history()      { return m_history; }
    Builtins&    builtins()     { return m_builtins; }
    Executor&    executor()     { return m_executor; }

    int          last_exit_code() const   { return m_last_exit; }
    void         set_last_exit(int code)  { m_last_exit = code; }

    bool         should_exit() const      { return m_should_exit; }
    void         request_exit(int code = 0);

    // Evaluate a single input line (used by REPL and 'source').
    ExecResult   eval(const std::string& line);

private:
    Environment m_env;
    History     m_history;
    Builtins    m_builtins;
    Executor    m_executor;

    int  m_last_exit    = 0;
    bool m_should_exit  = false;
    int  m_exit_code    = 0;

    std::string m_history_path;

    // ── REPL helpers ─────────────────────────────────────────────────────────
    std::string build_prompt() const;
    std::string read_line();
    void        handle_sigint();
    void        load_rc_file();
};

} // namespace sz
