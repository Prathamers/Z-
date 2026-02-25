#include "parser.hpp"
#include <sstream>

namespace zpp {

// ─── Construction ────────────────────────────────────────────────────────────

Parser::Parser(Lexer& lexer) : pos_(0) {
    tokens_ = lexer.tokenize();
}

Parser::Parser(const std::vector<Token>& tokens) : tokens_(tokens), pos_(0) {}

// ─── Token Navigation ───────────────────────────────────────────────────────

const Token& Parser::current() const {
    return tokens_[pos_];
}

const Token& Parser::peek(int offset) const {
    size_t idx = pos_ + offset;
    if (idx >= tokens_.size()) return tokens_.back(); // EOF
    return tokens_[idx];
}

const Token& Parser::advance() {
    const Token& tok = tokens_[pos_];
    if (!is_at_end()) pos_++;
    return tok;
}

bool Parser::check(TokenType type) const {
    return current().type == type;
}

bool Parser::match(TokenType type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

Token Parser::expect(TokenType type, const std::string& error_msg) {
    if (check(type)) {
        return advance();
    }
    throw ParseError(error_msg + " (got '" + current().lexeme + "' [" +
                     current().type_name() + "])", current());
}

bool Parser::is_at_end() const {
    return current().type == TokenType::EndOfFile;
}

bool Parser::is_name_token() const {
    TokenType t = current().type;
    if (t == TokenType::Identifier) return true;
    // Allow physics, component-like, and other contextual keywords as names
    switch (t) {
        case TokenType::KwGravity: case TokenType::KwVelocity: case TokenType::KwAcceleration:
        case TokenType::KwPosition: case TokenType::KwMass: case TokenType::KwBounce:
        case TokenType::KwFriction: case TokenType::KwCollider: case TokenType::KwRigidBody:
        case TokenType::KwForce: case TokenType::KwImpulse:
        case TokenType::KwState: case TokenType::KwEvent:
            return true;
        default:
            return false;
    }
}

Token Parser::expect_name(const std::string& error_msg) {
    if (is_name_token()) {
        return advance();
    }
    throw ParseError(error_msg + " (got '" + current().lexeme + "' [" +
                     current().type_name() + "])", current());
}

// ─── Program ────────────────────────────────────────────────────────────────

ProgramNode Parser::parse() {
    ProgramNode program;
    while (!is_at_end()) {
        program.declarations.push_back(parse_declaration());
    }
    return program;
}

// ─── Top-level Declarations ─────────────────────────────────────────────────

ASTNodePtr Parser::parse_declaration() {
    switch (current().type) {
        case TokenType::KwWorld:        return parse_world();
        case TokenType::KwEntity:       return parse_entity();
        case TokenType::KwComponent:    return parse_component();
        case TokenType::KwSystem:       return parse_system();
        case TokenType::KwEvent:        return parse_event_decl();
        case TokenType::KwState:        return parse_state();
        case TokenType::KwPhysicsZone:  return parse_physics_zone();
        case TokenType::KwAntigravity:  return parse_antigravity();
        case TokenType::KwFn:           return parse_function();
        default:
            return parse_statement();
    }
}

// ─── World ──────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_world() {
    auto node = std::make_shared<WorldNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwWorld, "Expected 'world'");
    node->name = expect_name("Expected world name").lexeme;
    expect(TokenType::LeftBrace, "Expected '{' after world name");

    while (!check(TokenType::RightBrace) && !is_at_end()) {
        node->declarations.push_back(parse_declaration());
    }

    expect(TokenType::RightBrace, "Expected '}' to close world block");
    return node;
}

// ─── Entity ─────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_entity() {
    auto node = std::make_shared<EntityNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwEntity, "Expected 'entity'");
    node->name = expect_name("Expected entity name").lexeme;
    expect(TokenType::LeftBrace, "Expected '{' after entity name");

    while (!check(TokenType::RightBrace) && !is_at_end()) {
        switch (current().type) {
            case TokenType::KwAttach:    node->components.push_back(parse_attach()); break;
            case TokenType::KwOnTick:    node->handlers.push_back(parse_ontick()); break;
            case TokenType::KwOnCollide: node->handlers.push_back(parse_oncollide()); break;
            case TokenType::KwOnEnter:   node->handlers.push_back(parse_onenter()); break;
            case TokenType::KwOnExit:    node->handlers.push_back(parse_onexit()); break;
            case TokenType::KwOnCreate:  node->handlers.push_back(parse_oncreate()); break;
            case TokenType::KwOnDestroy: node->handlers.push_back(parse_ondestroy()); break;
            case TokenType::KwOnEvent:   node->handlers.push_back(parse_onevent()); break;
            case TokenType::KwEvery:     node->handlers.push_back(parse_every()); break;
            case TokenType::KwAfter:     node->handlers.push_back(parse_after()); break;
            default:
                node->body.push_back(parse_statement());
                break;
        }
    }

    expect(TokenType::RightBrace, "Expected '}' to close entity block");
    return node;
}

// ─── Component ──────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_component() {
    auto node = std::make_shared<ComponentNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwComponent, "Expected 'component'");
    node->name = expect_name("Expected component name").lexeme;
    expect(TokenType::LeftBrace, "Expected '{' after component name");

    while (!check(TokenType::RightBrace) && !is_at_end()) {
        std::string field_name = expect_name("Expected field name").lexeme;
        expect(TokenType::Colon, "Expected ':' after field name");
        TypeInfo type = parse_type();
        node->fields.push_back({field_name, type});

        // Optional default value
        if (match(TokenType::Assign)) {
            ASTNodePtr default_val = parse_expression();
            node->defaults.push_back({field_name, default_val});
        }

        match(TokenType::Semicolon); // optional semicolon
    }

    expect(TokenType::RightBrace, "Expected '}' to close component block");
    return node;
}

// ─── System ─────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_system() {
    auto node = std::make_shared<SystemNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwSystem, "Expected 'system'");
    node->name = expect_name("Expected system name").lexeme;

    // Optional query clause: query with ComponentA, ComponentB without ComponentC
    if (match(TokenType::KwQuery)) {
        if (match(TokenType::KwWith)) {
            do {
                node->query_components.push_back(
                    expect_name("Expected component name in 'with' clause").lexeme
                );
            } while (match(TokenType::Comma));
        }
        if (match(TokenType::KwWithout)) {
            do {
                node->exclude_components.push_back(
                    expect_name("Expected component name in 'without' clause").lexeme
                );
            } while (match(TokenType::Comma));
        }
    }

    expect(TokenType::LeftBrace, "Expected '{' after system header");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close system block");

    return node;
}

// ─── Event Declaration ──────────────────────────────────────────────────────

ASTNodePtr Parser::parse_event_decl() {
    auto node = std::make_shared<EventNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwEvent, "Expected 'event'");
    node->name = expect_name("Expected event name").lexeme;
    expect(TokenType::LeftBrace, "Expected '{' after event name");

    while (!check(TokenType::RightBrace) && !is_at_end()) {
        std::string field_name = expect_name("Expected field name").lexeme;
        expect(TokenType::Colon, "Expected ':' after field name");
        TypeInfo type = parse_type();
        node->fields.push_back({field_name, type});
        match(TokenType::Semicolon);
    }

    expect(TokenType::RightBrace, "Expected '}' to close event block");
    return node;
}

// ─── State ──────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_state() {
    auto node = std::make_shared<StateNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwState, "Expected 'state'");
    node->name = expect_name("Expected state name").lexeme;
    expect(TokenType::LeftBrace, "Expected '{' after state name");

    while (!check(TokenType::RightBrace) && !is_at_end()) {
        if (check(TokenType::KwOnEnter) || check(TokenType::KwOnExit)) {
            node->transitions.push_back(
                current().type == TokenType::KwOnEnter ? parse_onenter() : parse_onexit()
            );
        } else {
            // State name entry
            std::string state_name = expect_name("Expected state name").lexeme;
            node->states.push_back(state_name);
            if (match(TokenType::Arrow)) {
                // initial state marker: e.g., Idle -> initial
                std::string marker = expect_name("Expected 'initial' or state qualifier").lexeme;
                if (marker == "initial") {
                    node->initial_state = state_name;
                }
            }
            match(TokenType::Semicolon);
        }
    }

    expect(TokenType::RightBrace, "Expected '}' to close state block");
    return node;
}

// ─── PhysicsZone ────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_physics_zone() {
    auto node = std::make_shared<PhysicsZoneNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwPhysicsZone, "Expected 'physicszone'");
    node->name = expect_name("Expected physics zone name").lexeme;
    expect(TokenType::LeftBrace, "Expected '{' after physics zone name");

    while (!check(TokenType::RightBrace) && !is_at_end()) {
        if (check(TokenType::KwGravity)) {
            advance();
            expect(TokenType::Assign, "Expected '=' after 'gravity'");
            node->gravity_expr = parse_expression();
            match(TokenType::Semicolon);
        } else if (check(TokenType::KwFriction)) {
            advance();
            expect(TokenType::Assign, "Expected '=' after 'friction'");
            node->friction_expr = parse_expression();
            match(TokenType::Semicolon);
        } else if (check(TokenType::KwBounce)) {
            advance();
            expect(TokenType::Assign, "Expected '=' after 'bounce'");
            node->bounce_expr = parse_expression();
            match(TokenType::Semicolon);
        } else {
            node->body.push_back(parse_statement());
        }
    }

    expect(TokenType::RightBrace, "Expected '}' to close physics zone block");
    return node;
}

// ─── Antigravity ────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_antigravity() {
    auto node = std::make_shared<AntigravityNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwAntigravity, "Expected 'antigravity'");
    expect(TokenType::LeftBrace, "Expected '{' after 'antigravity'");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close antigravity block");

    return node;
}

// ─── Function ───────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_function() {
    auto node = std::make_shared<FunctionNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwFn, "Expected 'fn'");
    node->name = expect_name("Expected function name").lexeme;
    expect(TokenType::LeftParen, "Expected '(' after function name");

    // Parameters
    if (!check(TokenType::RightParen)) {
        do {
            std::string param_name = expect_name("Expected parameter name").lexeme;
            expect(TokenType::Colon, "Expected ':' after parameter name");
            TypeInfo param_type = parse_type();
            node->params.push_back({param_name, param_type});
        } while (match(TokenType::Comma));
    }

    expect(TokenType::RightParen, "Expected ')' after parameters");

    // Optional return type: -> type
    if (match(TokenType::Arrow)) {
        node->return_type = parse_type();
    } else {
        node->return_type = TypeInfo(ZppType::Void);
    }

    expect(TokenType::LeftBrace, "Expected '{' after function signature");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close function body");

    return node;
}

// ─── Statements ─────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_statement() {
    switch (current().type) {
        case TokenType::KwLet:
        case TokenType::KwConst:     return parse_var_decl();
        case TokenType::KwIf:        return parse_if();
        case TokenType::KwWhile:     return parse_while();
        case TokenType::KwFor:       return parse_for();
        case TokenType::KwReturn:    return parse_return();
        case TokenType::KwSpawn:     return parse_spawn();
        case TokenType::KwDestroy:   return parse_destroy();
        case TokenType::KwAttach:    return parse_attach();
        case TokenType::KwDetach:    return parse_detach();
        case TokenType::KwQuery:     return parse_query();
        case TokenType::KwBroadcast: return parse_broadcast();
        case TokenType::KwEmit:      return parse_emit();
        case TokenType::KwConsume:   return parse_consume();
        case TokenType::KwPrint:     return parse_print();
        case TokenType::KwMatch:     return parse_match();
        case TokenType::KwOnTick:    return parse_ontick();
        case TokenType::KwOnCollide: return parse_oncollide();
        case TokenType::KwOnEnter:   return parse_onenter();
        case TokenType::KwOnExit:    return parse_onexit();
        case TokenType::KwOnCreate:  return parse_oncreate();
        case TokenType::KwOnDestroy: return parse_ondestroy();
        case TokenType::KwOnEvent:   return parse_onevent();
        case TokenType::KwEvery:     return parse_every();
        case TokenType::KwAfter:     return parse_after();
        case TokenType::KwAntigravity: return parse_antigravity();
        case TokenType::KwBreak:     { advance(); match(TokenType::Semicolon); return std::make_shared<BreakNode>(); }
        case TokenType::KwContinue:  { advance(); match(TokenType::Semicolon); return std::make_shared<ContinueNode>(); }
        default: break;
    }

    // Expression statement (possibly assignment)
    ASTNodePtr expr = parse_expression();

    // Check for assignment operators
    if (check(TokenType::Assign) || check(TokenType::PlusAssign) ||
        check(TokenType::MinusAssign) || check(TokenType::StarAssign) ||
        check(TokenType::SlashAssign)) {
        auto node = std::make_shared<AssignNode>();
        node->line = current().line;
        node->column = current().column;
        node->target = expr;
        node->op = advance().type;
        node->value = parse_expression();
        match(TokenType::Semicolon);
        return node;
    }

    match(TokenType::Semicolon);
    return expr;
}

// ─── Variable Declaration ───────────────────────────────────────────────────

ASTNodePtr Parser::parse_var_decl() {
    auto node = std::make_shared<VarDeclNode>();
    node->line = current().line;
    node->column = current().column;

    node->is_const = (current().type == TokenType::KwConst);
    advance(); // let or const

    node->name = expect_name("Expected variable name").lexeme;

    // Optional type annotation
    if (match(TokenType::Colon)) {
        node->type = parse_type();
    }

    // Optional initializer
    if (match(TokenType::Assign)) {
        node->initializer = parse_expression();
    }

    match(TokenType::Semicolon);
    return node;
}

// ─── If ─────────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_if() {
    auto node = std::make_shared<IfNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwIf, "Expected 'if'");
    node->condition = parse_expression();
    expect(TokenType::LeftBrace, "Expected '{' after if condition");
    node->then_body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close if body");

    while (match(TokenType::KwElif)) {
        ASTNodePtr elif_cond = parse_expression();
        expect(TokenType::LeftBrace, "Expected '{' after elif condition");
        std::vector<ASTNodePtr> elif_body = parse_block();
        expect(TokenType::RightBrace, "Expected '}' to close elif body");
        node->elif_branches.push_back({elif_cond, elif_body});
    }

    if (match(TokenType::KwElse)) {
        expect(TokenType::LeftBrace, "Expected '{' after else");
        node->else_body = parse_block();
        expect(TokenType::RightBrace, "Expected '}' to close else body");
    }

    return node;
}

// ─── While ──────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_while() {
    auto node = std::make_shared<WhileNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwWhile, "Expected 'while'");
    node->condition = parse_expression();
    expect(TokenType::LeftBrace, "Expected '{' after while condition");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close while body");

    return node;
}

// ─── For ────────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_for() {
    auto node = std::make_shared<ForNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwFor, "Expected 'for'");
    node->iterator_name = expect_name("Expected iterator variable name").lexeme;
    expect(TokenType::KwIn, "Expected 'in' after iterator variable");
    node->iterable = parse_expression();
    expect(TokenType::LeftBrace, "Expected '{' after for expression");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close for body");

    return node;
}

// ─── Return ─────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_return() {
    auto node = std::make_shared<ReturnNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwReturn, "Expected 'return'");
    if (!check(TokenType::Semicolon) && !check(TokenType::RightBrace)) {
        node->value = parse_expression();
    }
    match(TokenType::Semicolon);

    return node;
}

// ─── Spawn ──────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_spawn() {
    auto node = std::make_shared<SpawnNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwSpawn, "Expected 'spawn'");
    node->entity_type = expect_name("Expected entity type name").lexeme;

    if (match(TokenType::LeftBrace)) {
        node->component_inits = parse_init_list();
        expect(TokenType::RightBrace, "Expected '}' to close spawn initializer");
    }

    match(TokenType::Semicolon);
    return node;
}

// ─── Destroy ────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_destroy() {
    auto node = std::make_shared<DestroyNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwDestroy, "Expected 'destroy'");
    node->target = parse_expression();
    match(TokenType::Semicolon);

    return node;
}

// ─── Attach ─────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_attach() {
    auto node = std::make_shared<AttachNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwAttach, "Expected 'attach'");
    node->component_name = expect_name("Expected component name").lexeme;

    // Optional: to <target>
    if (check(TokenType::Identifier) && current().lexeme == "to") {
        advance();
        node->target = parse_expression();
    }

    if (match(TokenType::LeftBrace)) {
        node->field_inits = parse_init_list();
        expect(TokenType::RightBrace, "Expected '}' to close attach initializer");
    }

    match(TokenType::Semicolon);
    return node;
}

// ─── Detach ─────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_detach() {
    auto node = std::make_shared<DetachNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwDetach, "Expected 'detach'");
    node->component_name = expect_name("Expected component name").lexeme;

    if (check(TokenType::Identifier) && current().lexeme == "from") {
        advance();
        node->target = parse_expression();
    }

    match(TokenType::Semicolon);
    return node;
}

// ─── Query ──────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_query() {
    auto node = std::make_shared<QueryNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwQuery, "Expected 'query'");

    if (match(TokenType::KwWith)) {
        do {
            node->with_components.push_back(
                expect_name("Expected component name").lexeme
            );
        } while (match(TokenType::Comma));
    }

    if (match(TokenType::KwWithout)) {
        do {
            node->without_components.push_back(
                expect_name("Expected component name").lexeme
            );
        } while (match(TokenType::Comma));
    }

    // Optional: as <iterator_name>
    if (check(TokenType::Identifier) && current().lexeme == "as") {
        advance();
        node->iterator_name = expect_name("Expected iterator name").lexeme;
    } else {
        node->iterator_name = "e"; // default
    }

    expect(TokenType::LeftBrace, "Expected '{' after query header");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close query body");

    return node;
}

// ─── Broadcast / Emit / Consume ─────────────────────────────────────────────

ASTNodePtr Parser::parse_broadcast() {
    auto node = std::make_shared<BroadcastNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwBroadcast, "Expected 'broadcast'");
    node->event_name = expect_name("Expected event name").lexeme;

    if (match(TokenType::LeftBrace)) {
        node->fields = parse_init_list();
        expect(TokenType::RightBrace, "Expected '}' to close broadcast fields");
    }

    match(TokenType::Semicolon);
    return node;
}

ASTNodePtr Parser::parse_emit() {
    auto node = std::make_shared<EmitNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwEmit, "Expected 'emit'");
    node->event_name = expect_name("Expected event name").lexeme;

    if (match(TokenType::LeftBrace)) {
        node->fields = parse_init_list();
        expect(TokenType::RightBrace, "Expected '}' to close emit fields");
    }

    match(TokenType::Semicolon);
    return node;
}

ASTNodePtr Parser::parse_consume() {
    auto node = std::make_shared<ConsumeNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwConsume, "Expected 'consume'");
    node->event_name = expect_name("Expected event name").lexeme;

    if (check(TokenType::Identifier) && current().lexeme == "as") {
        advance();
        node->binding_name = expect_name("Expected binding name").lexeme;
    } else {
        node->binding_name = "evt";
    }

    expect(TokenType::LeftBrace, "Expected '{' after consume header");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close consume body");

    return node;
}

// ─── Print ──────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_print() {
    auto node = std::make_shared<PrintNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwPrint, "Expected 'print'");
    expect(TokenType::LeftParen, "Expected '(' after print");

    if (!check(TokenType::RightParen)) {
        do {
            node->arguments.push_back(parse_expression());
        } while (match(TokenType::Comma));
    }

    expect(TokenType::RightParen, "Expected ')' after print arguments");
    match(TokenType::Semicolon);

    return node;
}

// ─── Match ──────────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_match() {
    auto node = std::make_shared<MatchNode>();
    node->line = current().line;
    node->column = current().column;

    expect(TokenType::KwMatch, "Expected 'match'");
    node->subject = parse_expression();
    expect(TokenType::LeftBrace, "Expected '{' after match subject");

    while (!check(TokenType::RightBrace) && !is_at_end()) {
        MatchArm arm;
        arm.pattern = parse_expression();
        expect(TokenType::FatArrow, "Expected '=>' after match pattern");
        expect(TokenType::LeftBrace, "Expected '{' after '=>'");
        arm.body = parse_block();
        expect(TokenType::RightBrace, "Expected '}' to close match arm body");
        node->arms.push_back(std::move(arm));
    }

    expect(TokenType::RightBrace, "Expected '}' to close match block");
    return node;
}

// ─── Game-loop Handlers ─────────────────────────────────────────────────────

ASTNodePtr Parser::parse_ontick() {
    auto node = std::make_shared<OnTickNode>();
    node->line = current().line;
    expect(TokenType::KwOnTick, "Expected 'ontick'");
    expect(TokenType::LeftBrace, "Expected '{' after ontick");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close ontick body");
    return node;
}

ASTNodePtr Parser::parse_oncollide() {
    auto node = std::make_shared<OnCollideNode>();
    node->line = current().line;
    expect(TokenType::KwOnCollide, "Expected 'oncollide'");
    if (match(TokenType::LeftParen)) {
        node->other_name = expect_name("Expected collision target name").lexeme;
        expect(TokenType::RightParen, "Expected ')' after collision target");
    } else {
        node->other_name = "other";
    }
    expect(TokenType::LeftBrace, "Expected '{' after oncollide");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close oncollide body");
    return node;
}

ASTNodePtr Parser::parse_onenter() {
    auto node = std::make_shared<OnEnterNode>();
    node->line = current().line;
    expect(TokenType::KwOnEnter, "Expected 'onenter'");
    if (match(TokenType::LeftParen)) {
        node->state_name = expect_name("Expected state name").lexeme;
        expect(TokenType::RightParen, "Expected ')' after state name");
    }
    expect(TokenType::LeftBrace, "Expected '{' after onenter");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close onenter body");
    return node;
}

ASTNodePtr Parser::parse_onexit() {
    auto node = std::make_shared<OnExitNode>();
    node->line = current().line;
    expect(TokenType::KwOnExit, "Expected 'onexit'");
    if (match(TokenType::LeftParen)) {
        node->state_name = expect_name("Expected state name").lexeme;
        expect(TokenType::RightParen, "Expected ')' after state name");
    }
    expect(TokenType::LeftBrace, "Expected '{' after onexit");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close onexit body");
    return node;
}

ASTNodePtr Parser::parse_oncreate() {
    auto node = std::make_shared<OnCreateNode>();
    node->line = current().line;
    expect(TokenType::KwOnCreate, "Expected 'oncreate'");
    expect(TokenType::LeftBrace, "Expected '{' after oncreate");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close oncreate body");
    return node;
}

ASTNodePtr Parser::parse_ondestroy() {
    auto node = std::make_shared<OnDestroyNode>();
    node->line = current().line;
    expect(TokenType::KwOnDestroy, "Expected 'ondestroy'");
    expect(TokenType::LeftBrace, "Expected '{' after ondestroy");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close ondestroy body");
    return node;
}

ASTNodePtr Parser::parse_onevent() {
    auto node = std::make_shared<OnEventNode>();
    node->line = current().line;
    expect(TokenType::KwOnEvent, "Expected 'onevent'");
    expect(TokenType::LeftParen, "Expected '(' after onevent");
    node->event_name = expect_name("Expected event name").lexeme;
    expect(TokenType::RightParen, "Expected ')' after event name");

    if (check(TokenType::Identifier) && current().lexeme == "as") {
        advance();
        node->binding_name = expect_name("Expected binding name").lexeme;
    } else {
        node->binding_name = "evt";
    }

    expect(TokenType::LeftBrace, "Expected '{' after onevent header");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close onevent body");
    return node;
}

ASTNodePtr Parser::parse_every() {
    auto node = std::make_shared<EveryNode>();
    node->line = current().line;
    expect(TokenType::KwEvery, "Expected 'every'");
    expect(TokenType::LeftParen, "Expected '(' after every");
    node->interval = parse_expression();
    expect(TokenType::RightParen, "Expected ')' after interval expression");
    expect(TokenType::LeftBrace, "Expected '{' after every header");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close every body");
    return node;
}

ASTNodePtr Parser::parse_after() {
    auto node = std::make_shared<AfterNode>();
    node->line = current().line;
    expect(TokenType::KwAfter, "Expected 'after'");
    expect(TokenType::LeftParen, "Expected '(' after after");
    node->delay = parse_expression();
    expect(TokenType::RightParen, "Expected ')' after delay expression");
    expect(TokenType::LeftBrace, "Expected '{' after after header");
    node->body = parse_block();
    expect(TokenType::RightBrace, "Expected '}' to close after body");
    return node;
}

// ─── Expressions ────────────────────────────────────────────────────────────

ASTNodePtr Parser::parse_expression() {
    return parse_or_expr();
}

ASTNodePtr Parser::parse_or_expr() {
    ASTNodePtr left = parse_and_expr();
    while (check(TokenType::Or)) {
        auto node = std::make_shared<BinaryExprNode>();
        node->line = current().line;
        node->op = advance().type;
        node->left = left;
        node->right = parse_and_expr();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parse_and_expr() {
    ASTNodePtr left = parse_equality();
    while (check(TokenType::And)) {
        auto node = std::make_shared<BinaryExprNode>();
        node->line = current().line;
        node->op = advance().type;
        node->left = left;
        node->right = parse_equality();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parse_equality() {
    ASTNodePtr left = parse_comparison();
    while (check(TokenType::Equal) || check(TokenType::NotEqual)) {
        auto node = std::make_shared<BinaryExprNode>();
        node->line = current().line;
        node->op = advance().type;
        node->left = left;
        node->right = parse_comparison();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parse_comparison() {
    ASTNodePtr left = parse_addition();
    while (check(TokenType::Less) || check(TokenType::LessEqual) ||
           check(TokenType::Greater) || check(TokenType::GreaterEqual)) {
        auto node = std::make_shared<BinaryExprNode>();
        node->line = current().line;
        node->op = advance().type;
        node->left = left;
        node->right = parse_addition();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parse_addition() {
    ASTNodePtr left = parse_multiplication();
    while (check(TokenType::Plus) || check(TokenType::Minus)) {
        auto node = std::make_shared<BinaryExprNode>();
        node->line = current().line;
        node->op = advance().type;
        node->left = left;
        node->right = parse_multiplication();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parse_multiplication() {
    ASTNodePtr left = parse_unary();
    while (check(TokenType::Star) || check(TokenType::Slash) || check(TokenType::Percent)) {
        auto node = std::make_shared<BinaryExprNode>();
        node->line = current().line;
        node->op = advance().type;
        node->left = left;
        node->right = parse_unary();
        left = node;
    }
    return left;
}

ASTNodePtr Parser::parse_unary() {
    if (check(TokenType::Minus) || check(TokenType::Not)) {
        auto node = std::make_shared<UnaryExprNode>();
        node->line = current().line;
        node->op = advance().type;
        node->operand = parse_unary();
        return node;
    }
    return parse_postfix();
}

ASTNodePtr Parser::parse_postfix() {
    ASTNodePtr expr = parse_primary();

    while (true) {
        if (check(TokenType::Dot)) {
            advance();
            auto node = std::make_shared<MemberAccessNode>();
            node->line = current().line;
            node->object = expr;
            node->member = expect_name("Expected member name after '.'").lexeme;
            expr = node;
        } else if (check(TokenType::LeftParen)) {
            advance();
            auto node = std::make_shared<CallExprNode>();
            node->line = current().line;
            node->callee = expr;
            if (!check(TokenType::RightParen)) {
                do {
                    node->arguments.push_back(parse_expression());
                } while (match(TokenType::Comma));
            }
            expect(TokenType::RightParen, "Expected ')' after call arguments");
            expr = node;
        } else if (check(TokenType::LeftBracket)) {
            advance();
            auto node = std::make_shared<BinaryExprNode>();
            node->line = current().line;
            // Use subscript as a binary op with a special representation
            node->op = TokenType::LeftBracket;
            node->left = expr;
            node->right = parse_expression();
            expect(TokenType::RightBracket, "Expected ']' after subscript");
            expr = node;
        } else {
            break;
        }
    }

    return expr;
}

ASTNodePtr Parser::parse_primary() {
    // Number literals
    if (check(TokenType::IntLiteral)) {
        auto node = std::make_shared<LiteralNode>();
        node->line = current().line;
        node->value = static_cast<int64_t>(std::stoll(current().lexeme));
        advance();
        return node;
    }

    if (check(TokenType::FloatLiteral)) {
        auto node = std::make_shared<LiteralNode>();
        node->line = current().line;
        node->value = std::stod(current().lexeme);
        advance();
        return node;
    }

    if (check(TokenType::StringLiteral)) {
        auto node = std::make_shared<LiteralNode>();
        node->line = current().line;
        node->value = current().lexeme;
        advance();
        return node;
    }

    if (check(TokenType::BoolLiteral)) {
        auto node = std::make_shared<LiteralNode>();
        node->line = current().line;
        node->value = (current().lexeme == "true");
        advance();
        return node;
    }

    if (check(TokenType::KwNull)) {
        auto node = std::make_shared<LiteralNode>();
        node->line = current().line;
        node->value = int64_t(0); // null represented as 0
        advance();
        return node;
    }

    if (check(TokenType::KwDeltaTime)) {
        auto node = std::make_shared<IdentifierNode>();
        node->line = current().line;
        node->name = "deltatime";
        advance();
        return node;
    }

    if (check(TokenType::KwSelf)) {
        auto node = std::make_shared<IdentifierNode>();
        node->line = current().line;
        node->name = "self";
        advance();
        return node;
    }

    // Vec2/Vec3 constructors
    if (check(TokenType::KwVec2)) {
        advance();
        expect(TokenType::LeftParen, "Expected '(' for vec2 constructor");
        ASTNodePtr x = parse_expression();
        expect(TokenType::Comma, "Expected ',' in vec2 constructor");
        ASTNodePtr y = parse_expression();
        expect(TokenType::RightParen, "Expected ')' after vec2 constructor");

        auto node = std::make_shared<CallExprNode>();
        node->line = current().line;
        auto callee = std::make_shared<IdentifierNode>();
        callee->name = "vec2";
        node->callee = callee;
        node->arguments.push_back(x);
        node->arguments.push_back(y);
        return node;
    }

    if (check(TokenType::KwVec3)) {
        advance();
        expect(TokenType::LeftParen, "Expected '(' for vec3 constructor");
        ASTNodePtr x = parse_expression();
        expect(TokenType::Comma, "Expected ',' in vec3 constructor");
        ASTNodePtr y = parse_expression();
        expect(TokenType::Comma, "Expected ',' in vec3 constructor");
        ASTNodePtr z = parse_expression();
        expect(TokenType::RightParen, "Expected ')' after vec3 constructor");

        auto node = std::make_shared<CallExprNode>();
        node->line = current().line;
        auto callee = std::make_shared<IdentifierNode>();
        callee->name = "vec3";
        node->callee = callee;
        node->arguments.push_back(x);
        node->arguments.push_back(y);
        node->arguments.push_back(z);
        return node;
    }

    // Identifier
    if (check(TokenType::Identifier)) {
        auto node = std::make_shared<IdentifierNode>();
        node->line = current().line;
        node->name = current().lexeme;
        advance();
        return node;
    }

    // Physics keywords as identifiers in expression context
    if (check(TokenType::KwGravity) || check(TokenType::KwVelocity) ||
        check(TokenType::KwAcceleration) || check(TokenType::KwPosition) ||
        check(TokenType::KwMass) || check(TokenType::KwBounce) ||
        check(TokenType::KwFriction) || check(TokenType::KwForce)) {
        auto node = std::make_shared<IdentifierNode>();
        node->line = current().line;
        node->name = current().lexeme;
        advance();
        return node;
    }

    // Parenthesized expression
    if (match(TokenType::LeftParen)) {
        ASTNodePtr expr = parse_expression();
        expect(TokenType::RightParen, "Expected ')' after expression");
        return expr;
    }

    throw ParseError("Unexpected token in expression: '" + current().lexeme + "'", current());
}

// ─── Helpers ────────────────────────────────────────────────────────────────

std::vector<ASTNodePtr> Parser::parse_block() {
    std::vector<ASTNodePtr> stmts;
    while (!check(TokenType::RightBrace) && !is_at_end()) {
        stmts.push_back(parse_statement());
    }
    return stmts;
}

TypeInfo Parser::parse_type() {
    switch (current().type) {
        case TokenType::KwInt:    advance(); return TypeInfo(ZppType::Int);
        case TokenType::KwFloat:  advance(); return TypeInfo(ZppType::Float);
        case TokenType::KwBool:   advance(); return TypeInfo(ZppType::Bool);
        case TokenType::KwString: advance(); return TypeInfo(ZppType::String);
        case TokenType::KwVec2:   advance(); return TypeInfo(ZppType::Vec2);
        case TokenType::KwVec3:   advance(); return TypeInfo(ZppType::Vec3);
        case TokenType::KwVoid:   advance(); return TypeInfo(ZppType::Void);
        case TokenType::Identifier: {
            TypeInfo t(current().lexeme);
            advance();
            return t;
        }
        default:
            throw ParseError("Expected type name", current());
    }
}

std::vector<std::pair<std::string, TypeInfo>> Parser::parse_field_list() {
    std::vector<std::pair<std::string, TypeInfo>> fields;
    while (!check(TokenType::RightBrace) && !is_at_end()) {
        std::string name = expect_name("Expected field name").lexeme;
        expect(TokenType::Colon, "Expected ':' after field name");
        TypeInfo type = parse_type();
        fields.push_back({name, type});
        match(TokenType::Comma);
        match(TokenType::Semicolon);
    }
    return fields;
}

std::vector<std::pair<std::string, ASTNodePtr>> Parser::parse_init_list() {
    std::vector<std::pair<std::string, ASTNodePtr>> inits;
    while (!check(TokenType::RightBrace) && !is_at_end()) {
        std::string name = expect_name("Expected field name").lexeme;
        expect(TokenType::Colon, "Expected ':' after field name");
        ASTNodePtr value = parse_expression();
        inits.push_back({name, value});
        match(TokenType::Comma);
        match(TokenType::Semicolon);
    }
    return inits;
}

} // namespace zpp
