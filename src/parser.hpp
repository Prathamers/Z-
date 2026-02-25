#pragma once

#include <string>
#include <vector>
#include <memory>
#include <stdexcept>
#include "lexer.hpp"
#include "ast.hpp"

namespace zpp {

class ParseError : public std::runtime_error {
public:
    int line;
    int column;

    ParseError(const std::string& msg, int ln, int col)
        : std::runtime_error(msg), line(ln), column(col) {}

    ParseError(const std::string& msg, const Token& tok)
        : std::runtime_error(msg), line(tok.line), column(tok.column) {}
};

class Parser {
public:
    explicit Parser(Lexer& lexer);
    explicit Parser(const std::vector<Token>& tokens);

    ProgramNode parse();

private:
    std::vector<Token> tokens_;
    size_t pos_;

    // ── Token navigation ──
    const Token& current() const;
    const Token& peek(int offset = 0) const;
    const Token& advance();
    bool check(TokenType type) const;
    bool match(TokenType type);
    Token expect(TokenType type, const std::string& error_msg);
    Token expect_name(const std::string& error_msg);  // accepts identifier or contextual keywords as names
    bool is_at_end() const;
    bool is_name_token() const;

    // ── Top-level declarations ──
    ASTNodePtr parse_declaration();
    ASTNodePtr parse_world();
    ASTNodePtr parse_entity();
    ASTNodePtr parse_component();
    ASTNodePtr parse_system();
    ASTNodePtr parse_event_decl();
    ASTNodePtr parse_state();
    ASTNodePtr parse_physics_zone();
    ASTNodePtr parse_antigravity();
    ASTNodePtr parse_function();

    // ── Statements ──
    ASTNodePtr parse_statement();
    ASTNodePtr parse_var_decl();
    ASTNodePtr parse_if();
    ASTNodePtr parse_while();
    ASTNodePtr parse_for();
    ASTNodePtr parse_return();
    ASTNodePtr parse_spawn();
    ASTNodePtr parse_destroy();
    ASTNodePtr parse_attach();
    ASTNodePtr parse_detach();
    ASTNodePtr parse_query();
    ASTNodePtr parse_broadcast();
    ASTNodePtr parse_emit();
    ASTNodePtr parse_consume();
    ASTNodePtr parse_print();
    ASTNodePtr parse_match();

    // ── Game-loop handlers ──
    ASTNodePtr parse_ontick();
    ASTNodePtr parse_oncollide();
    ASTNodePtr parse_onenter();
    ASTNodePtr parse_onexit();
    ASTNodePtr parse_oncreate();
    ASTNodePtr parse_ondestroy();
    ASTNodePtr parse_onevent();
    ASTNodePtr parse_every();
    ASTNodePtr parse_after();

    // ── Expressions ──
    ASTNodePtr parse_expression();
    ASTNodePtr parse_or_expr();
    ASTNodePtr parse_and_expr();
    ASTNodePtr parse_equality();
    ASTNodePtr parse_comparison();
    ASTNodePtr parse_addition();
    ASTNodePtr parse_multiplication();
    ASTNodePtr parse_unary();
    ASTNodePtr parse_postfix();
    ASTNodePtr parse_primary();

    // ── Helpers ──
    std::vector<ASTNodePtr> parse_block();
    TypeInfo parse_type();
    std::vector<std::pair<std::string, TypeInfo>> parse_field_list();
    std::vector<std::pair<std::string, ASTNodePtr>> parse_init_list();
};

} // namespace zpp
