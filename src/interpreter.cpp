#include "interpreter.hpp"
#include <stdexcept>
#include <sstream>
#include <iostream>
#include <cmath>
#include <algorithm>

namespace zpp {

// ─── Value Helpers ──────────────────────────────────────────────────────────

std::string value_to_string(const Value& val) {
    return std::visit([](auto&& arg) -> std::string {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, std::monostate>) return "null";
        else if constexpr (std::is_same_v<T, int64_t>) return std::to_string(arg);
        else if constexpr (std::is_same_v<T, double>) {
            std::ostringstream oss;
            oss << arg;
            return oss.str();
        }
        else if constexpr (std::is_same_v<T, bool>) return arg ? "true" : "false";
        else if constexpr (std::is_same_v<T, std::string>) return arg;
        else if constexpr (std::is_same_v<T, Vec2>) {
            return "vec2(" + std::to_string(arg.x) + ", " + std::to_string(arg.y) + ")";
        }
        else if constexpr (std::is_same_v<T, Vec3>) {
            return "vec3(" + std::to_string(arg.x) + ", " + std::to_string(arg.y) +
                   ", " + std::to_string(arg.z) + ")";
        }
        else if constexpr (std::is_same_v<T, uint64_t>) return "entity#" + std::to_string(arg);
        else return "?";
    }, val);
}

double value_to_double(const Value& val) {
    return std::visit([](auto&& arg) -> double {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, int64_t>) return static_cast<double>(arg);
        else if constexpr (std::is_same_v<T, double>) return arg;
        else if constexpr (std::is_same_v<T, bool>) return arg ? 1.0 : 0.0;
        else return 0.0;
    }, val);
}

int64_t value_to_int(const Value& val) {
    return std::visit([](auto&& arg) -> int64_t {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, int64_t>) return arg;
        else if constexpr (std::is_same_v<T, double>) return static_cast<int64_t>(arg);
        else if constexpr (std::is_same_v<T, bool>) return arg ? 1 : 0;
        else if constexpr (std::is_same_v<T, uint64_t>) return static_cast<int64_t>(arg);
        else return 0;
    }, val);
}

bool value_to_bool(const Value& val) {
    return std::visit([](auto&& arg) -> bool {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, std::monostate>) return false;
        else if constexpr (std::is_same_v<T, int64_t>) return arg != 0;
        else if constexpr (std::is_same_v<T, double>) return arg != 0.0;
        else if constexpr (std::is_same_v<T, bool>) return arg;
        else if constexpr (std::is_same_v<T, std::string>) return !arg.empty();
        else if constexpr (std::is_same_v<T, uint64_t>) return arg != 0;
        else return true;
    }, val);
}

// ─── Environment ────────────────────────────────────────────────────────────

void Environment::define(const std::string& name, Value val) {
    variables_[name] = std::move(val);
}

Value Environment::get(const std::string& name) const {
    auto it = variables_.find(name);
    if (it != variables_.end()) return it->second;
    if (parent_) return parent_->get(name);
    throw std::runtime_error("Undefined variable: " + name);
}

bool Environment::has(const std::string& name) const {
    if (variables_.count(name)) return true;
    if (parent_) return parent_->has(name);
    return false;
}

void Environment::set(const std::string& name, Value val) {
    auto it = variables_.find(name);
    if (it != variables_.end()) {
        it->second = std::move(val);
        return;
    }
    if (parent_) {
        parent_->set(name, std::move(val));
        return;
    }
    throw std::runtime_error("Undefined variable (cannot set): " + name);
}

// ─── Interpreter Construction ───────────────────────────────────────────────

Interpreter::Interpreter()
    : global_env_(std::make_shared<Environment>()),
      current_tick_(0),
      next_entity_id_(1),
      delta_time_(1.0 / 60.0)
{
    // Set up collision callback to trigger collision handlers
    physics_world_.set_collision_callback([this](const CollisionResult& result) {
        for (auto& handler : collision_handlers_) {
            if (handler.entity_id == result.entity_a || handler.entity_id == result.entity_b) {
                auto scope = std::make_shared<Environment>(handler.env);
                uint64_t other_id = (handler.entity_id == result.entity_a)
                    ? result.entity_b : result.entity_a;
                scope->define(handler.other_name, other_id);
                exec_block(handler.body, scope);
            }
        }
    });
}

Interpreter::~Interpreter() = default;

// ─── Execution ──────────────────────────────────────────────────────────────

void Interpreter::execute(const ProgramNode& program) {
    // First pass: register all declarations
    for (const auto& decl : program.declarations) {
        process_declaration(decl);
    }
}

void Interpreter::process_declaration(const ASTNodePtr& node) {
    switch (node->kind) {
        case NodeKind::World:
            process_world(std::static_pointer_cast<WorldNode>(node));
            break;
        case NodeKind::Entity:
            process_entity_template(std::static_pointer_cast<EntityNode>(node));
            break;
        case NodeKind::Component:
            process_component_def(std::static_pointer_cast<ComponentNode>(node));
            break;
        case NodeKind::System:
            process_system_def(std::static_pointer_cast<SystemNode>(node));
            break;
        case NodeKind::Event:
            process_event_def(std::static_pointer_cast<EventNode>(node));
            break;
        case NodeKind::State:
            process_state_def(std::static_pointer_cast<StateNode>(node));
            break;
        case NodeKind::PhysicsZone:
            process_physics_zone(std::static_pointer_cast<PhysicsZoneNode>(node));
            break;
        case NodeKind::Function:
            process_function_def(std::static_pointer_cast<FunctionNode>(node));
            break;
        default:
            exec_statement(node, global_env_);
            break;
    }
}

void Interpreter::process_world(const std::shared_ptr<WorldNode>& node) {
    std::cout << "[Z++] Initializing world: " << node->name << std::endl;
    for (const auto& decl : node->declarations) {
        process_declaration(decl);
    }
}

void Interpreter::process_entity_template(const std::shared_ptr<EntityNode>& node) {
    entity_templates_[node->name] = node;
}

void Interpreter::process_component_def(const std::shared_ptr<ComponentNode>& node) {
    ComponentDef def;
    def.name = node->name;
    def.fields = node->fields;
    for (const auto& [name, default_expr] : node->defaults) {
        def.defaults[name] = eval_expr(default_expr, global_env_);
    }
    component_defs_[node->name] = std::move(def);
}

void Interpreter::process_system_def(const std::shared_ptr<SystemNode>& node) {
    SystemDef def;
    def.name = node->name;
    def.query_components = node->query_components;
    def.exclude_components = node->exclude_components;
    def.body = node->body;
    system_defs_.push_back(std::move(def));
}

void Interpreter::process_event_def(const std::shared_ptr<EventNode>& node) {
    event_defs_[node->name] = node;
}

void Interpreter::process_state_def(const std::shared_ptr<StateNode>& node) {
    state_defs_[node->name] = node;
}

void Interpreter::process_physics_zone(const std::shared_ptr<PhysicsZoneNode>& node) {
    PhysicsZone zone;
    zone.name = node->name;

    if (node->gravity_expr) {
        zone.constants.gravity = static_cast<float>(value_to_double(eval_expr(node->gravity_expr, global_env_)));
    }
    if (node->friction_expr) {
        zone.constants.default_friction = static_cast<float>(value_to_double(eval_expr(node->friction_expr, global_env_)));
    }
    if (node->bounce_expr) {
        zone.constants.default_bounce = static_cast<float>(value_to_double(eval_expr(node->bounce_expr, global_env_)));
    }

    physics_world_.add_zone(zone);

    for (const auto& stmt : node->body) {
        exec_statement(stmt, global_env_);
    }
}

void Interpreter::process_function_def(const std::shared_ptr<FunctionNode>& node) {
    FunctionDef def;
    def.name = node->name;
    def.params = node->params;
    def.return_type = node->return_type;
    def.body = node->body;
    function_defs_[node->name] = std::move(def);
}

// ─── Statement Execution ────────────────────────────────────────────────────

void Interpreter::exec_statement(const ASTNodePtr& node, std::shared_ptr<Environment> env) {
    switch (node->kind) {
        case NodeKind::VarDecl:
            exec_var_decl(std::static_pointer_cast<VarDeclNode>(node), env);
            break;
        case NodeKind::Assign:
            exec_assign(std::static_pointer_cast<AssignNode>(node), env);
            break;
        case NodeKind::If:
            exec_if(std::static_pointer_cast<IfNode>(node), env);
            break;
        case NodeKind::While:
            exec_while(std::static_pointer_cast<WhileNode>(node), env);
            break;
        case NodeKind::For:
            exec_for(std::static_pointer_cast<ForNode>(node), env);
            break;
        case NodeKind::Print:
            exec_print(std::static_pointer_cast<PrintNode>(node), env);
            break;
        case NodeKind::Spawn:
            exec_spawn(std::static_pointer_cast<SpawnNode>(node), env);
            break;
        case NodeKind::Destroy:
            exec_destroy(std::static_pointer_cast<DestroyNode>(node), env);
            break;
        case NodeKind::Attach:
            exec_attach(std::static_pointer_cast<AttachNode>(node), env);
            break;
        case NodeKind::Detach:
            exec_detach(std::static_pointer_cast<DetachNode>(node), env);
            break;
        case NodeKind::Query:
            exec_query(std::static_pointer_cast<QueryNode>(node), env);
            break;
        case NodeKind::Broadcast:
            exec_broadcast(std::static_pointer_cast<BroadcastNode>(node), env);
            break;
        case NodeKind::Emit:
            exec_emit(std::static_pointer_cast<EmitNode>(node), env);
            break;
        case NodeKind::Antigravity:
            exec_antigravity(std::static_pointer_cast<AntigravityNode>(node), env);
            break;
        case NodeKind::Return: {
            auto ret = std::static_pointer_cast<ReturnNode>(node);
            Value v = ret->value ? eval_expr(ret->value, env) : Value(std::monostate{});
            throw ReturnSignal{v};
        }
        case NodeKind::Break:
            throw BreakSignal{};
        case NodeKind::Continue:
            throw ContinueSignal{};
        default:
            // Expression statement
            eval_expr(node, env);
            break;
    }
}

void Interpreter::exec_block(const std::vector<ASTNodePtr>& stmts, std::shared_ptr<Environment> env) {
    for (const auto& stmt : stmts) {
        exec_statement(stmt, env);
    }
}

void Interpreter::exec_var_decl(const std::shared_ptr<VarDeclNode>& node, std::shared_ptr<Environment> env) {
    Value val = std::monostate{};
    if (node->initializer) {
        val = eval_expr(node->initializer, env);
    }
    env->define(node->name, val);
}

void Interpreter::exec_assign(const std::shared_ptr<AssignNode>& node, std::shared_ptr<Environment> env) {
    Value rhs = eval_expr(node->value, env);

    if (node->target->kind == NodeKind::Identifier) {
        auto id = std::static_pointer_cast<IdentifierNode>(node->target);

        if (node->op == TokenType::Assign) {
            env->set(id->name, rhs);
        } else {
            Value lhs = env->get(id->name);
            double a = value_to_double(lhs);
            double b = value_to_double(rhs);
            switch (node->op) {
                case TokenType::PlusAssign:  env->set(id->name, Value(a + b)); break;
                case TokenType::MinusAssign: env->set(id->name, Value(a - b)); break;
                case TokenType::StarAssign:  env->set(id->name, Value(a * b)); break;
                case TokenType::SlashAssign: env->set(id->name, Value(a / b)); break;
                default: break;
            }
        }
    } else if (node->target->kind == NodeKind::MemberAccess) {
        auto ma = std::static_pointer_cast<MemberAccessNode>(node->target);
        // Handle entity.component.field assignment
        if (ma->object->kind == NodeKind::MemberAccess) {
            auto inner = std::static_pointer_cast<MemberAccessNode>(ma->object);
            Value entity_val = eval_expr(inner->object, env);
            uint64_t eid = std::get<uint64_t>(entity_val);
            auto& entity = get_entity(eid);
            std::string comp = inner->member;
            std::string field = ma->member;

            if (node->op == TokenType::Assign) {
                entity.components[comp][field] = rhs;
            } else {
                double a = value_to_double(entity.components[comp][field]);
                double b = value_to_double(rhs);
                switch (node->op) {
                    case TokenType::PlusAssign:  entity.components[comp][field] = Value(a + b); break;
                    case TokenType::MinusAssign: entity.components[comp][field] = Value(a - b); break;
                    case TokenType::StarAssign:  entity.components[comp][field] = Value(a * b); break;
                    case TokenType::SlashAssign: entity.components[comp][field] = Value(a / b); break;
                    default: break;
                }
            }
        }
    }
}

void Interpreter::exec_if(const std::shared_ptr<IfNode>& node, std::shared_ptr<Environment> env) {
    if (value_to_bool(eval_expr(node->condition, env))) {
        auto scope = std::make_shared<Environment>(env);
        exec_block(node->then_body, scope);
        return;
    }

    for (const auto& [cond, body] : node->elif_branches) {
        if (value_to_bool(eval_expr(cond, env))) {
            auto scope = std::make_shared<Environment>(env);
            exec_block(body, scope);
            return;
        }
    }

    if (!node->else_body.empty()) {
        auto scope = std::make_shared<Environment>(env);
        exec_block(node->else_body, scope);
    }
}

void Interpreter::exec_while(const std::shared_ptr<WhileNode>& node, std::shared_ptr<Environment> env) {
    while (value_to_bool(eval_expr(node->condition, env))) {
        try {
            auto scope = std::make_shared<Environment>(env);
            exec_block(node->body, scope);
        } catch (const BreakSignal&) {
            break;
        } catch (const ContinueSignal&) {
            continue;
        }
    }
}

void Interpreter::exec_for(const std::shared_ptr<ForNode>& node, std::shared_ptr<Environment> env) {
    Value iterable = eval_expr(node->iterable, env);

    // If it's an int, iterate 0..n
    if (std::holds_alternative<int64_t>(iterable)) {
        int64_t n = std::get<int64_t>(iterable);
        for (int64_t i = 0; i < n; i++) {
            try {
                auto scope = std::make_shared<Environment>(env);
                scope->define(node->iterator_name, Value(i));
                exec_block(node->body, scope);
            } catch (const BreakSignal&) {
                break;
            } catch (const ContinueSignal&) {
                continue;
            }
        }
    }
}

void Interpreter::exec_print(const std::shared_ptr<PrintNode>& node, std::shared_ptr<Environment> env) {
    for (size_t i = 0; i < node->arguments.size(); i++) {
        if (i > 0) std::cout << " ";
        Value val = eval_expr(node->arguments[i], env);
        std::cout << value_to_string(val);
    }
    std::cout << std::endl;
}

void Interpreter::exec_spawn(const std::shared_ptr<SpawnNode>& node, std::shared_ptr<Environment> env) {
    uint64_t eid = spawn_entity(node->entity_type, env);

    // Apply component initializers
    for (const auto& [field, expr] : node->component_inits) {
        Value val = eval_expr(expr, env);
        // Store in the entity's default component
        auto& entity = get_entity(eid);
        entity.components["__init"][field] = val;
    }
}

void Interpreter::exec_destroy(const std::shared_ptr<DestroyNode>& node, std::shared_ptr<Environment> env) {
    Value target = eval_expr(node->target, env);
    if (std::holds_alternative<uint64_t>(target)) {
        destroy_entity(std::get<uint64_t>(target));
    }
}

void Interpreter::exec_attach(const std::shared_ptr<AttachNode>& node, std::shared_ptr<Environment> env) {
    uint64_t eid = 0;

    if (node->target) {
        Value target = eval_expr(node->target, env);
        eid = std::get<uint64_t>(target);
    } else if (env->has("self")) {
        eid = std::get<uint64_t>(env->get("self"));
    }

    if (eid == 0) return;

    auto& entity = get_entity(eid);
    std::unordered_map<std::string, Value> fields;

    // Apply defaults from component definition
    auto def_it = component_defs_.find(node->component_name);
    if (def_it != component_defs_.end()) {
        for (const auto& [name, val] : def_it->second.defaults) {
            fields[name] = val;
        }
    }

    // Apply initializer overrides
    for (const auto& [name, expr] : node->field_inits) {
        fields[name] = eval_expr(expr, env);
    }

    entity.components[node->component_name] = std::move(fields);
}

void Interpreter::exec_detach(const std::shared_ptr<DetachNode>& node, std::shared_ptr<Environment> env) {
    uint64_t eid = 0;
    if (node->target) {
        Value target = eval_expr(node->target, env);
        eid = std::get<uint64_t>(target);
    } else if (env->has("self")) {
        eid = std::get<uint64_t>(env->get("self"));
    }
    if (eid == 0) return;

    auto& entity = get_entity(eid);
    entity.components.erase(node->component_name);
}

void Interpreter::exec_query(const std::shared_ptr<QueryNode>& node, std::shared_ptr<Environment> env) {
    for (auto& [eid, entity] : entities_) {
        if (!entity.alive) continue;

        // Check 'with' components
        bool match = true;
        for (const auto& comp : node->with_components) {
            if (entity.components.find(comp) == entity.components.end()) {
                match = false;
                break;
            }
        }
        if (!match) continue;

        // Check 'without' components
        for (const auto& comp : node->without_components) {
            if (entity.components.find(comp) != entity.components.end()) {
                match = false;
                break;
            }
        }
        if (!match) continue;

        // Execute body with entity bound
        auto scope = std::make_shared<Environment>(env);
        scope->define(node->iterator_name, Value(static_cast<uint64_t>(eid)));
        scope->define("self", Value(static_cast<uint64_t>(eid)));
        exec_block(node->body, scope);
    }
}

void Interpreter::exec_broadcast(const std::shared_ptr<BroadcastNode>& node, std::shared_ptr<Environment> env) {
    EventData data;
    for (const auto& [name, expr] : node->fields) {
        Value val = eval_expr(expr, env);
        // Convert Value to EventFieldValue
        if (std::holds_alternative<int64_t>(val))
            data[name] = std::get<int64_t>(val);
        else if (std::holds_alternative<double>(val))
            data[name] = std::get<double>(val);
        else if (std::holds_alternative<bool>(val))
            data[name] = std::get<bool>(val);
        else if (std::holds_alternative<std::string>(val))
            data[name] = std::get<std::string>(val);
    }
    event_bus_.broadcast(node->event_name, std::move(data));
}

void Interpreter::exec_emit(const std::shared_ptr<EmitNode>& node, std::shared_ptr<Environment> env) {
    EventData data;
    for (const auto& [name, expr] : node->fields) {
        Value val = eval_expr(expr, env);
        if (std::holds_alternative<int64_t>(val))
            data[name] = std::get<int64_t>(val);
        else if (std::holds_alternative<double>(val))
            data[name] = std::get<double>(val);
        else if (std::holds_alternative<bool>(val))
            data[name] = std::get<bool>(val);
        else if (std::holds_alternative<std::string>(val))
            data[name] = std::get<std::string>(val);
    }

    uint64_t source = 0;
    if (env->has("self")) {
        source = std::get<uint64_t>(env->get("self"));
    }
    event_bus_.emit(node->event_name, source, std::move(data));
}

void Interpreter::exec_antigravity(const std::shared_ptr<AntigravityNode>& node, std::shared_ptr<Environment> env) {
    bool previous = in_antigravity_;
    in_antigravity_ = true;
    physics_world_.set_antigravity(true);

    auto scope = std::make_shared<Environment>(env);
    exec_block(node->body, scope);

    in_antigravity_ = previous;
    physics_world_.set_antigravity(previous);
}

// ─── Entity Management ─────────────────────────────────────────────────────

EntityInstance& Interpreter::get_entity(uint64_t id) {
    auto it = entities_.find(id);
    if (it == entities_.end()) {
        throw std::runtime_error("Entity not found: " + std::to_string(id));
    }
    return it->second;
}

uint64_t Interpreter::spawn_entity(const std::string& type_name, std::shared_ptr<Environment> env) {
    uint64_t eid = next_entity_id_++;

    EntityInstance entity;
    entity.id = eid;
    entity.type_name = type_name;
    entity.alive = true;

    entities_[eid] = std::move(entity);

    // Allocate in arena
    arena_.allocate_for_entity(eid, sizeof(EntityInstance));

    // If we have a template, apply it
    auto it = entity_templates_.find(type_name);
    if (it != entity_templates_.end()) {
        auto tmpl = it->second;
        auto entity_env = std::make_shared<Environment>(env);
        entity_env->define("self", Value(static_cast<uint64_t>(eid)));

        // Process attach statements
        for (const auto& comp_node : tmpl->components) {
            exec_statement(comp_node, entity_env);
        }

        // Process body statements
        for (const auto& stmt : tmpl->body) {
            exec_statement(stmt, entity_env);
        }

        // Register handlers
        register_entity_handlers(tmpl, eid, entity_env);
    }

    std::cout << "[Z++] Spawned entity '" << type_name << "' (id=" << eid << ")" << std::endl;
    return eid;
}

void Interpreter::destroy_entity(uint64_t id) {
    auto it = entities_.find(id);
    if (it != entities_.end()) {
        it->second.alive = false;
        std::cout << "[Z++] Destroyed entity '" << it->second.type_name << "' (id=" << id << ")" << std::endl;

        // Release from arena
        arena_.release_entity(id);

        // Remove from physics
        physics_world_.remove_body(id);

        // Unsubscribe events
        event_bus_.unsubscribe_entity(id);

        // Remove handlers
        tick_handlers_.erase(
            std::remove_if(tick_handlers_.begin(), tick_handlers_.end(),
                [id](const TickHandler& h) { return h.entity_id == id; }),
            tick_handlers_.end());

        collision_handlers_.erase(
            std::remove_if(collision_handlers_.begin(), collision_handlers_.end(),
                [id](const CollisionHandler& h) { return h.entity_id == id; }),
            collision_handlers_.end());

        entities_.erase(it);
    }
}

bool Interpreter::entity_has_component(uint64_t id, const std::string& component) const {
    auto it = entities_.find(id);
    if (it == entities_.end()) return false;
    return it->second.components.find(component) != it->second.components.end();
}

void Interpreter::register_entity_handlers(const std::shared_ptr<EntityNode>& tmpl,
                                            uint64_t entity_id,
                                            std::shared_ptr<Environment> env) {
    for (const auto& handler_node : tmpl->handlers) {
        switch (handler_node->kind) {
            case NodeKind::OnTick: {
                auto h = std::static_pointer_cast<OnTickNode>(handler_node);
                tick_handlers_.push_back({h->body, env, entity_id});
                break;
            }
            case NodeKind::OnCollide: {
                auto h = std::static_pointer_cast<OnCollideNode>(handler_node);
                collision_handlers_.push_back({h->other_name, h->body, env, entity_id});
                break;
            }
            case NodeKind::OnEvent: {
                auto h = std::static_pointer_cast<OnEventNode>(handler_node);
                event_handlers_.push_back({h->event_name, h->binding_name, h->body, env, entity_id});

                // Also register with the event bus
                event_bus_.subscribe(h->event_name,
                    [this, h, env, entity_id](const EventInstance& evt) {
                        auto scope = std::make_shared<Environment>(env);
                        scope->define("self", Value(static_cast<uint64_t>(entity_id)));
                        // Bind event fields
                        for (const auto& [key, val] : evt.data) {
                            std::visit([&scope, &key](auto&& arg) {
                                using T = std::decay_t<decltype(arg)>;
                                if constexpr (std::is_same_v<T, int64_t>)
                                    scope->define(key, Value(arg));
                                else if constexpr (std::is_same_v<T, double>)
                                    scope->define(key, Value(arg));
                                else if constexpr (std::is_same_v<T, bool>)
                                    scope->define(key, Value(arg));
                                else if constexpr (std::is_same_v<T, std::string>)
                                    scope->define(key, Value(arg));
                            }, val);
                        }
                        exec_block(h->body, scope);
                    }, entity_id);
                break;
            }
            case NodeKind::Every: {
                auto h = std::static_pointer_cast<EveryNode>(handler_node);
                double interval = value_to_double(eval_expr(h->interval, env));
                timers_.push_back({interval, 0.0, h->body, env, false, false});
                break;
            }
            case NodeKind::After: {
                auto h = std::static_pointer_cast<AfterNode>(handler_node);
                double delay = value_to_double(eval_expr(h->delay, env));
                timers_.push_back({delay, 0.0, h->body, env, true, false});
                break;
            }
            default:
                break;
        }
    }
}

// ─── Expression Evaluation ──────────────────────────────────────────────────

Value Interpreter::eval_expr(const ASTNodePtr& node, std::shared_ptr<Environment> env) {
    switch (node->kind) {
        case NodeKind::Literal: {
            auto lit = std::static_pointer_cast<LiteralNode>(node);
            return std::visit([](auto&& arg) -> Value {
                using T = std::decay_t<decltype(arg)>;
                if constexpr (std::is_same_v<T, int64_t>) return Value(arg);
                else if constexpr (std::is_same_v<T, double>) return Value(arg);
                else if constexpr (std::is_same_v<T, bool>) return Value(arg);
                else if constexpr (std::is_same_v<T, std::string>) return Value(arg);
                else if constexpr (std::is_same_v<T, Vec2>) return Value(arg);
                else if constexpr (std::is_same_v<T, Vec3>) return Value(arg);
                else return Value(std::monostate{});
            }, lit->value);
        }

        case NodeKind::Identifier: {
            auto id = std::static_pointer_cast<IdentifierNode>(node);
            if (id->name == "deltatime") return Value(delta_time_);
            return env->get(id->name);
        }

        case NodeKind::BinaryExpr:
            return eval_binary(std::static_pointer_cast<BinaryExprNode>(node), env);

        case NodeKind::UnaryExpr:
            return eval_unary(std::static_pointer_cast<UnaryExprNode>(node), env);

        case NodeKind::CallExpr:
            return eval_call(std::static_pointer_cast<CallExprNode>(node), env);

        case NodeKind::MemberAccess:
            return eval_member_access(std::static_pointer_cast<MemberAccessNode>(node), env);

        default:
            return Value(std::monostate{});
    }
}

Value Interpreter::eval_binary(const std::shared_ptr<BinaryExprNode>& node, std::shared_ptr<Environment> env) {
    Value lhs = eval_expr(node->left, env);
    Value rhs = eval_expr(node->right, env);

    // String concatenation
    if (node->op == TokenType::Plus &&
        (std::holds_alternative<std::string>(lhs) || std::holds_alternative<std::string>(rhs))) {
        return Value(value_to_string(lhs) + value_to_string(rhs));
    }

    // Vec2 arithmetic
    if (std::holds_alternative<Vec2>(lhs) && std::holds_alternative<Vec2>(rhs)) {
        Vec2 a = std::get<Vec2>(lhs);
        Vec2 b = std::get<Vec2>(rhs);
        switch (node->op) {
            case TokenType::Plus:  return Value(Vec2(a.x + b.x, a.y + b.y));
            case TokenType::Minus: return Value(Vec2(a.x - b.x, a.y - b.y));
            case TokenType::Star:  return Value(Vec2(a.x * b.x, a.y * b.y));
            default: break;
        }
    }

    // Numeric operations
    double a = value_to_double(lhs);
    double b = value_to_double(rhs);

    switch (node->op) {
        case TokenType::Plus:         return Value(a + b);
        case TokenType::Minus:        return Value(a - b);
        case TokenType::Star:         return Value(a * b);
        case TokenType::Slash:
            if (b == 0.0) throw std::runtime_error("Division by zero");
            return Value(a / b);
        case TokenType::Percent:
            return Value(static_cast<double>(static_cast<int64_t>(a) % static_cast<int64_t>(b)));
        case TokenType::Equal:        return Value(a == b);
        case TokenType::NotEqual:     return Value(a != b);
        case TokenType::Less:         return Value(a < b);
        case TokenType::LessEqual:    return Value(a <= b);
        case TokenType::Greater:      return Value(a > b);
        case TokenType::GreaterEqual: return Value(a >= b);
        case TokenType::And:          return Value(value_to_bool(lhs) && value_to_bool(rhs));
        case TokenType::Or:           return Value(value_to_bool(lhs) || value_to_bool(rhs));
        default:
            throw std::runtime_error("Unknown binary operator");
    }
}

Value Interpreter::eval_unary(const std::shared_ptr<UnaryExprNode>& node, std::shared_ptr<Environment> env) {
    Value operand = eval_expr(node->operand, env);

    switch (node->op) {
        case TokenType::Minus:
            return Value(-value_to_double(operand));
        case TokenType::Not:
            return Value(!value_to_bool(operand));
        default:
            throw std::runtime_error("Unknown unary operator");
    }
}

Value Interpreter::eval_call(const std::shared_ptr<CallExprNode>& node, std::shared_ptr<Environment> env) {
    // Check for built-in constructors
    if (node->callee->kind == NodeKind::Identifier) {
        auto callee_id = std::static_pointer_cast<IdentifierNode>(node->callee);

        if (callee_id->name == "vec2" && node->arguments.size() == 2) {
            float x = static_cast<float>(value_to_double(eval_expr(node->arguments[0], env)));
            float y = static_cast<float>(value_to_double(eval_expr(node->arguments[1], env)));
            return Value(Vec2(x, y));
        }

        if (callee_id->name == "vec3" && node->arguments.size() == 3) {
            float x = static_cast<float>(value_to_double(eval_expr(node->arguments[0], env)));
            float y = static_cast<float>(value_to_double(eval_expr(node->arguments[1], env)));
            float z = static_cast<float>(value_to_double(eval_expr(node->arguments[2], env)));
            return Value(Vec3(x, y, z));
        }

        // Built-in math functions
        if (callee_id->name == "abs" && node->arguments.size() == 1) {
            return Value(std::abs(value_to_double(eval_expr(node->arguments[0], env))));
        }
        if (callee_id->name == "sqrt" && node->arguments.size() == 1) {
            return Value(std::sqrt(value_to_double(eval_expr(node->arguments[0], env))));
        }
        if (callee_id->name == "sin" && node->arguments.size() == 1) {
            return Value(std::sin(value_to_double(eval_expr(node->arguments[0], env))));
        }
        if (callee_id->name == "cos" && node->arguments.size() == 1) {
            return Value(std::cos(value_to_double(eval_expr(node->arguments[0], env))));
        }
        if (callee_id->name == "min" && node->arguments.size() == 2) {
            double a = value_to_double(eval_expr(node->arguments[0], env));
            double b = value_to_double(eval_expr(node->arguments[1], env));
            return Value(std::min(a, b));
        }
        if (callee_id->name == "max" && node->arguments.size() == 2) {
            double a = value_to_double(eval_expr(node->arguments[0], env));
            double b = value_to_double(eval_expr(node->arguments[1], env));
            return Value(std::max(a, b));
        }

        // User-defined functions
        auto func_it = function_defs_.find(callee_id->name);
        if (func_it != function_defs_.end()) {
            const auto& func = func_it->second;
            auto func_env = std::make_shared<Environment>(global_env_);

            // Bind parameters
            for (size_t i = 0; i < func.params.size() && i < node->arguments.size(); i++) {
                Value arg_val = eval_expr(node->arguments[i], env);
                func_env->define(func.params[i].first, arg_val);
            }

            try {
                exec_block(func.body, func_env);
            } catch (const ReturnSignal& ret) {
                return ret.value;
            }

            return Value(std::monostate{});
        }
    }

    return Value(std::monostate{});
}

Value Interpreter::eval_member_access(const std::shared_ptr<MemberAccessNode>& node, std::shared_ptr<Environment> env) {
    Value obj = eval_expr(node->object, env);

    // Vec2 member access
    if (std::holds_alternative<Vec2>(obj)) {
        Vec2 v = std::get<Vec2>(obj);
        if (node->member == "x") return Value(static_cast<double>(v.x));
        if (node->member == "y") return Value(static_cast<double>(v.y));
    }

    // Vec3 member access
    if (std::holds_alternative<Vec3>(obj)) {
        Vec3 v = std::get<Vec3>(obj);
        if (node->member == "x") return Value(static_cast<double>(v.x));
        if (node->member == "y") return Value(static_cast<double>(v.y));
        if (node->member == "z") return Value(static_cast<double>(v.z));
    }

    // Entity component access: entity.ComponentName -> returns component fields as composite
    if (std::holds_alternative<uint64_t>(obj)) {
        uint64_t eid = std::get<uint64_t>(obj);
        auto& entity = get_entity(eid);

        // Check if it's a component name
        auto comp_it = entity.components.find(node->member);
        if (comp_it != entity.components.end()) {
            // Return entity id — further member access will drill into fields
            // We need to handle this in a special way for chained access
            return Value(static_cast<uint64_t>(eid));
        }

        // Check if it's a field of any component
        for (auto& [comp_name, fields] : entity.components) {
            auto field_it = fields.find(node->member);
            if (field_it != fields.end()) {
                return field_it->second;
            }
        }
    }

    return Value(std::monostate{});
}

// ─── Game Loop ──────────────────────────────────────────────────────────────

void Interpreter::run_game_loop(int max_ticks, double fixed_dt) {
    delta_time_ = fixed_dt;

    std::cout << "[Z++] Starting game loop (" << max_ticks << " ticks @ "
              << (1.0 / fixed_dt) << " Hz)" << std::endl;
    std::cout << "[Z++] Entities: " << entities_.size()
              << " | Systems: " << system_defs_.size()
              << " | Tick handlers: " << tick_handlers_.size() << std::endl;

    for (int tick = 0; tick < max_ticks; tick++) {
        current_tick_ = tick;
        frame_alloc_.reset();

        // Update event bus tick
        event_bus_.tick(current_tick_);

        // 1. Run systems
        tick_phase_systems();

        // 2. Run tick handlers
        tick_phase_handlers();

        // 3. Process timers
        tick_phase_timers(fixed_dt);

        // 4. Step physics
        tick_phase_physics(static_cast<float>(fixed_dt));

        // 5. Dispatch events
        tick_phase_events();

        // 6. Cleanup dead entities
        tick_phase_cleanup();

        // Update arena tick
        arena_.tick(current_tick_);
    }

    std::cout << "[Z++] Game loop finished after " << max_ticks << " ticks" << std::endl;
    std::cout << "[Z++] Final entity count: " << entities_.size() << std::endl;
    std::cout << "[Z++] Arena: " << arena_.total_allocated() << " bytes in "
              << arena_.block_count() << " blocks" << std::endl;
    std::cout << "[Z++] Event history: " << event_bus_.history().size() << " events" << std::endl;
}

void Interpreter::tick_phase_systems() {
    for (auto& sys : system_defs_) {
        for (auto& [eid, entity] : entities_) {
            if (!entity.alive) continue;

            // Check query components
            bool match = true;
            for (const auto& comp : sys.query_components) {
                if (entity.components.find(comp) == entity.components.end()) {
                    match = false;
                    break;
                }
            }
            if (!match) continue;

            for (const auto& comp : sys.exclude_components) {
                if (entity.components.find(comp) != entity.components.end()) {
                    match = false;
                    break;
                }
            }
            if (!match) continue;

            auto scope = std::make_shared<Environment>(global_env_);
            scope->define("self", Value(static_cast<uint64_t>(eid)));
            scope->define("deltatime", Value(delta_time_));
            exec_block(sys.body, scope);
        }
    }
}

void Interpreter::tick_phase_handlers() {
    for (auto& handler : tick_handlers_) {
        if (entities_.find(handler.entity_id) == entities_.end()) continue;
        if (!entities_[handler.entity_id].alive) continue;

        auto scope = std::make_shared<Environment>(handler.env);
        scope->define("self", Value(static_cast<uint64_t>(handler.entity_id)));
        scope->define("deltatime", Value(delta_time_));
        exec_block(handler.body, scope);
    }
}

void Interpreter::tick_phase_timers(double dt) {
    for (auto& timer : timers_) {
        if (timer.is_one_shot && timer.fired) continue;

        timer.accumulated += dt;
        if (timer.accumulated >= timer.interval) {
            timer.accumulated -= timer.interval;
            timer.fired = true;

            auto scope = std::make_shared<Environment>(timer.env);
            scope->define("deltatime", Value(dt));
            exec_block(timer.body, scope);
        }
    }

    // Remove fired one-shot timers
    timers_.erase(
        std::remove_if(timers_.begin(), timers_.end(),
            [](const TimerEntry& t) { return t.is_one_shot && t.fired; }),
        timers_.end());
}

void Interpreter::tick_phase_physics(float dt) {
    // Sync entity positions to physics bodies
    for (auto& [eid, entity] : entities_) {
        if (!entity.alive) continue;

        auto pos_it = entity.components.find("Position");
        auto vel_it = entity.components.find("Velocity");

        if (pos_it != entity.components.end()) {
            RigidBody* body = physics_world_.get_body(eid);
            if (!body) {
                // Create physics body for this entity
                RigidBody new_body;
                new_body.entity_id = eid;

                auto& pos_fields = pos_it->second;
                if (pos_fields.count("x")) new_body.position.x = static_cast<float>(value_to_double(pos_fields["x"]));
                if (pos_fields.count("y")) new_body.position.y = static_cast<float>(value_to_double(pos_fields["y"]));

                if (vel_it != entity.components.end()) {
                    auto& vel_fields = vel_it->second;
                    if (vel_fields.count("x")) new_body.velocity.x = static_cast<float>(value_to_double(vel_fields["x"]));
                    if (vel_fields.count("y")) new_body.velocity.y = static_cast<float>(value_to_double(vel_fields["y"]));
                }

                auto mass_it = entity.components.find("Mass");
                if (mass_it != entity.components.end() && mass_it->second.count("value")) {
                    new_body.set_mass(static_cast<float>(value_to_double(mass_it->second["value"])));
                }

                new_body.sync_collider(0.5f, 0.5f);
                physics_world_.add_body(new_body);
            }
        }
    }

    // Step physics
    physics_world_.step(dt);

    // Sync physics back to entities
    for (auto& [eid, entity] : entities_) {
        if (!entity.alive) continue;

        RigidBody* body = physics_world_.get_body(eid);
        if (body) {
            entity.components["Position"]["x"] = Value(static_cast<double>(body->position.x));
            entity.components["Position"]["y"] = Value(static_cast<double>(body->position.y));
            entity.components["Velocity"]["x"] = Value(static_cast<double>(body->velocity.x));
            entity.components["Velocity"]["y"] = Value(static_cast<double>(body->velocity.y));
        }
    }
}

void Interpreter::tick_phase_events() {
    event_bus_.dispatch();
}

void Interpreter::tick_phase_cleanup() {
    std::vector<uint64_t> dead;
    for (auto& [eid, entity] : entities_) {
        if (!entity.alive) dead.push_back(eid);
    }
    for (uint64_t eid : dead) {
        destroy_entity(eid);
    }
}

} // namespace zpp
