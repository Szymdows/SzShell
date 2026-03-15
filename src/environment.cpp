// ─────────────────────────────────────────────────────────────────────────────
//  SzShell — environment.cpp
// ─────────────────────────────────────────────────────────────────────────────
#include "environment.h"

#ifdef SZSHELL_WINDOWS
    extern char** _environ;
#else
    extern char** environ;
#endif

namespace sz {

Environment::Environment() {
    load_from_environ();
}

void Environment::load_from_environ() {
#ifdef SZSHELL_WINDOWS
    char** env = _environ;
#else
    char** env = environ;
#endif
    if (!env) return;
    for (int i = 0; env[i]; ++i) {
        std::string entry(env[i]);
        auto pos = entry.find('=');
        if (pos != std::string::npos) {
            std::string key = entry.substr(0, pos);
            std::string val = entry.substr(pos + 1);
            m_vars[key]     = val;
            m_exported.insert(key);
        }
    }
}

void Environment::set(const std::string& name, const std::string& value) {
    m_vars[name] = value;
}

std::string Environment::get(const std::string& name) const {
    auto it = m_vars.find(name);
    if (it != m_vars.end()) return it->second;
    return "";
}

bool Environment::has(const std::string& name) const {
    return m_vars.count(name) > 0;
}

void Environment::unset(const std::string& name) {
    m_vars.erase(name);
    m_exported.erase(name);
#ifdef SZSHELL_WINDOWS
    _putenv_s(name.c_str(), "");
#else
    ::unsetenv(name.c_str());
#endif
}

void Environment::export_var(const std::string& name) {
    m_exported.insert(name);
    auto it = m_vars.find(name);
    if (it != m_vars.end()) {
#ifdef SZSHELL_WINDOWS
        _putenv_s(name.c_str(), it->second.c_str());
#else
        ::setenv(name.c_str(), it->second.c_str(), 1);
#endif
    }
}

bool Environment::is_exported(const std::string& name) const {
    return m_exported.count(name) > 0;
}

std::vector<std::string> Environment::all_as_pairs() const {
    std::vector<std::string> result;
    result.reserve(m_vars.size());
    for (auto& [k, v] : m_vars)
        result.push_back(k + "=" + v);
    return result;
}

std::string Environment::expand(const std::string& s) const {
    std::string result;
    result.reserve(s.size());
    for (size_t i = 0; i < s.size(); ) {
        if (s[i] == '$' && i + 1 < s.size()) {
            ++i;
            if (s[i] == '{') {
                ++i;
                std::string name;
                while (i < s.size() && s[i] != '}') name += s[i++];
                if (i < s.size()) ++i; // skip }
                result += get(name);
            } else {
                std::string name;
                while (i < s.size() && (std::isalnum(s[i]) || s[i] == '_'))
                    name += s[i++];
                if (!name.empty()) result += get(name);
                else               result += '$';
            }
        } else {
            result += s[i++];
        }
    }
    return result;
}

// ── Aliases ──────────────────────────────────────────────────────────────────
void Environment::set_alias(const std::string& name, const std::string& value) {
    m_aliases[name] = value;
}

std::optional<std::string> Environment::get_alias(const std::string& name) const {
    auto it = m_aliases.find(name);
    if (it != m_aliases.end()) return it->second;
    return std::nullopt;
}

void Environment::unset_alias(const std::string& name) {
    m_aliases.erase(name);
}

const std::unordered_map<std::string,std::string>& Environment::all_aliases() const {
    return m_aliases;
}

} // namespace sz
