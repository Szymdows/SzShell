#pragma once
#include "common.h"
#include <unordered_set>

namespace sz {

// ─────────────────────────────────────────────────────────────────────────────
//  Environment — manages shell variables and the process environment.
// ─────────────────────────────────────────────────────────────────────────────
class Environment {
public:
    Environment();

    void        set(const std::string& name, const std::string& value);
    std::string get(const std::string& name) const;
    bool        has(const std::string& name) const;
    void        unset(const std::string& name);

    // Export to the OS environment (for child processes).
    void        export_var(const std::string& name);
    bool        is_exported(const std::string& name) const;

    // Return all variables as KEY=VALUE pairs.
    std::vector<std::string> all_as_pairs() const;

    // Expand $VAR and ${VAR} references inside a string.
    std::string expand(const std::string& s) const;

    // Aliases
    void        set_alias(const std::string& name, const std::string& value);
    std::optional<std::string> get_alias(const std::string& name) const;
    void        unset_alias(const std::string& name);
    const std::unordered_map<std::string,std::string>& all_aliases() const;

private:
    std::unordered_map<std::string, std::string> m_vars;
    std::unordered_map<std::string, std::string> m_aliases;
    std::unordered_set<std::string>              m_exported;

    void load_from_environ();
};

} // namespace sz
