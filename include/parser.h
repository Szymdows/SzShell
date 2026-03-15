#pragma once
#include "common.h"

namespace sz {

// ─────────────────────────────────────────────────────────────────────────────
//  Parser — turns a token list into a Script (list of Statements).
// ─────────────────────────────────────────────────────────────────────────────
class Parser {
public:
    explicit Parser(std::vector<Token> tokens);

    // Returns a parsed Script or an empty script on error.
    Script parse();

private:
    std::vector<Token> m_tokens;
    size_t             m_pos = 0;

    Token       peek(size_t offset = 0) const;
    Token       advance();
    bool        at_end() const;

    Statement   parse_statement();
    Pipeline    parse_pipeline();
    Command     parse_command();
};

} // namespace sz
