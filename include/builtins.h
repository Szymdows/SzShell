#pragma once
#include "common.h"

namespace sz {

class Shell; // forward declaration

// ─────────────────────────────────────────────────────────────────────────────
//  Builtins — implements all shell built-in commands.
//  Each builtin receives the full arg list and a reference to the shell.
// ─────────────────────────────────────────────────────────────────────────────
class Builtins {
public:
    using BuiltinFn = std::function<ExecResult(const std::vector<std::string>&, Shell&)>;

    explicit Builtins(Shell& shell);

    // Returns true if name is a known builtin.
    bool is_builtin(const std::string& name) const;

    // Execute a builtin. Caller must check is_builtin() first.
    ExecResult execute(const std::vector<std::string>& args);

private:
    Shell& m_shell;
    std::unordered_map<std::string, BuiltinFn> m_table;

    void register_all();

    // ── Individual builtins ───────────────────────────────────────────────────
    ExecResult builtin_cd     (const std::vector<std::string>& args);
    ExecResult builtin_pwd    (const std::vector<std::string>& args);
    ExecResult builtin_echo   (const std::vector<std::string>& args);
    ExecResult builtin_exit   (const std::vector<std::string>& args);
    ExecResult builtin_export (const std::vector<std::string>& args);
    ExecResult builtin_unset  (const std::vector<std::string>& args);
    ExecResult builtin_env    (const std::vector<std::string>& args);
    ExecResult builtin_alias  (const std::vector<std::string>& args);
    ExecResult builtin_unalias(const std::vector<std::string>& args);
    ExecResult builtin_history(const std::vector<std::string>& args);
    ExecResult builtin_source (const std::vector<std::string>& args);
    ExecResult builtin_help   (const std::vector<std::string>& args);
    ExecResult builtin_type   (const std::vector<std::string>& args);
    ExecResult builtin_true_  (const std::vector<std::string>& args);
    ExecResult builtin_false_ (const std::vector<std::string>& args);
};

} // namespace sz
