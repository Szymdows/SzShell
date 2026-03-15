// ─────────────────────────────────────────────────────────────────────────────
//  SzShell — builtins.cpp
// ─────────────────────────────────────────────────────────────────────────────
#include "builtins.h"
#include "shell.h"
#include "platform.h"
#include <iomanip>
#include <cstring>

namespace sz {

Builtins::Builtins(Shell& shell) : m_shell(shell) {
    register_all();
}

void Builtins::register_all() {
    using Args = const std::vector<std::string>&;
    auto self  = this;

    m_table["cd"]      = [self](Args a, Shell&) { return self->builtin_cd(a);      };
    m_table["pwd"]     = [self](Args a, Shell&) { return self->builtin_pwd(a);     };
    m_table["echo"]    = [self](Args a, Shell&) { return self->builtin_echo(a);    };
    m_table["exit"]    = [self](Args a, Shell&) { return self->builtin_exit(a);    };
    m_table["export"]  = [self](Args a, Shell&) { return self->builtin_export(a);  };
    m_table["unset"]   = [self](Args a, Shell&) { return self->builtin_unset(a);   };
    m_table["env"]     = [self](Args a, Shell&) { return self->builtin_env(a);     };
    m_table["alias"]   = [self](Args a, Shell&) { return self->builtin_alias(a);   };
    m_table["unalias"] = [self](Args a, Shell&) { return self->builtin_unalias(a); };
    m_table["history"] = [self](Args a, Shell&) { return self->builtin_history(a); };
    m_table["source"]  = [self](Args a, Shell&) { return self->builtin_source(a);  };
    m_table["."]       = [self](Args a, Shell&) { return self->builtin_source(a);  };
    m_table["help"]    = [self](Args a, Shell&) { return self->builtin_help(a);    };
    m_table["type"]    = [self](Args a, Shell&) { return self->builtin_type(a);    };
    m_table["true"]    = [self](Args a, Shell&) { return self->builtin_true_(a);   };
    m_table["false"]   = [self](Args a, Shell&) { return self->builtin_false_(a);  };
}

bool Builtins::is_builtin(const std::string& name) const {
    return m_table.count(name) > 0;
}

ExecResult Builtins::execute(const std::vector<std::string>& args) {
    if (args.empty()) return {0, false};
    auto it = m_table.find(args[0]);
    if (it == m_table.end()) return {EXIT_CMD_NOT_FOUND, false};
    return it->second(args, m_shell);
}

// ─────────────────────────────────────────────────────────────────────────────
//  cd
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Builtins::builtin_cd(const std::vector<std::string>& args) {
    std::string target;

    if (args.size() < 2 || args[1] == "~") {
        target = platform::get_home_dir();
    } else if (args[1] == "-") {
        target = m_shell.env().get("OLDPWD");
        if (target.empty()) {
            std::cerr << "cd: OLDPWD not set\n";
            return {1, false};
        }
        std::cout << target << "\n";
    } else {
        target = args[1];
        // Expand ~ in paths like ~/foo
        if (!target.empty() && target[0] == '~') {
            target = platform::get_home_dir() + target.substr(1);
        }
    }

    std::string old_pwd = platform::get_cwd();

    if (!platform::set_cwd(target)) {
        std::cerr << "cd: " << target << ": " << std::strerror(errno) << "\n";
        return {1, false};
    }

    m_shell.env().set("OLDPWD", old_pwd);
    m_shell.env().set("PWD", platform::get_cwd());
    return {0, false};
}

// ─────────────────────────────────────────────────────────────────────────────
//  pwd
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Builtins::builtin_pwd(const std::vector<std::string>&) {
    std::cout << platform::get_cwd() << "\n";
    return {0, false};
}

// ─────────────────────────────────────────────────────────────────────────────
//  echo
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Builtins::builtin_echo(const std::vector<std::string>& args) {
    bool newline = true;
    size_t start = 1;

    if (args.size() > 1 && args[1] == "-n") {
        newline = false;
        start = 2;
    }

    for (size_t i = start; i < args.size(); ++i) {
        if (i > start) std::cout << ' ';
        // Process \n \t escape sequences in echo
        const std::string& s = args[i];
        for (size_t j = 0; j < s.size(); ++j) {
            if (s[j] == '\\' && j + 1 < s.size()) {
                ++j;
                switch (s[j]) {
                    case 'n': std::cout << '\n'; break;
                    case 't': std::cout << '\t'; break;
                    case '\\': std::cout << '\\'; break;
                    default:  std::cout << '\\' << s[j]; break;
                }
            } else {
                std::cout << s[j];
            }
        }
    }
    if (newline) std::cout << '\n';
    return {0, false};
}

// ─────────────────────────────────────────────────────────────────────────────
//  exit
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Builtins::builtin_exit(const std::vector<std::string>& args) {
    int code = m_shell.last_exit_code();
    if (args.size() >= 2) {
        try { code = std::stoi(args[1]); }
        catch (...) { std::cerr << "exit: invalid argument\n"; }
    }
    m_shell.request_exit(code);
    return {code, true};
}

// ─────────────────────────────────────────────────────────────────────────────
//  export
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Builtins::builtin_export(const std::vector<std::string>& args) {
    if (args.size() == 1) {
        // Print all exported variables
        for (auto& pair : m_shell.env().all_as_pairs()) {
            std::string name = pair.substr(0, pair.find('='));
            if (m_shell.env().is_exported(name))
                std::cout << "export " << pair << "\n";
        }
        return {0, false};
    }

    for (size_t i = 1; i < args.size(); ++i) {
        auto pos = args[i].find('=');
        if (pos != std::string::npos) {
            std::string name = args[i].substr(0, pos);
            std::string val  = args[i].substr(pos + 1);
            m_shell.env().set(name, val);
            m_shell.env().export_var(name);
        } else {
            m_shell.env().export_var(args[i]);
        }
    }
    return {0, false};
}

// ─────────────────────────────────────────────────────────────────────────────
//  unset
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Builtins::builtin_unset(const std::vector<std::string>& args) {
    for (size_t i = 1; i < args.size(); ++i)
        m_shell.env().unset(args[i]);
    return {0, false};
}

// ─────────────────────────────────────────────────────────────────────────────
//  env
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Builtins::builtin_env(const std::vector<std::string>&) {
    for (auto& pair : m_shell.env().all_as_pairs())
        std::cout << pair << "\n";
    return {0, false};
}

// ─────────────────────────────────────────────────────────────────────────────
//  alias / unalias
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Builtins::builtin_alias(const std::vector<std::string>& args) {
    if (args.size() == 1) {
        for (auto& [name, val] : m_shell.env().all_aliases())
            std::cout << "alias " << name << "='" << val << "'\n";
        return {0, false};
    }

    for (size_t i = 1; i < args.size(); ++i) {
        auto pos = args[i].find('=');
        if (pos == std::string::npos) {
            auto v = m_shell.env().get_alias(args[i]);
            if (v) std::cout << "alias " << args[i] << "='" << *v << "'\n";
            else   std::cerr << "alias: " << args[i] << ": not found\n";
        } else {
            std::string name = args[i].substr(0, pos);
            std::string val  = args[i].substr(pos + 1);
            // Strip surrounding quotes from value
            if (val.size() >= 2 &&
                ((val.front() == '\'' && val.back() == '\'') ||
                 (val.front() == '"'  && val.back() == '"')))
                val = val.substr(1, val.size() - 2);
            m_shell.env().set_alias(name, val);
        }
    }
    return {0, false};
}

ExecResult Builtins::builtin_unalias(const std::vector<std::string>& args) {
    if (args.size() < 2) {
        std::cerr << "unalias: usage: unalias name [name ...]\n";
        return {1, false};
    }
    for (size_t i = 1; i < args.size(); ++i)
        m_shell.env().unset_alias(args[i]);
    return {0, false};
}

// ─────────────────────────────────────────────────────────────────────────────
//  history
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Builtins::builtin_history(const std::vector<std::string>& args) {
    size_t limit = m_shell.history().size();
    if (args.size() >= 2) {
        try { limit = std::stoul(args[1]); } catch (...) {}
    }

    auto& entries = m_shell.history().entries();
    size_t start  = (entries.size() > limit) ? entries.size() - limit : 0;
    for (size_t i = start; i < entries.size(); ++i)
        std::cout << std::setw(5) << (i + 1) << "  " << entries[i] << "\n";
    return {0, false};
}

// ─────────────────────────────────────────────────────────────────────────────
//  source / .
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Builtins::builtin_source(const std::vector<std::string>& args) {
    if (args.size() < 2) {
        std::cerr << "source: usage: source <file>\n";
        return {1, false};
    }
    int code = m_shell.run_script(args[1]);
    return {code, false};
}

// ─────────────────────────────────────────────────────────────────────────────
//  type
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Builtins::builtin_type(const std::vector<std::string>& args) {
    if (args.size() < 2) {
        std::cerr << "type: usage: type <name>\n";
        return {1, false};
    }
    int rc = 0;
    for (size_t i = 1; i < args.size(); ++i) {
        const std::string& name = args[i];
        if (m_shell.env().get_alias(name)) {
            auto v = m_shell.env().get_alias(name);
            std::cout << name << " is aliased to '" << *v << "'\n";
        } else if (is_builtin(name)) {
            std::cout << name << " is a shell builtin\n";
        } else {
            auto path = platform::which(name);
            if (path) std::cout << name << " is " << *path << "\n";
            else { std::cerr << name << ": not found\n"; rc = 1; }
        }
    }
    return {rc, false};
}

// ─────────────────────────────────────────────────────────────────────────────
//  help
// ─────────────────────────────────────────────────────────────────────────────
ExecResult Builtins::builtin_help(const std::vector<std::string>&) {
    using namespace platform::ansi;
    std::cout << BOLD << CYAN
              << "+--------------------------------------+\n"
              << "|       SzShell v" << VERSION << " -- Help         |\n"
              << "+--------------------------------------+\n"
              << RESET;
    std::cout << "\nBuilt-in commands:\n\n"
              << "  cd [dir]             Change directory\n"
              << "  pwd                  Print working directory\n"
              << "  echo [-n] [args...]  Print text\n"
              << "  export [NAME=val]    Export variable to environment\n"
              << "  unset NAME...        Unset variable(s)\n"
              << "  env                  Print all environment variables\n"
              << "  alias [name=value]   Define or list aliases\n"
              << "  unalias name...      Remove alias(es)\n"
              << "  source <file>        Execute script in current shell\n"
              << "  .      <file>        Same as source\n"
              << "  type   <name>        Show type of a command\n"
              << "  history [n]          Show command history\n"
              << "  help                 Show this help\n"
              << "  exit [code]          Exit the shell\n"
              << "\nFeatures:\n"
              << "  Pipes:       cmd1 | cmd2\n"
              << "  Redirect:    cmd > file,  cmd >> file,  cmd < file\n"
              << "  Background:  cmd &\n"
              << "  Chain:       cmd1 && cmd2,  cmd1 || cmd2,  cmd1 ; cmd2\n"
              << "  Variables:   $VAR, ${VAR}\n"
              << "  Scripts:     szshell script.sh\n\n";
    return {0, false};
}

ExecResult Builtins::builtin_true_ (const std::vector<std::string>&) { return {0, false}; }
ExecResult Builtins::builtin_false_(const std::vector<std::string>&) { return {1, false}; }

} // namespace sz
