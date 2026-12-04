#pragma once

#include "sao/physics/physics_types.hpp"
#include "sao/scene/component.hpp"

#include <algorithm>

namespace sao {

class PhysicsManager;

class PhysicsBody : public Component {
public:
    explicit PhysicsBody(
        BodyType type = BodyType::Dynamic,
        CollisionShape shape = CollisionShape::box({0.5f, 0.5f, 0.5f})
    );

    BodyType body_type() const noexcept;
    void set_body_type(BodyType type) noexcept;

    const CollisionShape& shape() const noexcept;
    void set_shape(const CollisionShape& shape) noexcept;

    const Vector3& velocity() const noexcept;
    void set_velocity(const Vector3& velocity) noexcept;

    float mass() const noexcept;
    void set_mass(float mass) noexcept;

    float gravity_scale() const noexcept;
    void set_gravity_scale(float scale) noexcept;

    float friction() const noexcept;
    void set_friction(float friction) noexcept;

    float restitution() const noexcept;
    void set_restitution(float restitution) noexcept;

    bool collision_enabled() const noexcept;
    void set_collision_enabled(bool enabled) noexcept;

    void apply_force(const Vector3& force) noexcept;
    void apply_impulse(const Vector3& impulse) noexcept;

protected:
    virtual void on_collision_enter(const CollisionEvent& event) {
        (void)event;
    }

    virtual void on_collision_exit(const CollisionEvent& event) {
        (void)event;
    }

private:
    friend class PhysicsManager;

    void notify_collision_enter(const CollisionEvent& event);
    void notify_collision_exit(const CollisionEvent& event);

    BodyType type_;
    CollisionShape shape_;

    Vector3 velocity_{};
    Vector3 accumulated_force_{};

    float mass_ = 1.0f;
    float gravity_scale_ = 1.0f;
    float friction_ = 0.5f;
    float restitution_ = 0.1f;

    bool collision_enabled_ = true;
};

}
