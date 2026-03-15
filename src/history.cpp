// ─────────────────────────────────────────────────────────────────────────────
//  SzShell — history.cpp
// ─────────────────────────────────────────────────────────────────────────────
#include "history.h"

namespace sz {

History::History(size_t max_size) : m_max_size(max_size) {}

void History::add(const std::string& line) {
    if (line.empty()) return;
    // Avoid duplicate consecutive entries (like bash HISTCONTROL=ignoredups)
    if (!m_entries.empty() && m_entries.back() == line) return;

    m_entries.push_back(line);
    if (m_entries.size() > m_max_size)
        m_entries.erase(m_entries.begin());
}

void History::load(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) return;
    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty())
            m_entries.push_back(line);
    }
    // Trim to max
    if (m_entries.size() > m_max_size)
        m_entries.erase(m_entries.begin(),
                        m_entries.begin() + (m_entries.size() - m_max_size));
}

void History::save(const std::string& path) const {
    std::ofstream f(path, std::ios::out | std::ios::trunc);
    if (!f.is_open()) return;
    for (auto& entry : m_entries)
        f << entry << "\n";
}

} // namespace sz
