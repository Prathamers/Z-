#pragma once

#include "lexer.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace zpp {

// ─── Forward declarations ────────────────────────────────────────────────────

struct ASTNode;
struct WorldNode;
struct EntityNode;
struct ComponentNode;
struct SystemNode;
struct EventNode;
struct StateNode;
struct PhysicsZoneNode;
struct AntigravityNode;
struct FunctionNode;
struct BlockNode;
struct VarDeclNode;
struct AssignNode;
struct BinaryExprNode;
struct UnaryExprNode;
struct LiteralNode;
struct IdentifierNode;
struct MemberAccessNode;
struct CallExprNode;
struct IfNode;
struct WhileNode;
struct ForNode;
struct ReturnNode;
struct BreakNode;
struct ContinueNode;
struct SpawnNode;
struct DestroyNode;
struct AttachNode;
struct DetachNode;
struct QueryNode;
struct BroadcastNode;
struct ConsumeNode;
struct EmitNode;
struct PrintNode;
struct OnTickNode;
struct OnCollideNode;
struct OnEnterNode;
struct OnExitNode;
struct OnCreateNode;
struct OnDestroyNode;
struct OnEventNode;
struct EveryNode;
struct AfterNode;
struct MatchNode;
struct MatchArm;

// ─── Type representation ─────────────────────────────────────────────────────

enum class ZppType {
  Int,
  Float,
  Bool,
  String,
  Vec2,
  Vec3,
  Void,
  Entity,
  Component,
  Custom,
  Inferred
};

struct TypeInfo {
  ZppType base_type = ZppType::Inferred;
  std::string custom_name; // for Custom types

  TypeInfo() = default;
  TypeInfo(ZppType t) : base_type(t) {}
  TypeInfo(const std::string &name)
      : base_type(ZppType::Custom), custom_name(name) {}
};

// ─── Vec types ───────────────────────────────────────────────────────────────

struct Vec2 {
  float x = 0.0f, y = 0.0f;
  Vec2() = default;
  Vec2(float x_, float y_) : x(x_), y(y_) {}
};

struct Vec3 {
  float x = 0.0f, y = 0.0f, z = 0.0f;
  Vec3() = default;
  Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
};

// ─── AST Node Types ─────────────────────────────────────────────────────────

using ASTNodePtr = std::shared_ptr<ASTNode>;

enum class NodeKind {
  World,
  Entity,
  Component,
  System,
  Event,
  State,
  PhysicsZone,
  Antigravity,
  Function,
  Block,
  VarDecl,
  Assign,
  BinaryExpr,
  UnaryExpr,
  Literal,
  Identifier,
  MemberAccess,
  CallExpr,
  If,
  While,
  For,
  Return,
  Break,
  Continue,
  Spawn,
  Destroy,
  Attach,
  Detach,
  Query,
  Broadcast,
  Consume,
  Emit,
  Print,
  OnTick,
  OnCollide,
  OnEnter,
  OnExit,
  OnCreate,
  OnDestroy,
  OnEvent,
  Every,
  After,
  Match
};

struct ASTNode {
  NodeKind kind;
  int line = 0;
  int column = 0;

  ASTNode(NodeKind k) : kind(k) {}
  virtual ~ASTNode() = default;
};

// ─── Top-level Nodes ─────────────────────────────────────────────────────────

struct WorldNode : ASTNode {
  std::string name;
  std::vector<ASTNodePtr>
      declarations; // entities, systems, events, physics zones, etc.

  WorldNode() : ASTNode(NodeKind::World) {}
};

struct EntityNode : ASTNode {
  std::string name;
  std::vector<ASTNodePtr> components; // ComponentNode or AttachNode
  std::vector<ASTNodePtr> handlers;   // OnTick, OnCollide, etc.
  std::vector<ASTNodePtr> body;       // other statements

  EntityNode() : ASTNode(NodeKind::Entity) {}
};

struct ComponentNode : ASTNode {
  std::string name;
  std::vector<std::pair<std::string, TypeInfo>> fields;
  std::vector<std::pair<std::string, ASTNodePtr>>
      defaults; // field name -> default expr

  ComponentNode() : ASTNode(NodeKind::Component) {}
};

struct SystemNode : ASTNode {
  std::string name;
  std::vector<std::string> query_components; // components this system queries
  std::vector<std::string>
      exclude_components; // components to exclude from query
  std::vector<ASTNodePtr> body;

  SystemNode() : ASTNode(NodeKind::System) {}
};

struct EventNode : ASTNode {
  std::string name;
  std::vector<std::pair<std::string, TypeInfo>> fields;

  EventNode() : ASTNode(NodeKind::Event) {}
};

struct StateNode : ASTNode {
  std::string name;
  std::vector<std::string> states; // e.g., Idle, Running, Jumping
  std::string initial_state;
  std::vector<ASTNodePtr>
      transitions; // OnEnter, OnExit handlers keyed by state

  StateNode() : ASTNode(NodeKind::State) {}
};

struct PhysicsZoneNode : ASTNode {
  std::string name;
  ASTNodePtr gravity_expr;
  ASTNodePtr friction_expr;
  ASTNodePtr bounce_expr;
  std::vector<ASTNodePtr> body;

  PhysicsZoneNode() : ASTNode(NodeKind::PhysicsZone) {}
};

struct AntigravityNode : ASTNode {
  // The antigravity block inverts all physics constants within its scope
  std::vector<ASTNodePtr> body;

  AntigravityNode() : ASTNode(NodeKind::Antigravity) {}
};

// ─── Functions ───────────────────────────────────────────────────────────────

struct FunctionNode : ASTNode {
  std::string name;
  std::vector<std::pair<std::string, TypeInfo>> params;
  TypeInfo return_type;
  std::vector<ASTNodePtr> body;

  FunctionNode() : ASTNode(NodeKind::Function) {}
};

// ─── Statements ──────────────────────────────────────────────────────────────

struct BlockNode : ASTNode {
  std::vector<ASTNodePtr> statements;
  BlockNode() : ASTNode(NodeKind::Block) {}
};

struct VarDeclNode : ASTNode {
  std::string name;
  TypeInfo type;
  bool is_const = false;
  ASTNodePtr initializer; // may be nullptr

  VarDeclNode() : ASTNode(NodeKind::VarDecl) {}
};

struct AssignNode : ASTNode {
  ASTNodePtr target;
  TokenType op; // Assign, PlusAssign, MinusAssign, etc.
  ASTNodePtr value;

  AssignNode() : ASTNode(NodeKind::Assign) {}
};

struct IfNode : ASTNode {
  ASTNodePtr condition;
  std::vector<ASTNodePtr> then_body;
  std::vector<std::pair<ASTNodePtr, std::vector<ASTNodePtr>>> elif_branches;
  std::vector<ASTNodePtr> else_body;

  IfNode() : ASTNode(NodeKind::If) {}
};

struct WhileNode : ASTNode {
  ASTNodePtr condition;
  std::vector<ASTNodePtr> body;

  WhileNode() : ASTNode(NodeKind::While) {}
};

struct ForNode : ASTNode {
  std::string iterator_name;
  ASTNodePtr iterable;
  std::vector<ASTNodePtr> body;

  ForNode() : ASTNode(NodeKind::For) {}
};

struct ReturnNode : ASTNode {
  ASTNodePtr value; // may be nullptr
  ReturnNode() : ASTNode(NodeKind::Return) {}
};

struct BreakNode : ASTNode {
  BreakNode() : ASTNode(NodeKind::Break) {}
};

struct ContinueNode : ASTNode {
  ContinueNode() : ASTNode(NodeKind::Continue) {}
};

// ─── Expressions ─────────────────────────────────────────────────────────────

struct BinaryExprNode : ASTNode {
  ASTNodePtr left;
  TokenType op;
  ASTNodePtr right;

  BinaryExprNode() : ASTNode(NodeKind::BinaryExpr) {}
};

struct UnaryExprNode : ASTNode {
  TokenType op;
  ASTNodePtr operand;

  UnaryExprNode() : ASTNode(NodeKind::UnaryExpr) {}
};

using LiteralValue =
    std::variant<int64_t, double, bool, std::string, Vec2, Vec3>;

struct LiteralNode : ASTNode {
  LiteralValue value;

  LiteralNode() : ASTNode(NodeKind::Literal) {}
};

struct IdentifierNode : ASTNode {
  std::string name;

  IdentifierNode() : ASTNode(NodeKind::Identifier) {}
};

struct MemberAccessNode : ASTNode {
  ASTNodePtr object;
  std::string member;

  MemberAccessNode() : ASTNode(NodeKind::MemberAccess) {}
};

struct CallExprNode : ASTNode {
  ASTNodePtr callee;
  std::vector<ASTNodePtr> arguments;

  CallExprNode() : ASTNode(NodeKind::CallExpr) {}
};

// ─── ECS Operations ─────────────────────────────────────────────────────────

struct SpawnNode : ASTNode {
  std::string entity_type;
  std::vector<std::pair<std::string, ASTNodePtr>> component_inits;

  SpawnNode() : ASTNode(NodeKind::Spawn) {}
};

struct DestroyNode : ASTNode {
  ASTNodePtr target;

  DestroyNode() : ASTNode(NodeKind::Destroy) {}
};

struct AttachNode : ASTNode {
  ASTNodePtr target;
  std::string component_name;
  std::vector<std::pair<std::string, ASTNodePtr>> field_inits;

  AttachNode() : ASTNode(NodeKind::Attach) {}
};

struct DetachNode : ASTNode {
  ASTNodePtr target;
  std::string component_name;

  DetachNode() : ASTNode(NodeKind::Detach) {}
};

struct QueryNode : ASTNode {
  std::vector<std::string> with_components;
  std::vector<std::string> without_components;
  std::string iterator_name; // variable name for each entity in the result
  std::vector<ASTNodePtr> body;

  QueryNode() : ASTNode(NodeKind::Query) {}
};

// ─── Event Operations ───────────────────────────────────────────────────────

struct BroadcastNode : ASTNode {
  std::string event_name;
  std::vector<std::pair<std::string, ASTNodePtr>> fields;

  BroadcastNode() : ASTNode(NodeKind::Broadcast) {}
};

struct ConsumeNode : ASTNode {
  std::string event_name;
  std::string binding_name; // variable name to bind the event data
  std::vector<ASTNodePtr> body;

  ConsumeNode() : ASTNode(NodeKind::Consume) {}
};

struct EmitNode : ASTNode {
  std::string event_name;
  std::vector<std::pair<std::string, ASTNodePtr>> fields;

  EmitNode() : ASTNode(NodeKind::Emit) {}
};

// ─── Print ───────────────────────────────────────────────────────────────────

struct PrintNode : ASTNode {
  std::vector<ASTNodePtr> arguments;

  PrintNode() : ASTNode(NodeKind::Print) {}
};

// ─── Game Loop Handlers ─────────────────────────────────────────────────────

struct OnTickNode : ASTNode {
  std::vector<ASTNodePtr> body;
  OnTickNode() : ASTNode(NodeKind::OnTick) {}
};

struct OnCollideNode : ASTNode {
  std::string other_name; // binding name for the other entity
  std::vector<ASTNodePtr> body;
  OnCollideNode() : ASTNode(NodeKind::OnCollide) {}
};

struct OnEnterNode : ASTNode {
  std::string state_name; // which state we're entering
  std::vector<ASTNodePtr> body;
  OnEnterNode() : ASTNode(NodeKind::OnEnter) {}
};

struct OnExitNode : ASTNode {
  std::string state_name; // which state we're exiting
  std::vector<ASTNodePtr> body;
  OnExitNode() : ASTNode(NodeKind::OnExit) {}
};

struct OnCreateNode : ASTNode {
  std::vector<ASTNodePtr> body;
  OnCreateNode() : ASTNode(NodeKind::OnCreate) {}
};

struct OnDestroyNode : ASTNode {
  std::vector<ASTNodePtr> body;
  OnDestroyNode() : ASTNode(NodeKind::OnDestroy) {}
};

struct OnEventNode : ASTNode {
  std::string event_name;
  std::string binding_name;
  std::vector<ASTNodePtr> body;
  OnEventNode() : ASTNode(NodeKind::OnEvent) {}
};

struct EveryNode : ASTNode {
  ASTNodePtr interval; // expression for interval (in seconds/ticks)
  std::vector<ASTNodePtr> body;
  EveryNode() : ASTNode(NodeKind::Every) {}
};

struct AfterNode : ASTNode {
  ASTNodePtr delay; // expression for delay
  std::vector<ASTNodePtr> body;
  AfterNode() : ASTNode(NodeKind::After) {}
};

// ─── Match ───────────────────────────────────────────────────────────────────

struct MatchArm {
  ASTNodePtr pattern; // literal or identifier to match
  std::vector<ASTNodePtr> body;
};

struct MatchNode : ASTNode {
  ASTNodePtr subject;
  std::vector<MatchArm> arms;

  MatchNode() : ASTNode(NodeKind::Match) {}
};

// ─── Program Root ────────────────────────────────────────────────────────────

struct ProgramNode {
  std::vector<ASTNodePtr>
      declarations; // Top-level: worlds, components, systems, events, functions
};

} // namespace zpp
