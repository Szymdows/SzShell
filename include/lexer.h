#pragma once
#include "common.h"

namespace sz {

// ─────────────────────────────────────────────────────────────────────────────
//  Lexer — turns a raw input string into a flat list of Tokens.
// ─────────────────────────────────────────────────────────────────────────────
class Lexer {
public:
    explicit Lexer(const std::string& input);

    // Tokenise the entire input and return the token list.
    std::vector<Token> tokenize();

private:
    const std::string& m_input;
    size_t             m_pos = 0;

    char        peek(size_t offset = 0) const;
    char        advance();
    void        skip_whitespace();
    std::string read_word();
    std::string read_single_quoted();
    std::string read_double_quoted();
    std::string expand_variable(const std::string& name);
    std::string expand_subshell(const std::string& cmd);
};

} // namespace sz
