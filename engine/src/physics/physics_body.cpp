#include "sao/physics/physics_body.hpp"

namespace sao {

PhysicsBody::PhysicsBody(BodyType type, CollisionShape shape)
    : type_(type), shape_(shape) {}

BodyType PhysicsBody::body_type() const noexcept {
    return type_;
}

void PhysicsBody::set_body_type(BodyType type) noexcept {
    type_ = type;
}

const CollisionShape& PhysicsBody::shape() const noexcept {
    return shape_;
}

void PhysicsBody::set_shape(const CollisionShape& shape) noexcept {
    shape_ = shape;
}

const Vector3& PhysicsBody::velocity() const noexcept {
    return velocity_;
}

void PhysicsBody::set_velocity(const Vector3& velocity) noexcept {
    velocity_ = velocity;
}

float PhysicsBody::mass() const noexcept {
    return mass_;
}

void PhysicsBody::set_mass(float mass) noexcept {
    mass_ = mass > 0.0001f ? mass : 0.0001f;
}

float PhysicsBody::gravity_scale() const noexcept {
    return gravity_scale_;
}

void PhysicsBody::set_gravity_scale(float scale) noexcept {
    gravity_scale_ = scale;
}

float PhysicsBody::friction() const noexcept {
    return friction_;
}

void PhysicsBody::set_friction(float friction) noexcept {
    friction_ = friction < 0.0f ? 0.0f : friction;
}

float PhysicsBody::restitution() const noexcept {
    return restitution_;
}

void PhysicsBody::set_restitution(float restitution) noexcept {
    restitution_ = std::clamp(restitution, 0.0f, 1.0f);
}

bool PhysicsBody::collision_enabled() const noexcept {
    return collision_enabled_;
}

void PhysicsBody::set_collision_enabled(bool enabled) noexcept {
    collision_enabled_ = enabled;
}

void PhysicsBody::apply_force(const Vector3& force) noexcept {
    if (type_ == BodyType::Dynamic) {
        accumulated_force_ += force;
    }
}

void PhysicsBody::apply_impulse(const Vector3& impulse) noexcept {
    if (type_ == BodyType::Dynamic) {
        velocity_ += impulse / mass_;
    }
}

void PhysicsBody::notify_collision_enter(const CollisionEvent& event) {
    on_collision_enter(event);
}

void PhysicsBody::notify_collision_exit(const CollisionEvent& event) {
    on_collision_exit(event);
}

}
