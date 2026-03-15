// ─────────────────────────────────────────────────────────────────────────────
//  SzShell — parser.cpp
// ─────────────────────────────────────────────────────────────────────────────
#include "parser.h"

namespace sz {

Parser::Parser(std::vector<Token> tokens)
    : m_tokens(std::move(tokens)) {}

Token Parser::peek(size_t offset) const {
    size_t idx = m_pos + offset;
    if (idx < m_tokens.size()) return m_tokens[idx];
    return {TokenType::END_OF_INPUT, ""};
}

Token Parser::advance() {
    Token t = peek();
    if (!at_end()) ++m_pos;
    return t;
}

bool Parser::at_end() const {
    return m_pos >= m_tokens.size() ||
           m_tokens[m_pos].type == TokenType::END_OF_INPUT;
}

// ── Public entry point ───────────────────────────────────────────────────────
Script Parser::parse() {
    Script script;

    // Skip leading newlines
    while (!at_end() && peek().type == TokenType::NEWLINE)
        advance();

    while (!at_end()) {
        Statement stmt = parse_statement();
        script.push_back(stmt);

        // Skip trailing newlines between statements
        while (!at_end() && peek().type == TokenType::NEWLINE)
            advance();
    }
    return script;
}

// ── Statement ────────────────────────────────────────────────────────────────
Statement Parser::parse_statement() {
    Statement stmt;
    stmt.pipeline = parse_pipeline();

    // Determine what connector follows
    if (!at_end()) {
        TokenType tt = peek().type;
        if (tt == TokenType::SEMICOLON) {
            advance();
            stmt.next_connector = Connector::SEMICOLON;
        } else if (tt == TokenType::AND) {
            advance();
            stmt.next_connector = Connector::AND;
        } else if (tt == TokenType::OR) {
            advance();
            stmt.next_connector = Connector::OR;
        } else if (tt == TokenType::NEWLINE) {
            stmt.next_connector = Connector::SEMICOLON;
        }
    }
    return stmt;
}

// ── Pipeline ─────────────────────────────────────────────────────────────────
Pipeline Parser::parse_pipeline() {
    Pipeline pipeline;
    pipeline.commands.push_back(parse_command());

    while (!at_end() && peek().type == TokenType::PIPE) {
        advance(); // consume '|'
        pipeline.commands.push_back(parse_command());
    }

    // Background?
    if (!at_end() && peek().type == TokenType::BACKGROUND) {
        advance();
        pipeline.background = true;
    }
    return pipeline;
}

// ── Command ──────────────────────────────────────────────────────────────────
Command Parser::parse_command() {
    Command cmd;

    while (!at_end()) {
        TokenType tt = peek().type;

        if (tt == TokenType::WORD) {
            cmd.args.push_back(advance().value);
        }
        else if (tt == TokenType::REDIRECT_IN) {
            advance();
            if (!at_end() && peek().type == TokenType::WORD)
                cmd.input_file = advance().value;
        }
        else if (tt == TokenType::REDIRECT_OUT) {
            advance();
            if (!at_end() && peek().type == TokenType::WORD)
                cmd.output_file = advance().value;
            cmd.append_output = false;
        }
        else if (tt == TokenType::REDIRECT_APPEND) {
            advance();
            if (!at_end() && peek().type == TokenType::WORD)
                cmd.output_file = advance().value;
            cmd.append_output = true;
        }
        else if (tt == TokenType::REDIRECT_ERR) {
            advance();
            if (!at_end() && peek().type == TokenType::WORD)
                cmd.error_file = advance().value;
        }
        else {
            // PIPE, &&, ||, ;, BACKGROUND, NEWLINE, END → stop
            break;
        }
    }
    return cmd;
}

} // namespace sz
