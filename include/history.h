#pragma once
#include "common.h"

namespace sz {

// ─────────────────────────────────────────────────────────────────────────────
//  History — stores command history and persists it to ~/.szshell_history
// ─────────────────────────────────────────────────────────────────────────────
class History {
public:
    static constexpr size_t DEFAULT_MAX = 1000;

    explicit History(size_t max_size = DEFAULT_MAX);

    void   add(const std::string& line);
    void   load(const std::string& path);
    void   save(const std::string& path) const;

    const std::vector<std::string>& entries() const { return m_entries; }
    size_t size() const { return m_entries.size(); }
    void   clear() { m_entries.clear(); }

private:
    std::vector<std::string> m_entries;
    size_t                   m_max_size;
};

} // namespace sz
