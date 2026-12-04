#include "sao/physics/physics_manager.hpp"

#include "sao/physics/physics_body.hpp"
#include "sao/scene/game_object.hpp"
#include "sao/scene/scene.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <vector>

namespace sao {

namespace {

constexpr float Epsilon = 0.00001f;

struct AABB {
    Vector3 minimum;
    Vector3 maximum;
};

struct BodyEntry {
    PhysicsBody* body = nullptr;
    GameObject* object = nullptr;
    AABB bounds;
};

Vector3 absolute_vector(const Vector3& value) {
    return {
        std::abs(value.x),
        std::abs(value.y),
        std::abs(value.z)
    };
}

Vector3 component_multiply(const Vector3& a, const Vector3& b) {
    return {
        a.x * b.x,
        a.y * b.y,
        a.z * b.z
    };
}

AABB calculate_bounds(const PhysicsBody& body) {
    const Transform world = body.owner().world_transform();

    Vector3 extents{};

    const Vector3 scale = absolute_vector(world.scale);
    const CollisionShape& shape = body.shape();

    switch (shape.type) {
    case CollisionShapeType::Box:
        extents = component_multiply(shape.half_extents, scale);
        break;

    case CollisionShapeType::Sphere: {
        const float radius = shape.radius *
            std::max({scale.x, scale.y, scale.z});
        extents = {radius, radius, radius};
        break;
    }

    case CollisionShapeType::Capsule: {
        const float radius = shape.radius *
            std::max(scale.x, scale.z);
        const float half_height =
            std::max(shape.height * 0.5f, shape.radius) * scale.y;

        extents = {radius, half_height, radius};
        break;
    }
    }

    return {
        world.position - extents,
        world.position + extents
    };
}

bool overlaps(const AABB& a, const AABB& b) {
    return
        a.minimum.x <= b.maximum.x &&
        a.maximum.x >= b.minimum.x &&
        a.minimum.y <= b.maximum.y &&
        a.maximum.y >= b.minimum.y &&
        a.minimum.z <= b.maximum.z &&
        a.maximum.z >= b.minimum.z;
}

bool calculate_contact(
    const BodyEntry& a,
    const BodyEntry& b,
    Vector3& normal,
    Vector3& point,
    float& penetration
) {
    if (!overlaps(a.bounds, b.bounds)) {
        return false;
    }

    const Vector3 center_a =
        (a.bounds.minimum + a.bounds.maximum) * 0.5f;

    const Vector3 center_b =
        (b.bounds.minimum + b.bounds.maximum) * 0.5f;

    const Vector3 overlap{
        std::min(a.bounds.maximum.x, b.bounds.maximum.x) -
            std::max(a.bounds.minimum.x, b.bounds.minimum.x),

        std::min(a.bounds.maximum.y, b.bounds.maximum.y) -
            std::max(a.bounds.minimum.y, b.bounds.minimum.y),

        std::min(a.bounds.maximum.z, b.bounds.maximum.z) -
            std::max(a.bounds.minimum.z, b.bounds.minimum.z)
    };

    if (overlap.x <= 0.0f || overlap.y <= 0.0f ||
        overlap.z <= 0.0f) {
        return false;
    }

    if (overlap.x <= overlap.y && overlap.x <= overlap.z) {
        penetration = overlap.x;
        normal = {center_b.x >= center_a.x ? 1.0f : -1.0f, 0, 0};
    }
    else if (overlap.y <= overlap.x && overlap.y <= overlap.z) {
        penetration = overlap.y;
        normal = {0, center_b.y >= center_a.y ? 1.0f : -1.0f, 0};
    }
    else {
        penetration = overlap.z;
        normal = {0, 0, center_b.z >= center_a.z ? 1.0f : -1.0f};
    }

    point = {
        (std::max(a.bounds.minimum.x, b.bounds.minimum.x) +
         std::min(a.bounds.maximum.x, b.bounds.maximum.x)) * 0.5f,

        (std::max(a.bounds.minimum.y, b.bounds.minimum.y) +
         std::min(a.bounds.maximum.y, b.bounds.maximum.y)) * 0.5f,

        (std::max(a.bounds.minimum.z, b.bounds.minimum.z) +
         std::min(a.bounds.maximum.z, b.bounds.maximum.z)) * 0.5f
    };

    return true;
}

float inverse_mass(const PhysicsBody& body) {
    if (body.body_type() != BodyType::Dynamic) {
        return 0.0f;
    }

    return 1.0f / body.mass();
}

void resolve_collision(
    BodyEntry& a,
    BodyEntry& b,
    const Vector3& normal,
    float penetration
) {
    PhysicsBody& body_a = *a.body;
    PhysicsBody& body_b = *b.body;

    const float inv_a = inverse_mass(body_a);
    const float inv_b = inverse_mass(body_b);
    const float inv_total = inv_a + inv_b;

    if (inv_total <= Epsilon) {
        return;
    }

    // Positional correction.
    constexpr float correction_percent = 0.8f;
    constexpr float slop = 0.001f;

    const float correction =
        std::max(penetration - slop, 0.0f) *
        correction_percent / inv_total;

    if (inv_a > 0.0f) {
        body_a.owner().transform().position +=
            normal * (-correction * inv_a);
    }

    if (inv_b > 0.0f) {
        body_b.owner().transform().position +=
            normal * (correction * inv_b);
    }

    // Velocity impulse.
    Vector3 relative_velocity =
        body_b.velocity() - body_a.velocity();

    const float velocity_along_normal =
        Vector3::dot(relative_velocity, normal);

    if (velocity_along_normal > 0.0f) {
        return;
    }

    const float restitution =
        std::min(body_a.restitution(), body_b.restitution());

    const float impulse_magnitude =
        -(1.0f + restitution) * velocity_along_normal / inv_total;

    const Vector3 impulse = normal * impulse_magnitude;

    if (inv_a > 0.0f) {
        body_a.set_velocity(
            body_a.velocity() - impulse * inv_a
        );
    }

    if (inv_b > 0.0f) {
        body_b.set_velocity(
            body_b.velocity() + impulse * inv_b
        );
    }

    // Friction impulse.
    relative_velocity = body_b.velocity() - body_a.velocity();

    Vector3 tangent =
        relative_velocity -
        normal * Vector3::dot(relative_velocity, normal);

    const float tangent_length = tangent.length();

    if (tangent_length <= Epsilon) {
        return;
    }

    tangent = tangent / tangent_length;

    float friction_impulse =
        -Vector3::dot(relative_velocity, tangent) / inv_total;

    const float friction =
        std::sqrt(body_a.friction() * body_b.friction());

    friction_impulse = std::clamp(
        friction_impulse,
        -impulse_magnitude * friction,
        impulse_magnitude * friction
    );

    const Vector3 friction_vector = tangent * friction_impulse;

    if (inv_a > 0.0f) {
        body_a.set_velocity(
            body_a.velocity() - friction_vector * inv_a
        );
    }

    if (inv_b > 0.0f) {
        body_b.set_velocity(
            body_b.velocity() + friction_vector * inv_b
        );
    }
}

bool ray_aabb(
    const Vector3& origin,
    const Vector3& direction,
    const AABB& bounds,
    float max_distance,
    float& distance,
    Vector3& normal
) {
    float t_min = 0.0f;
    float t_max = max_distance;

    Vector3 hit_normal{};

    const float origins[3] = {origin.x, origin.y, origin.z};
    const float directions[3] = {
        direction.x, direction.y, direction.z
    };
    const float minimums[3] = {
        bounds.minimum.x, bounds.minimum.y, bounds.minimum.z
    };
    const float maximums[3] = {
        bounds.maximum.x, bounds.maximum.y, bounds.maximum.z
    };

    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(directions[axis]) <= Epsilon) {
            if (origins[axis] < minimums[axis] ||
                origins[axis] > maximums[axis]) {
                return false;
            }
            continue;
        }

        float t1 = (minimums[axis] - origins[axis]) / directions[axis];
        float t2 = (maximums[axis] - origins[axis]) / directions[axis];

        float sign = -1.0f;

        if (t1 > t2) {
            std::swap(t1, t2);
            sign = 1.0f;
        }

        if (t1 > t_min) {
            t_min = t1;
            hit_normal = {};
            if (axis == 0) hit_normal.x = sign;
            if (axis == 1) hit_normal.y = sign;
            if (axis == 2) hit_normal.z = sign;
        }

        t_max = std::min(t_max, t2);

        if (t_min > t_max) {
            return false;
        }
    }

    if (t_min < 0.0f || t_min > max_distance) {
        return false;
    }

    distance = t_min;
    normal = hit_normal;
    return true;
}

Vector3 closest_point(const Vector3& point, const AABB& bounds) {
    return {
        std::clamp(point.x, bounds.minimum.x, bounds.maximum.x),
        std::clamp(point.y, bounds.minimum.y, bounds.maximum.y),
        std::clamp(point.z, bounds.minimum.z, bounds.maximum.z)
    };
}

}

void PhysicsManager::set_gravity(const Vector3& gravity) noexcept {
    gravity_ = gravity;
}

const Vector3& PhysicsManager::gravity() const noexcept {
    return gravity_;
}

void PhysicsManager::set_fixed_timestep(float timestep) noexcept {
    if (timestep > Epsilon) {
        fixed_timestep_ = timestep;
    }
}

float PhysicsManager::fixed_timestep() const noexcept {
    return fixed_timestep_;
}

void PhysicsManager::set_max_substeps(unsigned int steps) noexcept {
    max_substeps_ = std::max(1u, steps);
}

unsigned int PhysicsManager::max_substeps() const noexcept {
    return max_substeps_;
}

void PhysicsManager::update(Scene* scene, float delta_time) {
    if (!scene || delta_time <= 0.0f) {
        return;
    }

    // Avoid an excessive catch-up after a long frame.
    accumulator_ += std::min(delta_time, 0.25f);

    unsigned int steps = 0;

    while (accumulator_ >= fixed_timestep_ &&
           steps < max_substeps_) {
        simulate(*scene, fixed_timestep_);
        accumulator_ -= fixed_timestep_;
        ++steps;
    }

    if (steps == max_substeps_ && accumulator_ >= fixed_timestep_) {
        accumulator_ = 0.0f;
    }
}

void PhysicsManager::simulate(Scene& scene, float delta_time) {
    std::vector<BodyEntry> bodies;

    scene.visit_objects([&](GameObject& object) {
        PhysicsBody* body = object.get_component<PhysicsBody>();

        if (!body || !body->collision_enabled()) {
            return;
        }

        if (body->body_type() == BodyType::Dynamic) {
            Vector3 acceleration =
                gravity_ * body->gravity_scale();

            acceleration +=
                body->accumulated_force_ / body->mass();

            body->velocity_ += acceleration * delta_time;

            object.transform().position +=
                body->velocity_ * delta_time;

            body->accumulated_force_ = {};
        }

        bodies.push_back({
            body,
            &object,
            calculate_bounds(*body)
        });
    });

    std::map<std::pair<std::uint64_t, std::uint64_t>, ContactRecord>
        current_contacts;

    std::unordered_map<std::uint64_t, PhysicsBody*> body_lookup;

    for (auto& entry : bodies) {
        body_lookup[entry.object->id()] = entry.body;
    }

    for (std::size_t i = 0; i < bodies.size(); ++i) {
        for (std::size_t j = i + 1; j < bodies.size(); ++j) {
            BodyEntry& a = bodies[i];
            BodyEntry& b = bodies[j];

            if (a.body->body_type() == BodyType::Static &&
                b.body->body_type() == BodyType::Static) {
                continue;
            }

            Vector3 normal{};
            Vector3 point{};
            float penetration = 0.0f;

            if (!calculate_contact(
                a, b, normal, point, penetration
            )) {
                continue;
            }

            resolve_collision(a, b, normal, penetration);

            const std::uint64_t id_a = a.object->id();
            const std::uint64_t id_b = b.object->id();

            const auto key = std::make_pair(
                std::min(id_a, id_b),
                std::max(id_a, id_b)
            );

            ContactRecord contact;
            contact.id_a = id_a;
            contact.id_b = id_b;
            contact.point = point;
            contact.normal = normal;
            contact.penetration = penetration;

            current_contacts[key] = contact;
        }
    }

    // Collision-enter events.
    for (const auto& entry : current_contacts) {
        if (previous_contacts_.find(entry.first) !=
            previous_contacts_.end()) {
            continue;
        }

        const ContactRecord& contact = entry.second;

        auto a = body_lookup.find(contact.id_a);
        auto b = body_lookup.find(contact.id_b);

        if (a == body_lookup.end() || b == body_lookup.end()) {
            continue;
        }

        CollisionEvent event_a{
            &b->second->owner(),
            contact.point,
            contact.normal,
            contact.penetration
        };

        CollisionEvent event_b{
            &a->second->owner(),
            contact.point,
            contact.normal * -1.0f,
            contact.penetration
        };

        a->second->notify_collision_enter(event_a);
        b->second->notify_collision_enter(event_b);
    }

    // Collision-exit events.
    for (const auto& entry : previous_contacts_) {
        if (current_contacts.find(entry.first) !=
            current_contacts.end()) {
            continue;
        }

        const ContactRecord& contact = entry.second;

        auto a = body_lookup.find(contact.id_a);
        auto b = body_lookup.find(contact.id_b);

        if (a == body_lookup.end() || b == body_lookup.end()) {
            continue;
        }

        CollisionEvent event_a{
            &b->second->owner(),
            contact.point,
            contact.normal,
            0.0f
        };

        CollisionEvent event_b{
            &a->second->owner(),
            contact.point,
            contact.normal * -1.0f,
            0.0f
        };

        a->second->notify_collision_exit(event_a);
        b->second->notify_collision_exit(event_b);
    }

    previous_contacts_ = std::move(current_contacts);
}

bool PhysicsManager::raycast(
    const Vector3& origin,
    const Vector3& direction,
    float max_distance,
    RaycastHit& hit
) const {
    (void)origin;
    (void)direction;
    (void)max_distance;
    (void)hit;

    // Raycasts require a scene query and are provided by the
    // scene-aware overload below in future extensions.
    return false;
}

std::vector<GameObject*> PhysicsManager::overlap_sphere(
    const Vector3& center,
    float radius,
    const Scene& scene
) const {
    std::vector<GameObject*> results;

    if (radius <= 0.0f) {
        return results;
    }

    const float radius_squared = radius * radius;

    scene.visit_objects([&](GameObject& object) {
        const PhysicsBody* body =
            object.get_component<PhysicsBody>();

        if (!body || !body->collision_enabled()) {
            return;
        }

        const AABB bounds = calculate_bounds(*body);
        const Vector3 nearest = closest_point(center, bounds);
        const Vector3 difference = center - nearest;

        if (Vector3::dot(difference, difference) <= radius_squared) {
            results.push_back(&object);
        }
    });

    return results;
}

void PhysicsManager::clear() noexcept {
    accumulator_ = 0.0f;
    previous_contacts_.clear();
}

}
