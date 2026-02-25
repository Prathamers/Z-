#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include <sstream>

namespace zpp {

enum class TokenType {
    // Literals
    IntLiteral,
    FloatLiteral,
    StringLiteral,
    BoolLiteral,
    Identifier,

    // Punctuation
    LeftParen,
    RightParen,
    LeftBrace,
    RightBrace,
    LeftBracket,
    RightBracket,
    Semicolon,
    Colon,
    Comma,
    Dot,
    Arrow,        // ->
    FatArrow,     // =>

    // Operators
    Plus,
    Minus,
    Star,
    Slash,
    Percent,
    Assign,
    Equal,
    NotEqual,
    Less,
    LessEqual,
    Greater,
    GreaterEqual,
    And,          // &&
    Or,           // ||
    Not,          // !
    PlusAssign,
    MinusAssign,
    StarAssign,
    SlashAssign,

    // ECS Keywords
    KwWorld,
    KwEntity,
    KwComponent,
    KwSystem,
    KwState,
    KwEvent,
    KwPhysicsZone,
    KwAntigravity,

    // Entity-Component Keywords
    KwAttach,
    KwDetach,
    KwQuery,
    KwWith,
    KwWithout,
    KwSpawn,
    KwDestroy,

    // Game-loop / Timing Keywords
    KwOnTick,
    KwOnCollide,
    KwOnEnter,
    KwOnExit,
    KwOnCreate,
    KwOnDestroy,
    KwOnEvent,
    KwEvery,
    KwAfter,
    KwDeltaTime,

    // Physics Keywords
    KwGravity,
    KwVelocity,
    KwAcceleration,
    KwPosition,
    KwMass,
    KwBounce,
    KwFriction,
    KwCollider,
    KwRigidBody,
    KwForce,
    KwImpulse,

    // Event Keywords
    KwBroadcast,
    KwConsume,
    KwEmit,

    // Control Flow
    KwIf,
    KwElse,
    KwElif,
    KwWhile,
    KwFor,
    KwIn,
    KwReturn,
    KwBreak,
    KwContinue,
    KwMatch,

    // Type Keywords
    KwInt,
    KwFloat,
    KwBool,
    KwString,
    KwVec2,
    KwVec3,
    KwVoid,
    KwLet,
    KwConst,
    KwFn,

    // Special
    KwPrint,
    KwSelf,
    KwNull,

    // Meta
    EndOfFile,
    Invalid
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    int column;

    Token() : type(TokenType::Invalid), line(0), column(0) {}
    Token(TokenType t, std::string lex, int ln, int col)
        : type(t), lexeme(std::move(lex)), line(ln), column(col) {}

    std::string type_name() const;
    std::string to_string() const;
};

class LexerError : public std::runtime_error {
public:
    int line;
    int column;

    LexerError(const std::string& msg, int ln, int col)
        : std::runtime_error(msg), line(ln), column(col) {}
};

class Lexer {
public:
    explicit Lexer(const std::string& source);

    std::vector<Token> tokenize();
    Token next_token();
    Token peek_token();
    bool has_more() const;

private:
    std::string source_;
    size_t pos_;
    int line_;
    int column_;
    std::vector<Token> peeked_;

    static std::unordered_map<std::string, TokenType> keywords_;
    static void init_keywords();

    char current() const;
    char peek() const;
    char peek_ahead(int offset) const;
    char advance();
    void skip_whitespace_and_comments();
    bool is_at_end() const;

    Token make_token(TokenType type, const std::string& lexeme, int start_line, int start_col);

    Token lex_number();
    Token lex_string();
    Token lex_identifier_or_keyword();
    Token lex_operator_or_punctuation();
};

} // namespace zpp
