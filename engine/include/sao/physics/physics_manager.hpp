#pragma once

#include "sao/physics/physics_types.hpp"

#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace sao {

class Scene;
class PhysicsBody;

class PhysicsManager {
public:
    PhysicsManager() = default;
    ~PhysicsManager() = default;

    PhysicsManager(const PhysicsManager&) = delete;
    PhysicsManager& operator=(const PhysicsManager&) = delete;

    void update(Scene* scene, float delta_time);

    void set_gravity(const Vector3& gravity) noexcept;
    const Vector3& gravity() const noexcept;

    void set_fixed_timestep(float timestep) noexcept;
    float fixed_timestep() const noexcept;

    void set_max_substeps(unsigned int steps) noexcept;
    unsigned int max_substeps() const noexcept;

    bool raycast(
        const Vector3& origin,
        const Vector3& direction,
        float max_distance,
        RaycastHit& hit
    ) const;

    std::vector<GameObject*> overlap_sphere(
        const Vector3& center,
        float radius,
        const Scene& scene
    ) const;

    void clear() noexcept;

private:
    struct ContactRecord {
        std::uint64_t id_a = 0;
        std::uint64_t id_b = 0;
        Vector3 point{};
        Vector3 normal{};
        float penetration = 0.0f;
    };

    void simulate(Scene& scene, float delta_time);

    Vector3 gravity_{0.0f, -9.81f, 0.0f};

    float fixed_timestep_ = 1.0f / 60.0f;
    float accumulator_ = 0.0f;

    unsigned int max_substeps_ = 8;

    std::map<std::pair<std::uint64_t, std::uint64_t>, ContactRecord>
        previous_contacts_;
};

}
