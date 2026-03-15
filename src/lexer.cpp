// ─────────────────────────────────────────────────────────────────────────────
//  SzShell — lexer.cpp
// ─────────────────────────────────────────────────────────────────────────────
#include "lexer.h"
#include "environment.h"

// ── Platform headers needed only for expand_subshell ─────────────────────────
#ifdef SZSHELL_WINDOWS
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
#else
    #include <unistd.h>
#endif

// ── Globals defined in shell.cpp ─────────────────────────────────────────────
// g_env   : the live environment for $VAR expansion
// g_eval_fn: function pointer set by Shell constructor — lets us call eval()
//            without including shell.h and creating a circular dependency.
extern sz::Environment* g_env;
using EvalFn = std::string (*)(const std::string&);
extern EvalFn g_eval_fn;

namespace sz {

Lexer::Lexer(const std::string& input) : m_input(input) {}

char Lexer::peek(size_t offset) const {
    size_t idx = m_pos + offset;
    return (idx < m_input.size()) ? m_input[idx] : '\0';
}

char Lexer::advance() {
    return (m_pos < m_input.size()) ? m_input[m_pos++] : '\0';
}

void Lexer::skip_whitespace() {
    while (m_pos < m_input.size() &&
           (m_input[m_pos] == ' ' || m_input[m_pos] == '\t'))
        ++m_pos;
}

// ── Variable expansion ───────────────────────────────────────────────────────
std::string Lexer::expand_variable(const std::string& name) {
    if (g_env) return g_env->get(name);
    const char* val = ::getenv(name.c_str());
    return val ? val : "";
}

// ── Subshell expansion $(...) ────────────────────────────────────────────────
std::string Lexer::expand_subshell(const std::string& cmd) {
    if (!g_eval_fn) return "";

    // Build a temp file path
    std::string tmp_path;
#ifdef SZSHELL_WINDOWS
    char dir_buf[MAX_PATH];
    char file_buf[MAX_PATH];
    GetTempPathA(MAX_PATH, dir_buf);
    GetTempFileNameA(dir_buf, "szs", 0, file_buf);
    tmp_path = file_buf;
#else
    char tmpl[] = "/tmp/szshell_subXXXXXX";
    int fd = ::mkstemp(tmpl);
    if (fd >= 0) ::close(fd);
    tmp_path = tmpl;
#endif

    // Run the subcommand, redirecting its output to the temp file
    std::string redirected = cmd + " > \"" + tmp_path + "\"";
    if (g_eval_fn) g_eval_fn(redirected);

    // Read back the captured output
    std::ifstream f(tmp_path);
    std::string output((std::istreambuf_iterator<char>(f)),
                        std::istreambuf_iterator<char>());
    f.close();

    // Delete the temp file
#ifdef SZSHELL_WINDOWS
    DeleteFileA(tmp_path.c_str());
#else
    ::unlink(tmp_path.c_str());
#endif

    // Trim trailing newlines — standard shell behaviour
    while (!output.empty() &&
           (output.back() == '\n' || output.back() == '\r'))
        output.pop_back();

    return output;
}

// ── Single-quoted string — no expansion ─────────────────────────────────────
std::string Lexer::read_single_quoted() {
    advance(); // consume opening '
    std::string result;
    while (m_pos < m_input.size() && m_input[m_pos] != '\'')
        result += advance();
    if (m_pos < m_input.size()) advance(); // consume closing '
    return result;
}

// ── Double-quoted string — $VAR, $(...), \escapes expanded ──────────────────
std::string Lexer::read_double_quoted() {
    advance(); // consume opening "
    std::string result;
    while (m_pos < m_input.size() && m_input[m_pos] != '"') {
        char c = peek();
        if (c == '\\') {
            advance();
            char esc = advance();
            switch (esc) {
                case 'n':  result += '\n'; break;
                case 't':  result += '\t'; break;
                case '"':  result += '"';  break;
                case '\\': result += '\\'; break;
                case '$':  result += '$';  break;
                default:   result += '\\'; result += esc; break;
            }
        } else if (c == '$') {
            advance(); // skip $
            if (peek() == '(') {
                advance(); // skip (
                std::string subcmd;
                int depth = 1;
                while (m_pos < m_input.size() && depth > 0) {
                    char ch = advance();
                    if      (ch == '(') { ++depth; subcmd += ch; }
                    else if (ch == ')') { --depth; if (depth > 0) subcmd += ch; }
                    else                  subcmd += ch;
                }
                result += expand_subshell(subcmd);
            } else if (peek() == '{') {
                advance(); // skip {
                std::string name;
                while (m_pos < m_input.size() && m_input[m_pos] != '}')
                    name += advance();
                if (m_pos < m_input.size()) advance(); // skip }
                result += expand_variable(name);
            } else if (peek() == '?') {
                advance();
                result += expand_variable("?");
            } else {
                std::string name;
                while (m_pos < m_input.size() &&
                       (std::isalnum((unsigned char)m_input[m_pos]) ||
                        m_input[m_pos] == '_'))
                    name += advance();
                result += expand_variable(name);
            }
        } else {
            result += advance();
        }
    }
    if (m_pos < m_input.size()) advance(); // consume closing "
    return result;
}

// ── Regular unquoted word ────────────────────────────────────────────────────
std::string Lexer::read_word() {
    std::string result;
    while (m_pos < m_input.size()) {
        char c = peek();

        if (c == '\'') { result += read_single_quoted(); continue; }
        if (c == '"' ) { result += read_double_quoted(); continue; }

        if (c == '\\' && m_pos + 1 < m_input.size()) {
            advance();
            result += advance();
            continue;
        }

        if (c == '$') {
            advance();
            if (peek() == '(') {
                advance(); // skip (
                std::string subcmd;
                int depth = 1;
                while (m_pos < m_input.size() && depth > 0) {
                    char ch = advance();
                    if      (ch == '(') { ++depth; subcmd += ch; }
                    else if (ch == ')') { --depth; if (depth > 0) subcmd += ch; }
                    else                  subcmd += ch;
                }
                result += expand_subshell(subcmd);
            } else if (peek() == '{') {
                advance(); // skip {
                std::string name;
                while (m_pos < m_input.size() && m_input[m_pos] != '}')
                    name += advance();
                if (m_pos < m_input.size()) advance(); // skip }
                result += expand_variable(name);
            } else if (peek() == '?') {
                advance();
                result += expand_variable("?");
            } else {
                std::string name;
                while (m_pos < m_input.size() &&
                       (std::isalnum((unsigned char)m_input[m_pos]) ||
                        m_input[m_pos] == '_'))
                    name += advance();
                if (!name.empty()) result += expand_variable(name);
                else               result += '$';
            }
            continue;
        }

        // Stop at shell meta-characters
        if (c == ' ' || c == '\t' || c == '\n' || c == '|' || c == '&' ||
            c == ';' || c == '<'  || c == '>'  || c == '#')
            break;

        result += advance();
    }
    return result;
}

// ── Main tokeniser ───────────────────────────────────────────────────────────
std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;

    while (m_pos < m_input.size()) {
        skip_whitespace();
        if (m_pos >= m_input.size()) break;

        char c = peek();

        // Comment — skip to end of line
        if (c == '#') {
            while (m_pos < m_input.size() && m_input[m_pos] != '\n')
                ++m_pos;
            continue;
        }

        // Newline
        if (c == '\n') {
            advance();
            tokens.push_back({TokenType::NEWLINE, "\n"});
            continue;
        }

        // | and ||
        if (c == '|') {
            advance();
            if (peek() == '|') { advance(); tokens.push_back({TokenType::OR,   "||"}); }
            else                             tokens.push_back({TokenType::PIPE, "|" });
            continue;
        }

        // & and &&
        if (c == '&') {
            advance();
            if (peek() == '&') { advance(); tokens.push_back({TokenType::AND,        "&&"}); }
            else                             tokens.push_back({TokenType::BACKGROUND, "&" });
            continue;
        }

        // ;
        if (c == ';') {
            advance();
            tokens.push_back({TokenType::SEMICOLON, ";"});
            continue;
        }

        // <
        if (c == '<') {
            advance();
            tokens.push_back({TokenType::REDIRECT_IN, "<"});
            continue;
        }

        // > and >>
        if (c == '>') {
            advance();
            if (peek() == '>') {
                advance();
                tokens.push_back({TokenType::REDIRECT_APPEND, ">>"});
            } else {
                tokens.push_back({TokenType::REDIRECT_OUT, ">"});
            }
            continue;
        }

        // 2> (stderr redirect)
        if (c == '2' && peek(1) == '>') {
            advance(); advance();
            tokens.push_back({TokenType::REDIRECT_ERR, "2>"});
            continue;
        }

        // Regular word
        std::string word = read_word();
        if (!word.empty())
            tokens.push_back({TokenType::WORD, word});
    }

    tokens.push_back({TokenType::END_OF_INPUT, ""});
    return tokens;
}

} // namespace sz
