#include "physics.hpp"
#include <algorithm>
#include <cmath>

namespace zpp {

PhysicsWorld::PhysicsWorld() = default;
PhysicsWorld::~PhysicsWorld() = default;

// ─── Body Management ────────────────────────────────────────────────────────

uint64_t PhysicsWorld::add_body(const RigidBody& body) {
    bodies_[body.entity_id] = body;
    return body.entity_id;
}

void PhysicsWorld::remove_body(uint64_t entity_id) {
    bodies_.erase(entity_id);
}

RigidBody* PhysicsWorld::get_body(uint64_t entity_id) {
    auto it = bodies_.find(entity_id);
    return it != bodies_.end() ? &it->second : nullptr;
}

const RigidBody* PhysicsWorld::get_body(uint64_t entity_id) const {
    auto it = bodies_.find(entity_id);
    return it != bodies_.end() ? &it->second : nullptr;
}

// ─── Zone Management ────────────────────────────────────────────────────────

void PhysicsWorld::add_zone(const PhysicsZone& zone) {
    zones_.push_back(zone);
}

void PhysicsWorld::remove_zone(const std::string& name) {
    auto it = std::remove_if(zones_.begin(), zones_.end(),
        [&name](const PhysicsZone& z) { return z.name == name; });
    zones_.erase(it, zones_.end());
}

// ─── Antigravity ────────────────────────────────────────────────────────────

void PhysicsWorld::set_antigravity(bool active) {
    global_constants_.antigravity_active = active;
}

bool PhysicsWorld::is_antigravity() const {
    return global_constants_.antigravity_active;
}

PhysicsConstants& PhysicsWorld::constants() {
    return global_constants_;
}

const PhysicsConstants& PhysicsWorld::constants() const {
    return global_constants_;
}

// ─── Get zone-specific or global constants for a body ───────────────────────

PhysicsConstants PhysicsWorld::get_constants_for_body(const RigidBody& body) const {
    // Check if the body is inside any physics zone
    for (const auto& zone : zones_) {
        if (zone.bounds.contains(body.position)) {
            PhysicsConstants zc = zone.constants;
            if (zone.antigravity) {
                zc.antigravity_active = true;
            }
            return zc;
        }
    }
    return global_constants_;
}

// ─── Integration ────────────────────────────────────────────────────────────

void PhysicsWorld::integrate(RigidBody& body, float dt, const PhysicsConstants& constants) {
    if (body.is_static) return;

    float gravity = constants.effective_gravity();

    // Apply gravity as force: F = m * g
    body.apply_force(Vec2(0.0f, gravity * body.mass));

    // Compute acceleration from accumulated forces: a = F / m
    body.acceleration.x = body.force_accumulator.x * body.inv_mass;
    body.acceleration.y = body.force_accumulator.y * body.inv_mass;

    // Semi-implicit Euler integration
    body.velocity.x += body.acceleration.x * dt;
    body.velocity.y += body.acceleration.y * dt;

    // Apply friction (simple damping)
    float friction = constants.effective_friction();
    body.velocity.x *= (1.0f - friction * dt);
    body.velocity.y *= (1.0f - friction * dt);

    // Apply air resistance
    body.velocity.x *= (1.0f - constants.air_resistance * dt);
    body.velocity.y *= (1.0f - constants.air_resistance * dt);

    // Clamp velocity
    float speed = std::sqrt(body.velocity.x * body.velocity.x +
                            body.velocity.y * body.velocity.y);
    if (speed > constants.max_velocity) {
        float scale = constants.max_velocity / speed;
        body.velocity.x *= scale;
        body.velocity.y *= scale;
    }

    // Update position
    body.position.x += body.velocity.x * dt;
    body.position.y += body.velocity.y * dt;

    // Clear forces for next frame
    body.clear_forces();
}

// ─── Collision Detection ────────────────────────────────────────────────────

std::vector<CollisionResult> PhysicsWorld::detect_collisions() const {
    std::vector<CollisionResult> results;
    std::vector<uint64_t> ids;
    ids.reserve(bodies_.size());

    for (const auto& [id, _] : bodies_) {
        ids.push_back(id);
    }

    // Brute-force O(n²) — fine for a language runtime, not a production engine
    for (size_t i = 0; i < ids.size(); i++) {
        for (size_t j = i + 1; j < ids.size(); j++) {
            const auto& a = bodies_.at(ids[i]);
            const auto& b = bodies_.at(ids[j]);

            if (a.collider.intersects(b.collider)) {
                CollisionResult result;
                result.collided = true;
                result.entity_a = ids[i];
                result.entity_b = ids[j];

                // Compute collision normal (simplified: from A center to B center)
                Vec2 ca = a.collider.center();
                Vec2 cb = b.collider.center();
                float dx = cb.x - ca.x;
                float dy = cb.y - ca.y;
                float dist = std::sqrt(dx * dx + dy * dy);
                if (dist > 0.0001f) {
                    result.normal = Vec2(dx / dist, dy / dist);
                } else {
                    result.normal = Vec2(0.0f, 1.0f); // default up
                }

                // Penetration depth
                AABB overlap_box = a.collider.overlap(b.collider);
                result.penetration = std::min(overlap_box.width(), overlap_box.height());

                results.push_back(result);
            }
        }
    }

    return results;
}

// ─── Collision Resolution ───────────────────────────────────────────────────

void PhysicsWorld::resolve_collision(RigidBody& a, RigidBody& b, const CollisionResult& result) {
    if (a.is_static && b.is_static) return;

    float total_inv_mass = a.inv_mass + b.inv_mass;
    if (total_inv_mass <= 0.0f) return;

    // Separate bodies
    float correction = result.penetration / total_inv_mass;
    a.position.x -= result.normal.x * correction * a.inv_mass;
    a.position.y -= result.normal.y * correction * a.inv_mass;
    b.position.x += result.normal.x * correction * b.inv_mass;
    b.position.y += result.normal.y * correction * b.inv_mass;

    // Relative velocity along collision normal
    float rel_vel_x = b.velocity.x - a.velocity.x;
    float rel_vel_y = b.velocity.y - a.velocity.y;
    float rel_vel_normal = rel_vel_x * result.normal.x + rel_vel_y * result.normal.y;

    // Don't resolve if objects are separating
    if (rel_vel_normal > 0.0f) return;

    // Coefficient of restitution (average of bounces)
    float restitution = (a.bounce + b.bounce) * 0.5f;

    // Impulse magnitude
    float impulse_mag = -(1.0f + restitution) * rel_vel_normal / total_inv_mass;

    // Apply impulse
    Vec2 impulse(result.normal.x * impulse_mag, result.normal.y * impulse_mag);
    a.apply_impulse(Vec2(-impulse.x, -impulse.y));
    b.apply_impulse(impulse);
}

// ─── Simulation Step ────────────────────────────────────────────────────────

void PhysicsWorld::step(float dt) {
    // 1. Integrate all bodies
    for (auto& [id, body] : bodies_) {
        PhysicsConstants constants = get_constants_for_body(body);
        integrate(body, dt, constants);

        // Sync collider with new position (assuming 1x1 default size)
        float half_w = body.collider.width() * 0.5f;
        float half_h = body.collider.height() * 0.5f;
        if (half_w < 0.01f) half_w = 0.5f;
        if (half_h < 0.01f) half_h = 0.5f;
        body.sync_collider(half_w, half_h);
    }

    // 2. Detect and resolve collisions
    auto collisions = detect_collisions();
    for (const auto& collision : collisions) {
        auto* a = get_body(collision.entity_a);
        auto* b = get_body(collision.entity_b);
        if (a && b) {
            resolve_collision(*a, *b, collision);
        }

        if (collision_callback_) {
            collision_callback_(collision);
        }
    }
}

void PhysicsWorld::set_collision_callback(CollisionCallback cb) {
    collision_callback_ = std::move(cb);
}

size_t PhysicsWorld::body_count() const {
    return bodies_.size();
}

size_t PhysicsWorld::zone_count() const {
    return zones_.size();
}

} // namespace zpp
