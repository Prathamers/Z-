#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include "ast.hpp"
#include "event_system.hpp"
#include "memory_arena.hpp"
#include "physics.hpp"

namespace zpp {

// ─── Runtime Value ──────────────────────────────────────────────────────────

using Value = std::variant<std::monostate, // null
                           int64_t,        // int
                           double,         // float
                           bool,           // bool
                           std::string,    // string
                           Vec2,           // vec2
                           Vec3,           // vec3
                           uint64_t        // entity reference
                           >;

std::string value_to_string(const Value &val);
double value_to_double(const Value &val);
int64_t value_to_int(const Value &val);
bool value_to_bool(const Value &val);

// ─── Entity ─────────────────────────────────────────────────────────────────

struct EntityInstance {
  uint64_t id;
  std::string type_name;
  std::unordered_map<std::string, std::unordered_map<std::string, Value>>
      components;
  std::string current_state;
  bool alive = true;
};

// ─── Component Definition ───────────────────────────────────────────────────

struct ComponentDef {
  std::string name;
  std::vector<std::pair<std::string, TypeInfo>> fields;
  std::unordered_map<std::string, Value> defaults;
};

// ─── Function Definition ────────────────────────────────────────────────────

struct FunctionDef {
  std::string name;
  std::vector<std::pair<std::string, TypeInfo>> params;
  TypeInfo return_type;
  std::vector<ASTNodePtr> body;
};

// ─── Scope / Environment ────────────────────────────────────────────────────

class Environment {
public:
  Environment() : parent_(nullptr) {}
  explicit Environment(std::shared_ptr<Environment> parent) : parent_(parent) {}

  void define(const std::string &name, Value val);
  Value get(const std::string &name) const;
  bool has(const std::string &name) const;
  void set(const std::string &name, Value val);

  std::shared_ptr<Environment> parent() const { return parent_; }

private:
  std::unordered_map<std::string, Value> variables_;
  std::shared_ptr<Environment> parent_;
};

// ─── Control flow exceptions ────────────────────────────────────────────────

struct ReturnSignal {
  Value value;
};

struct BreakSignal {};
struct ContinueSignal {};

// ─── Timer ──────────────────────────────────────────────────────────────────

struct TimerEntry {
  double interval;    // seconds
  double accumulated; // time since last fire
  std::vector<ASTNodePtr> body;
  std::shared_ptr<Environment> env;
  bool is_one_shot; // for 'after'
  bool fired;
};

// ─── System Definition ─────────────────────────────────────────────────────

struct SystemDef {
  std::string name;
  std::vector<std::string> query_components;
  std::vector<std::string> exclude_components;
  std::vector<ASTNodePtr> body;
};

// ─── Interpreter ────────────────────────────────────────────────────────────

class Interpreter {
public:
  Interpreter();
  ~Interpreter();

  // ── Execution ──
  void execute(const ProgramNode &program);
  void run_game_loop(int max_ticks = 100, double fixed_dt = 1.0 / 60.0);

  // ── Accessors ──
  EventBus &event_bus() { return event_bus_; }
  PhysicsWorld &physics() { return physics_world_; }
  FloatZoneArena &arena() { return arena_; }

  // ── Stats ──
  uint64_t current_tick() const { return current_tick_; }
  size_t entity_count() const { return entities_.size(); }

private:
  // ── Runtime state ──
  std::shared_ptr<Environment> global_env_;
  FloatZoneArena arena_;
  FrameAllocator frame_alloc_;
  EventBus event_bus_;
  PhysicsWorld physics_world_;

  uint64_t current_tick_;
  uint64_t next_entity_id_;
  double delta_time_;

  // ── Definitions ──
  std::unordered_map<std::string, ComponentDef> component_defs_;
  std::unordered_map<std::string, FunctionDef> function_defs_;
  std::unordered_map<std::string, std::shared_ptr<EntityNode>>
      entity_templates_;
  std::unordered_map<std::string, std::shared_ptr<EventNode>> event_defs_;
  std::unordered_map<std::string, std::shared_ptr<StateNode>> state_defs_;
  std::vector<SystemDef> system_defs_;

  // ── Live entities ──
  std::unordered_map<uint64_t, EntityInstance> entities_;

  // ── Tick handlers ──
  struct TickHandler {
    std::vector<ASTNodePtr> body;
    std::shared_ptr<Environment> env;
    uint64_t entity_id;
  };
  std::vector<TickHandler> tick_handlers_;

  // ── Collision handlers ──
  struct CollisionHandler {
    std::string other_name;
    std::vector<ASTNodePtr> body;
    std::shared_ptr<Environment> env;
    uint64_t entity_id;
  };
  std::vector<CollisionHandler> collision_handlers_;

  // ── Event handlers ──
  struct RuntimeEventHandler {
    std::string event_name;
    std::string binding_name;
    std::vector<ASTNodePtr> body;
    std::shared_ptr<Environment> env;
    uint64_t entity_id;
  };
  std::vector<RuntimeEventHandler> event_handlers_;

  // ── Timers ──
  std::vector<TimerEntry> timers_;

  // ── Antigravity scope tracking ──
  bool in_antigravity_ = false;

  // ── Declaration processing ──
  void process_declaration(const ASTNodePtr &node);
  void process_world(const std::shared_ptr<WorldNode> &node);
  void process_entity_template(const std::shared_ptr<EntityNode> &node);
  void process_component_def(const std::shared_ptr<ComponentNode> &node);
  void process_system_def(const std::shared_ptr<SystemNode> &node);
  void process_event_def(const std::shared_ptr<EventNode> &node);
  void process_state_def(const std::shared_ptr<StateNode> &node);
  void process_physics_zone(const std::shared_ptr<PhysicsZoneNode> &node);
  void process_function_def(const std::shared_ptr<FunctionNode> &node);

  // ── Statement execution ──
  void exec_statement(const ASTNodePtr &node, std::shared_ptr<Environment> env);
  void exec_block(const std::vector<ASTNodePtr> &stmts,
                  std::shared_ptr<Environment> env);
  void exec_var_decl(const std::shared_ptr<VarDeclNode> &node,
                     std::shared_ptr<Environment> env);
  void exec_assign(const std::shared_ptr<AssignNode> &node,
                   std::shared_ptr<Environment> env);
  void exec_if(const std::shared_ptr<IfNode> &node,
               std::shared_ptr<Environment> env);
  void exec_while(const std::shared_ptr<WhileNode> &node,
                  std::shared_ptr<Environment> env);
  void exec_for(const std::shared_ptr<ForNode> &node,
                std::shared_ptr<Environment> env);
  void exec_print(const std::shared_ptr<PrintNode> &node,
                  std::shared_ptr<Environment> env);
  void exec_spawn(const std::shared_ptr<SpawnNode> &node,
                  std::shared_ptr<Environment> env);
  void exec_destroy(const std::shared_ptr<DestroyNode> &node,
                    std::shared_ptr<Environment> env);
  void exec_attach(const std::shared_ptr<AttachNode> &node,
                   std::shared_ptr<Environment> env);
  void exec_detach(const std::shared_ptr<DetachNode> &node,
                   std::shared_ptr<Environment> env);
  void exec_query(const std::shared_ptr<QueryNode> &node,
                  std::shared_ptr<Environment> env);
  void exec_broadcast(const std::shared_ptr<BroadcastNode> &node,
                      std::shared_ptr<Environment> env);
  void exec_emit(const std::shared_ptr<EmitNode> &node,
                 std::shared_ptr<Environment> env);
  void exec_antigravity(const std::shared_ptr<AntigravityNode> &node,
                        std::shared_ptr<Environment> env);

  // Register handlers from entity
  void register_entity_handlers(const std::shared_ptr<EntityNode> &tmpl,
                                uint64_t entity_id,
                                std::shared_ptr<Environment> env);

  // ── Expression evaluation ──
  Value eval_expr(const ASTNodePtr &node, std::shared_ptr<Environment> env);
  Value eval_binary(const std::shared_ptr<BinaryExprNode> &node,
                    std::shared_ptr<Environment> env);
  Value eval_unary(const std::shared_ptr<UnaryExprNode> &node,
                   std::shared_ptr<Environment> env);
  Value eval_call(const std::shared_ptr<CallExprNode> &node,
                  std::shared_ptr<Environment> env);
  Value eval_member_access(const std::shared_ptr<MemberAccessNode> &node,
                           std::shared_ptr<Environment> env);

  // ── Game loop phases ──
  void tick_phase_systems();
  void tick_phase_handlers();
  void tick_phase_timers(double dt);
  void tick_phase_events();
  void tick_phase_physics(float dt);
  void tick_phase_cleanup();

  // ── Entity helpers ──
  EntityInstance &get_entity(uint64_t id);
  uint64_t spawn_entity(const std::string &type_name,
                        std::shared_ptr<Environment> env);
  void destroy_entity(uint64_t id);
  bool entity_has_component(uint64_t id, const std::string &component) const;
};

} // namespace zpp
