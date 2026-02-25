#pragma once

#include <cmath>
#include <vector>
#include <string>
#include <unordered_map>
#include <cstdint>
#include <functional>
#include "ast.hpp"

namespace zpp {

// ─── Physics Constants ──────────────────────────────────────────────────────

struct PhysicsConstants {
    float gravity         = -9.81f;     // m/s² (negative = downward)
    float default_mass    = 1.0f;
    float default_bounce  = 0.5f;
    float default_friction = 0.3f;
    float air_resistance  = 0.01f;
    float max_velocity    = 1000.0f;

    // Antigravity mode: flip all physics
    bool antigravity_active = false;

    float effective_gravity() const {
        return antigravity_active ? -gravity : gravity;
    }

    float effective_bounce() const {
        return antigravity_active ? (1.0f - default_bounce) : default_bounce;
    }

    float effective_friction() const {
        return antigravity_active ? (1.0f - default_friction) : default_friction;
    }
};

// ─── AABB Collider ──────────────────────────────────────────────────────────

struct AABB {
    Vec2 min;
    Vec2 max;

    AABB() = default;
    AABB(Vec2 mn, Vec2 mx) : min(mn), max(mx) {}
    AABB(float x, float y, float w, float h)
        : min(x, y), max(x + w, y + h) {}

    float width() const  { return max.x - min.x; }
    float height() const { return max.y - min.y; }

    Vec2 center() const {
        return Vec2((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
    }

    bool contains(Vec2 point) const {
        return point.x >= min.x && point.x <= max.x &&
               point.y >= min.y && point.y <= max.y;
    }

    bool intersects(const AABB& other) const {
        return !(max.x < other.min.x || min.x > other.max.x ||
                 max.y < other.min.y || min.y > other.max.y);
    }

    // Compute overlap
    AABB overlap(const AABB& other) const {
        return AABB(
            Vec2(std::max(min.x, other.min.x), std::max(min.y, other.min.y)),
            Vec2(std::min(max.x, other.max.x), std::min(max.y, other.max.y))
        );
    }
};

// ─── Collision Result ───────────────────────────────────────────────────────

struct CollisionResult {
    bool collided = false;
    uint64_t entity_a = 0;
    uint64_t entity_b = 0;
    Vec2 normal;           // collision normal
    float penetration = 0; // penetration depth
};

// ─── Rigid Body ─────────────────────────────────────────────────────────────

struct RigidBody {
    uint64_t entity_id = 0;

    Vec2 position;
    Vec2 velocity;
    Vec2 acceleration;
    Vec2 force_accumulator;

    float mass      = 1.0f;
    float inv_mass  = 1.0f;   // 1/mass, 0 for static objects
    float bounce    = 0.5f;
    float friction  = 0.3f;
    bool  is_static = false;

    AABB collider;

    RigidBody() = default;

    void set_mass(float m) {
        mass = m;
        inv_mass = (m > 0.0f && !is_static) ? (1.0f / m) : 0.0f;
    }

    void set_static(bool s) {
        is_static = s;
        if (s) inv_mass = 0.0f;
        else if (mass > 0.0f) inv_mass = 1.0f / mass;
    }

    void apply_force(Vec2 f) {
        force_accumulator.x += f.x;
        force_accumulator.y += f.y;
    }

    void apply_impulse(Vec2 impulse) {
        velocity.x += impulse.x * inv_mass;
        velocity.y += impulse.y * inv_mass;
    }

    void clear_forces() {
        force_accumulator.x = 0.0f;
        force_accumulator.y = 0.0f;
    }

    // Sync collider to position
    void sync_collider(float half_w, float half_h) {
        collider.min = Vec2(position.x - half_w, position.y - half_h);
        collider.max = Vec2(position.x + half_w, position.y + half_h);
    }
};

// ─── Physics Zone ───────────────────────────────────────────────────────────

struct PhysicsZone {
    std::string name;
    PhysicsConstants constants;
    AABB bounds;
    bool antigravity = false;
};

// ─── Collision Callback ─────────────────────────────────────────────────────

using CollisionCallback = std::function<void(const CollisionResult&)>;

// ─── Physics World ──────────────────────────────────────────────────────────

class PhysicsWorld {
public:
    PhysicsWorld();
    ~PhysicsWorld();

    // ── Body Management ──
    uint64_t add_body(const RigidBody& body);
    void remove_body(uint64_t entity_id);
    RigidBody* get_body(uint64_t entity_id);
    const RigidBody* get_body(uint64_t entity_id) const;

    // ── Zone Management ──
    void add_zone(const PhysicsZone& zone);
    void remove_zone(const std::string& name);

    // ── Simulation ──
    void step(float dt);

    // ── Antigravity Mode ──
    void set_antigravity(bool active);
    bool is_antigravity() const;

    // ── Global Constants ──
    PhysicsConstants& constants();
    const PhysicsConstants& constants() const;

    // ── Collision Detection ──
    std::vector<CollisionResult> detect_collisions() const;
    void set_collision_callback(CollisionCallback cb);

    // ── Stats ──
    size_t body_count() const;
    size_t zone_count() const;

private:
    PhysicsConstants global_constants_;
    std::unordered_map<uint64_t, RigidBody> bodies_;
    std::vector<PhysicsZone> zones_;
    CollisionCallback collision_callback_;

    void integrate(RigidBody& body, float dt, const PhysicsConstants& constants);
    void resolve_collision(RigidBody& a, RigidBody& b, const CollisionResult& result);
    PhysicsConstants get_constants_for_body(const RigidBody& body) const;
};

} // namespace zpp
