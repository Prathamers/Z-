#include "lexer.hpp"
#include <cctype>
#include <algorithm>

namespace zpp {

// ─── Token ───────────────────────────────────────────────────────────────────

std::string Token::type_name() const {
    static const char* names[] = {
        "IntLiteral", "FloatLiteral", "StringLiteral", "BoolLiteral", "Identifier",
        "LeftParen", "RightParen", "LeftBrace", "RightBrace", "LeftBracket", "RightBracket",
        "Semicolon", "Colon", "Comma", "Dot", "Arrow", "FatArrow",
        "Plus", "Minus", "Star", "Slash", "Percent", "Assign",
        "Equal", "NotEqual", "Less", "LessEqual", "Greater", "GreaterEqual",
        "And", "Or", "Not", "PlusAssign", "MinusAssign", "StarAssign", "SlashAssign",
        "KwWorld", "KwEntity", "KwComponent", "KwSystem", "KwState", "KwEvent",
        "KwPhysicsZone", "KwAntigravity",
        "KwAttach", "KwDetach", "KwQuery", "KwWith", "KwWithout", "KwSpawn", "KwDestroy",
        "KwOnTick", "KwOnCollide", "KwOnEnter", "KwOnExit", "KwOnCreate", "KwOnDestroy",
        "KwOnEvent", "KwEvery", "KwAfter", "KwDeltaTime",
        "KwGravity", "KwVelocity", "KwAcceleration", "KwPosition", "KwMass",
        "KwBounce", "KwFriction", "KwCollider", "KwRigidBody", "KwForce", "KwImpulse",
        "KwBroadcast", "KwConsume", "KwEmit",
        "KwIf", "KwElse", "KwElif", "KwWhile", "KwFor", "KwIn", "KwReturn",
        "KwBreak", "KwContinue", "KwMatch",
        "KwInt", "KwFloat", "KwBool", "KwString", "KwVec2", "KwVec3", "KwVoid",
        "KwLet", "KwConst", "KwFn",
        "KwPrint", "KwSelf", "KwNull",
        "EndOfFile", "Invalid"
    };
    return names[static_cast<int>(type)];
}

std::string Token::to_string() const {
    std::ostringstream oss;
    oss << "[" << line << ":" << column << "] " << type_name() << " '" << lexeme << "'";
    return oss.str();
}

// ─── Keywords ────────────────────────────────────────────────────────────────

std::unordered_map<std::string, TokenType> Lexer::keywords_;

void Lexer::init_keywords() {
    if (!keywords_.empty()) return;

    // ECS
    keywords_["world"]        = TokenType::KwWorld;
    keywords_["entity"]       = TokenType::KwEntity;
    keywords_["component"]    = TokenType::KwComponent;
    keywords_["system"]       = TokenType::KwSystem;
    keywords_["state"]        = TokenType::KwState;
    keywords_["event"]        = TokenType::KwEvent;
    keywords_["physicszone"]  = TokenType::KwPhysicsZone;
    keywords_["antigravity"]  = TokenType::KwAntigravity;

    // Entity-Component
    keywords_["attach"]       = TokenType::KwAttach;
    keywords_["detach"]       = TokenType::KwDetach;
    keywords_["query"]        = TokenType::KwQuery;
    keywords_["with"]         = TokenType::KwWith;
    keywords_["without"]      = TokenType::KwWithout;
    keywords_["spawn"]        = TokenType::KwSpawn;
    keywords_["destroy"]      = TokenType::KwDestroy;

    // Timing / game-loop
    keywords_["ontick"]       = TokenType::KwOnTick;
    keywords_["oncollide"]    = TokenType::KwOnCollide;
    keywords_["onenter"]      = TokenType::KwOnEnter;
    keywords_["onexit"]       = TokenType::KwOnExit;
    keywords_["oncreate"]     = TokenType::KwOnCreate;
    keywords_["ondestroy"]    = TokenType::KwOnDestroy;
    keywords_["onevent"]      = TokenType::KwOnEvent;
    keywords_["every"]        = TokenType::KwEvery;
    keywords_["after"]        = TokenType::KwAfter;
    keywords_["deltatime"]    = TokenType::KwDeltaTime;

    // Physics
    keywords_["gravity"]      = TokenType::KwGravity;
    keywords_["velocity"]     = TokenType::KwVelocity;
    keywords_["acceleration"] = TokenType::KwAcceleration;
    keywords_["position"]     = TokenType::KwPosition;
    keywords_["mass"]         = TokenType::KwMass;
    keywords_["bounce"]       = TokenType::KwBounce;
    keywords_["friction"]     = TokenType::KwFriction;
    keywords_["collider"]     = TokenType::KwCollider;
    keywords_["rigidbody"]    = TokenType::KwRigidBody;
    keywords_["force"]        = TokenType::KwForce;
    keywords_["impulse"]      = TokenType::KwImpulse;

    // Events
    keywords_["broadcast"]    = TokenType::KwBroadcast;
    keywords_["consume"]      = TokenType::KwConsume;
    keywords_["emit"]         = TokenType::KwEmit;

    // Control flow
    keywords_["if"]           = TokenType::KwIf;
    keywords_["else"]         = TokenType::KwElse;
    keywords_["elif"]         = TokenType::KwElif;
    keywords_["while"]        = TokenType::KwWhile;
    keywords_["for"]          = TokenType::KwFor;
    keywords_["in"]           = TokenType::KwIn;
    keywords_["return"]       = TokenType::KwReturn;
    keywords_["break"]        = TokenType::KwBreak;
    keywords_["continue"]     = TokenType::KwContinue;
    keywords_["match"]        = TokenType::KwMatch;

    // Types
    keywords_["int"]          = TokenType::KwInt;
    keywords_["float"]        = TokenType::KwFloat;
    keywords_["bool"]         = TokenType::KwBool;
    keywords_["string"]       = TokenType::KwString;
    keywords_["vec2"]         = TokenType::KwVec2;
    keywords_["vec3"]         = TokenType::KwVec3;
    keywords_["void"]         = TokenType::KwVoid;
    keywords_["let"]          = TokenType::KwLet;
    keywords_["const"]        = TokenType::KwConst;
    keywords_["fn"]           = TokenType::KwFn;

    // Boolean literals
    keywords_["true"]         = TokenType::BoolLiteral;
    keywords_["false"]        = TokenType::BoolLiteral;

    // Special
    keywords_["print"]        = TokenType::KwPrint;
    keywords_["self"]         = TokenType::KwSelf;
    keywords_["null"]         = TokenType::KwNull;
}

// ─── Lexer Core ──────────────────────────────────────────────────────────────

Lexer::Lexer(const std::string& source)
    : source_(source), pos_(0), line_(1), column_(1)
{
    init_keywords();
}

bool Lexer::is_at_end() const {
    return pos_ >= source_.size();
}

char Lexer::current() const {
    if (is_at_end()) return '\0';
    return source_[pos_];
}

char Lexer::peek() const {
    if (pos_ + 1 >= source_.size()) return '\0';
    return source_[pos_ + 1];
}

char Lexer::peek_ahead(int offset) const {
    size_t idx = pos_ + offset;
    if (idx >= source_.size()) return '\0';
    return source_[idx];
}

char Lexer::advance() {
    char c = source_[pos_++];
    if (c == '\n') {
        line_++;
        column_ = 1;
    } else {
        column_++;
    }
    return c;
}

void Lexer::skip_whitespace_and_comments() {
    while (!is_at_end()) {
        char c = current();

        // Whitespace
        if (std::isspace(static_cast<unsigned char>(c))) {
            advance();
            continue;
        }

        // Single-line comment: // ...
        if (c == '/' && peek() == '/') {
            while (!is_at_end() && current() != '\n') {
                advance();
            }
            continue;
        }

        // Multi-line comment: /* ... */
        if (c == '/' && peek() == '*') {
            advance(); // /
            advance(); // *
            int depth = 1;
            while (!is_at_end() && depth > 0) {
                if (current() == '/' && peek() == '*') {
                    advance(); advance();
                    depth++;
                } else if (current() == '*' && peek() == '/') {
                    advance(); advance();
                    depth--;
                } else {
                    advance();
                }
            }
            continue;
        }

        break;
    }
}

Token Lexer::make_token(TokenType type, const std::string& lexeme, int start_line, int start_col) {
    return Token(type, lexeme, start_line, start_col);
}

bool Lexer::has_more() const {
    return pos_ < source_.size();
}

// ─── Number Lexing ───────────────────────────────────────────────────────────

Token Lexer::lex_number() {
    int start_line = line_;
    int start_col = column_;
    std::string num;
    bool is_float = false;

    while (!is_at_end() && (std::isdigit(static_cast<unsigned char>(current())) || current() == '_')) {
        if (current() != '_') num += current();
        advance();
    }

    if (!is_at_end() && current() == '.' && std::isdigit(static_cast<unsigned char>(peek()))) {
        is_float = true;
        num += advance(); // '.'
        while (!is_at_end() && (std::isdigit(static_cast<unsigned char>(current())) || current() == '_')) {
            if (current() != '_') num += current();
            advance();
        }
    }

    // Scientific notation
    if (!is_at_end() && (current() == 'e' || current() == 'E')) {
        is_float = true;
        num += advance();
        if (!is_at_end() && (current() == '+' || current() == '-')) {
            num += advance();
        }
        while (!is_at_end() && std::isdigit(static_cast<unsigned char>(current()))) {
            num += advance();
        }
    }

    // Float suffix
    if (!is_at_end() && current() == 'f') {
        is_float = true;
        advance();
    }

    return make_token(is_float ? TokenType::FloatLiteral : TokenType::IntLiteral,
                      num, start_line, start_col);
}

// ─── String Lexing ───────────────────────────────────────────────────────────

Token Lexer::lex_string() {
    int start_line = line_;
    int start_col = column_;
    char quote = advance(); // consume opening quote
    std::string str;

    while (!is_at_end() && current() != quote) {
        if (current() == '\\') {
            advance();
            if (is_at_end()) {
                throw LexerError("Unterminated string escape", line_, column_);
            }
            switch (current()) {
                case 'n':  str += '\n'; break;
                case 't':  str += '\t'; break;
                case 'r':  str += '\r'; break;
                case '\\': str += '\\'; break;
                case '\'': str += '\''; break;
                case '"':  str += '"';  break;
                case '0':  str += '\0'; break;
                default:
                    throw LexerError(
                        std::string("Unknown escape sequence: \\") + current(),
                        line_, column_);
            }
            advance();
        } else {
            str += advance();
        }
    }

    if (is_at_end()) {
        throw LexerError("Unterminated string literal", start_line, start_col);
    }

    advance(); // closing quote
    return make_token(TokenType::StringLiteral, str, start_line, start_col);
}

// ─── Identifier / Keyword Lexing ─────────────────────────────────────────────

Token Lexer::lex_identifier_or_keyword() {
    int start_line = line_;
    int start_col = column_;
    std::string ident;

    while (!is_at_end() &&
           (std::isalnum(static_cast<unsigned char>(current())) || current() == '_')) {
        ident += advance();
    }

    // Case-insensitive keyword lookup
    std::string lower = ident;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return std::tolower(c); });

    auto it = keywords_.find(lower);
    if (it != keywords_.end()) {
        return make_token(it->second, ident, start_line, start_col);
    }

    return make_token(TokenType::Identifier, ident, start_line, start_col);
}

// ─── Operator / Punctuation Lexing ───────────────────────────────────────────

Token Lexer::lex_operator_or_punctuation() {
    int start_line = line_;
    int start_col = column_;
    char c = advance();

    switch (c) {
        case '(': return make_token(TokenType::LeftParen,    "(", start_line, start_col);
        case ')': return make_token(TokenType::RightParen,   ")", start_line, start_col);
        case '{': return make_token(TokenType::LeftBrace,    "{", start_line, start_col);
        case '}': return make_token(TokenType::RightBrace,   "}", start_line, start_col);
        case '[': return make_token(TokenType::LeftBracket,  "[", start_line, start_col);
        case ']': return make_token(TokenType::RightBracket, "]", start_line, start_col);
        case ';': return make_token(TokenType::Semicolon,    ";", start_line, start_col);
        case ':': return make_token(TokenType::Colon,        ":", start_line, start_col);
        case ',': return make_token(TokenType::Comma,        ",", start_line, start_col);
        case '.': return make_token(TokenType::Dot,          ".", start_line, start_col);
        case '%': return make_token(TokenType::Percent,      "%", start_line, start_col);

        case '+':
            if (!is_at_end() && current() == '=') {
                advance();
                return make_token(TokenType::PlusAssign, "+=", start_line, start_col);
            }
            return make_token(TokenType::Plus, "+", start_line, start_col);

        case '-':
            if (!is_at_end() && current() == '>') {
                advance();
                return make_token(TokenType::Arrow, "->", start_line, start_col);
            }
            if (!is_at_end() && current() == '=') {
                advance();
                return make_token(TokenType::MinusAssign, "-=", start_line, start_col);
            }
            return make_token(TokenType::Minus, "-", start_line, start_col);

        case '*':
            if (!is_at_end() && current() == '=') {
                advance();
                return make_token(TokenType::StarAssign, "*=", start_line, start_col);
            }
            return make_token(TokenType::Star, "*", start_line, start_col);

        case '/':
            if (!is_at_end() && current() == '=') {
                advance();
                return make_token(TokenType::SlashAssign, "/=", start_line, start_col);
            }
            return make_token(TokenType::Slash, "/", start_line, start_col);

        case '=':
            if (!is_at_end() && current() == '=') {
                advance();
                return make_token(TokenType::Equal, "==", start_line, start_col);
            }
            if (!is_at_end() && current() == '>') {
                advance();
                return make_token(TokenType::FatArrow, "=>", start_line, start_col);
            }
            return make_token(TokenType::Assign, "=", start_line, start_col);

        case '!':
            if (!is_at_end() && current() == '=') {
                advance();
                return make_token(TokenType::NotEqual, "!=", start_line, start_col);
            }
            return make_token(TokenType::Not, "!", start_line, start_col);

        case '<':
            if (!is_at_end() && current() == '=') {
                advance();
                return make_token(TokenType::LessEqual, "<=", start_line, start_col);
            }
            return make_token(TokenType::Less, "<", start_line, start_col);

        case '>':
            if (!is_at_end() && current() == '=') {
                advance();
                return make_token(TokenType::GreaterEqual, ">=", start_line, start_col);
            }
            return make_token(TokenType::Greater, ">", start_line, start_col);

        case '&':
            if (!is_at_end() && current() == '&') {
                advance();
                return make_token(TokenType::And, "&&", start_line, start_col);
            }
            throw LexerError("Unexpected character '&' — did you mean '&&'?", start_line, start_col);

        case '|':
            if (!is_at_end() && current() == '|') {
                advance();
                return make_token(TokenType::Or, "||", start_line, start_col);
            }
            throw LexerError("Unexpected character '|' — did you mean '||'?", start_line, start_col);

        default:
            throw LexerError(
                std::string("Unexpected character: '") + c + "'",
                start_line, start_col);
    }
}

// ─── Main Tokenization ──────────────────────────────────────────────────────

Token Lexer::next_token() {
    if (!peeked_.empty()) {
        Token t = peeked_.back();
        peeked_.pop_back();
        return t;
    }

    skip_whitespace_and_comments();

    if (is_at_end()) {
        return make_token(TokenType::EndOfFile, "", line_, column_);
    }

    char c = current();

    if (std::isdigit(static_cast<unsigned char>(c))) {
        return lex_number();
    }

    if (c == '"' || c == '\'') {
        return lex_string();
    }

    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
        return lex_identifier_or_keyword();
    }

    return lex_operator_or_punctuation();
}

Token Lexer::peek_token() {
    if (peeked_.empty()) {
        peeked_.push_back(next_token());
    }
    return peeked_.back();
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while (true) {
        Token t = next_token();
        tokens.push_back(t);
        if (t.type == TokenType::EndOfFile) break;
    }
    return tokens;
}

} // namespace zpp
