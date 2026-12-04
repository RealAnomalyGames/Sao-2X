#pragma once

#include "sao/rendering/mesh.hpp"
#include "sao/rendering/sprite.hpp"
#include "sao/scene/component.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace sao {

// ------------------------------------------------------------
// Shared transform animation
// ------------------------------------------------------------

struct AnimationKeyframe {
    float time = 0.0f;
    Vector3 position{};
    Vector3 rotation{};
    Vector3 scale{1.0f, 1.0f, 1.0f};
};

struct AnimationClip {
    std::string name;
    float duration = 0.0f;
    bool loop = true;
    std::vector<AnimationKeyframe> keyframes;
};

class AnimationPlayer : public Component {
public:
    void add_clip(const AnimationClip& clip);

    bool play(const std::string& name, float transition_seconds = 0.0f);
    void pause() noexcept;
    void resume() noexcept;
    void stop() noexcept;

    bool is_playing() const noexcept;
    bool is_paused() const noexcept;

    float current_time() const noexcept;
    const std::string& current_clip() const noexcept;

protected:
    void on_update(float delta_time) override;

private:
    AnimationKeyframe sample(const AnimationClip& clip, float time) const;
    void apply_pose(const AnimationKeyframe& pose);

    std::vector<AnimationClip> clips_;

    int current_clip_index_ = -1;
    float time_ = 0.0f;

    bool playing_ = false;
    bool paused_ = false;

    float transition_duration_ = 0.0f;
    float transition_time_ = 0.0f;

    AnimationKeyframe transition_start_{};
};

// ------------------------------------------------------------
// 2D sprite animation
// ------------------------------------------------------------

struct SpriteAnimationFrame {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    float duration = 0.1f;
};

struct SpriteAnimationClip {
    std::string name;
    bool loop = true;
    std::vector<SpriteAnimationFrame> frames;
};

class SpriteAnimator : public Component {
public:
    Sprite& sprite() noexcept;
    const Sprite& sprite() const noexcept;

    void add_clip(const SpriteAnimationClip& clip);

    bool play(const std::string& name);
    void pause() noexcept;
    void resume() noexcept;
    void stop() noexcept;

    bool is_playing() const noexcept;
    std::size_t current_frame() const noexcept;
    const std::string& current_clip() const noexcept;

protected:
    void on_update(float delta_time) override;

private:
    void apply_frame();

    Sprite sprite_;
    std::vector<SpriteAnimationClip> clips_;

    int current_clip_index_ = -1;
    std::size_t frame_index_ = 0;
    float frame_time_ = 0.0f;

    bool playing_ = false;
    bool paused_ = false;
};

// ------------------------------------------------------------
// 3D skeletal animation
// ------------------------------------------------------------

struct SkeletonBone {
    std::string name;
    int parent_index = -1;

    Transform3D bind_transform;
    Matrix4 inverse_bind_pose = Matrix4::identity();
};

struct VertexBoneWeights {
    std::array<int, 4> bone_indices{{0, 0, 0, 0}};
    std::array<float, 4> weights{{0.0f, 0.0f, 0.0f, 0.0f}};
};

struct BoneKeyframe {
    float time = 0.0f;
    Vector3 position{};
    Vector3 rotation{};
    Vector3 scale{1.0f, 1.0f, 1.0f};
};

struct BoneAnimationTrack {
    std::size_t bone_index = 0;
    std::vector<BoneKeyframe> keyframes;
};

struct SkeletalAnimationClip {
    std::string name;
    float duration = 0.0f;
    bool loop = true;
    std::vector<BoneAnimationTrack> tracks;
};

class SkinnedMesh {
public:
    Mesh base_mesh;
    Mesh animated_mesh;

    std::vector<SkeletonBone> bones;
    std::vector<VertexBoneWeights> vertex_weights;

    bool valid() const noexcept;

    void reset();
    bool evaluate(const SkeletalAnimationClip& clip, float time);

private:
    BoneKeyframe sample(
        const BoneAnimationTrack& track,
        float time
    ) const;
};

class SkeletalAnimationPlayer : public Component {
public:
    SkinnedMesh& skinned_mesh() noexcept;
    const SkinnedMesh& skinned_mesh() const noexcept;

    void add_clip(const SkeletalAnimationClip& clip);

    bool play(const std::string& name);
    void pause() noexcept;
    void resume() noexcept;
    void stop() noexcept;

    bool is_playing() const noexcept;
    float current_time() const noexcept;
    const std::string& current_clip() const noexcept;

protected:
    void on_update(float delta_time) override;

private:
    SkinnedMesh mesh_;
    std::vector<SkeletalAnimationClip> clips_;

    int current_clip_index_ = -1;
    float time_ = 0.0f;

    bool playing_ = false;
    bool paused_ = false;
};

}
