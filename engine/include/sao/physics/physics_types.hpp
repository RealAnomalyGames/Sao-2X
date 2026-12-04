#pragma once

#include "sao/rendering/math3d.hpp"

#include <cstdint>

namespace sao {

enum class BodyType {
    Static,
    Dynamic,
    Kinematic
};

enum class CollisionShapeType {
    Box,
    Sphere,
    Capsule
};

struct CollisionShape {
    CollisionShapeType type = CollisionShapeType::Box;

    Vector3 half_extents{0.5f, 0.5f, 0.5f};
    float radius = 0.5f;
    float height = 1.0f;

    static CollisionShape box(const Vector3& half_extents) {
        CollisionShape result;
        result.type = CollisionShapeType::Box;
        result.half_extents = half_extents;
        return result;
    }

    static CollisionShape sphere(float radius) {
        CollisionShape result;
        result.type = CollisionShapeType::Sphere;
        result.radius = radius;
        return result;
    }

    static CollisionShape capsule(float radius, float height) {
        CollisionShape result;
        result.type = CollisionShapeType::Capsule;
        result.radius = radius;
        result.height = height;
        return result;
    }
};

struct CollisionEvent {
    const class GameObject* other = nullptr;
    Vector3 point{};
    Vector3 normal{};
    float penetration = 0.0f;
};

struct RaycastHit {
    class GameObject* object = nullptr;
    Vector3 point{};
    Vector3 normal{};
    float distance = 0.0f;
};

}
