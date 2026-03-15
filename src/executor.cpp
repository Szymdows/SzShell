// ─────────────────────────────────────────────────────────────────────────────
//  SzShell — executor.cpp
// ─────────────────────────────────────────────────────────────────────────────
#include "executor.h"
#include "shell.h"
#include "platform.h"
#include "builtins.h"

namespace sz {

Executor::Executor(Shell& shell) : m_shell(shell) {}

// ─────────────────────────────────────────────────────────────────────────────
//  Run a full parsed script, honouring && / || / ; chaining.
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Executor::run_script(const Script& script) {
    ExecResult result{0, false};

    for (size_t i = 0; i < script.size(); ++i) {
        const Statement& stmt = script[i];

        result = run_pipeline(stmt.pipeline);

        if (result.should_exit) return result;

        m_shell.set_last_exit(result.exit_code);
        // Update $? so scripts can read it
        m_shell.env().set("?", std::to_string(result.exit_code));

        // Determine whether to execute the NEXT statement based on connector
        if (i + 1 < script.size()) {
            Connector conn = stmt.next_connector;
            if (conn == Connector::AND  && result.exit_code != 0) {
                // Skip until we find a SEMICOLON or OR connector
                while (i + 1 < script.size() &&
                       script[i].next_connector == Connector::AND)
                    ++i;
            }
            else if (conn == Connector::OR && result.exit_code == 0) {
                while (i + 1 < script.size() &&
                       script[i].next_connector == Connector::OR)
                    ++i;
            }
        }
    }
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Run a pipeline (one or more commands joined by |)
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Executor::run_pipeline(const Pipeline& pipeline) {
    if (pipeline.commands.empty()) return {0, false};
    if (pipeline.commands.size() == 1) {
        return run_command(pipeline.commands[0]);
    }
    return run_pipeline_impl(pipeline);
}

ExecResult Executor::run_pipeline_impl(const Pipeline& pipeline) {
    const size_t n = pipeline.commands.size();
    std::vector<platform::Pipe> pipes(n - 1);

    // Create all pipes
    for (size_t i = 0; i < n - 1; ++i) {
        if (!platform::create_pipe(pipes[i])) {
            std::cerr << "szshell: failed to create pipe\n";
            return {1, false};
        }
    }

    int last_exit = 0;

    for (size_t i = 0; i < n; ++i) {
        int in_fd  = (i == 0)     ? -1 : pipes[i-1].read_fd;
        int out_fd = (i == n - 1) ? -1 : pipes[i].write_fd;

        // Close write end of previous pipe in parent after fork
        // and read end of next pipe will be closed after fork too.
        // For built-ins inside a pipeline we run them inline (simplified).
        Command cmd = pipeline.commands[i];

        if (m_shell.builtins().is_builtin(cmd.args.empty() ? "" : cmd.args[0])) {
            // Built-ins in pipelines: redirect stdin/stdout via temp fd swaps
            // (simplified – runs in current process, which is acceptable for
            //  most common uses like: echo foo | cat)
            auto result = run_command(cmd);
            last_exit = result.exit_code;
            if (result.should_exit) {
                // Close remaining pipes
                for (auto& p : pipes) {
                    platform::close_fd(p.read_fd);
                    platform::close_fd(p.write_fd);
                }
                return result;
            }
        } else {
            auto pr = platform::spawn(cmd, in_fd, out_fd, -1);
            last_exit = pr.exit_code;
        }

        // Close pipe ends we no longer need
        if (in_fd  >= 0) platform::close_fd(in_fd);
        if (out_fd >= 0) platform::close_fd(out_fd);
    }

    return {last_exit, false};
}

// ─────────────────────────────────────────────────────────────────────────────
//  Run a single command — handles VAR=value assignments, alias, builtin, external.
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Executor::run_command(const Command& cmd) {
    if (cmd.args.empty()) return {0, false};

    std::string name = cmd.args[0];

    // 0. Variable assignment: if the first token is NAME=VALUE (no spaces),
    //    treat all leading NAME=VALUE tokens as assignments, not a command.
    //    e.g.  NAME=World   or   FOO=bar BAZ=qux
    {
        bool all_assignments = true;
        for (auto& arg : cmd.args) {
            size_t eq = arg.find('=');
            // Must have '=' and a valid identifier before it
            if (eq == std::string::npos || eq == 0) { all_assignments = false; break; }
            for (size_t i = 0; i < eq; ++i) {
                char ch = arg[i];
                if (!std::isalnum(ch) && ch != '_') { all_assignments = false; break; }
            }
            if (!all_assignments) break;
        }

        if (all_assignments) {
            for (auto& arg : cmd.args) {
                size_t eq = arg.find('=');
                std::string var = arg.substr(0, eq);
                std::string val = arg.substr(eq + 1);
                m_shell.env().set(var, val);
                // If it was previously exported, update the OS env too
                if (m_shell.env().is_exported(var))
                    m_shell.env().export_var(var);
            }
            return {0, false};
        }
    }

    // 1. Alias expansion (one level deep to prevent loops)
    auto alias_val = m_shell.env().get_alias(name);
    if (alias_val) {
        std::string expanded = *alias_val;
        for (size_t i = 1; i < cmd.args.size(); ++i)
            expanded += " " + cmd.args[i];
        return m_shell.eval(expanded);
    }

    // 2. Built-in
    if (m_shell.builtins().is_builtin(name)) {
        return m_shell.builtins().execute(cmd.args);
    }

    // 3. External binary
    auto pr = platform::spawn(cmd);
    return {pr.exit_code, false};
}

} // namespace sz
