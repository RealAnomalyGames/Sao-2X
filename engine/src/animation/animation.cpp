#include "sao/animation/animation.hpp"
#include "sao/scene/game_object.hpp"

#include <algorithm>
#include <cmath>

namespace sao {

namespace {

Vector3 interpolate(
    const Vector3& a,
    const Vector3& b,
    float amount
) {
    return a + (b - a) * amount;
}

float safe_duration(float duration) {
    return std::max(duration, 0.000001f);
}

float normalized_time(float time, float duration, bool loop) {
    if (duration <= 0.0f) {
        return 0.0f;
    }

    if (loop) {
        time = std::fmod(time, duration);
        if (time < 0.0f) {
            time += duration;
        }
        return time;
    }

    return std::clamp(time, 0.0f, duration);
}

AnimationKeyframe interpolate_pose(
    const AnimationKeyframe& a,
    const AnimationKeyframe& b,
    float amount
) {
    AnimationKeyframe result;

    result.position = interpolate(a.position, b.position, amount);
    result.rotation = interpolate(a.rotation, b.rotation, amount);
    result.scale = interpolate(a.scale, b.scale, amount);

    return result;
}

Matrix4 transform_matrix(
    const Vector3& position,
    const Vector3& rotation,
    const Vector3& scale
) {
    return Matrix4::translation(position) *
           Matrix4::rotation_z(rotation.z) *
           Matrix4::rotation_y(rotation.y) *
           Matrix4::rotation_x(rotation.x) *
           Matrix4::scale(scale);
}

}

// ------------------------------------------------------------
// AnimationPlayer
// ------------------------------------------------------------

void AnimationPlayer::add_clip(const AnimationClip& clip) {
    clips_.push_back(clip);
}

bool AnimationPlayer::play(
    const std::string& name,
    float transition_seconds
) {
    int found = -1;

    for (std::size_t i = 0; i < clips_.size(); ++i) {
        if (clips_[i].name == name) {
            found = static_cast<int>(i);
            break;
        }
    }

    if (found < 0 || clips_[found].keyframes.empty()) {
        return false;
    }

    transition_start_.position = owner().transform().position;
    transition_start_.rotation = owner().transform().rotation;
    transition_start_.scale = owner().transform().scale;

    current_clip_index_ = found;
    time_ = 0.0f;

    transition_duration_ = std::max(0.0f, transition_seconds);
    transition_time_ = 0.0f;

    playing_ = true;
    paused_ = false;

    if (transition_duration_ <= 0.0f) {
        apply_pose(sample(clips_[found], 0.0f));
    }

    return true;
}

void AnimationPlayer::pause() noexcept {
    paused_ = true;
}

void AnimationPlayer::resume() noexcept {
    if (playing_) {
        paused_ = false;
    }
}

void AnimationPlayer::stop() noexcept {
    playing_ = false;
    paused_ = false;
    time_ = 0.0f;
    current_clip_index_ = -1;
    transition_duration_ = 0.0f;
    transition_time_ = 0.0f;
}

bool AnimationPlayer::is_playing() const noexcept {
    return playing_ && !paused_;
}

bool AnimationPlayer::is_paused() const noexcept {
    return paused_;
}

float AnimationPlayer::current_time() const noexcept {
    return time_;
}

const std::string& AnimationPlayer::current_clip() const noexcept {
    static const std::string empty;
    if (current_clip_index_ < 0) {
        return empty;
    }

    return clips_[current_clip_index_].name;
}

AnimationKeyframe AnimationPlayer::sample(
    const AnimationClip& clip,
    float time
) const {
    if (clip.keyframes.empty()) {
        return {};
    }

    time = normalized_time(time, clip.duration, clip.loop);

    const auto& frames = clip.keyframes;

    if (time <= frames.front().time) {
        return frames.front();
    }

    if (time >= frames.back().time) {
        return frames.back();
    }

    for (std::size_t i = 0; i + 1 < frames.size(); ++i) {
        const AnimationKeyframe& a = frames[i];
        const AnimationKeyframe& b = frames[i + 1];

        if (time >= a.time && time <= b.time) {
            const float span = b.time - a.time;
            const float amount = span > 0.0f
                ? (time - a.time) / span
                : 0.0f;

            return interpolate_pose(a, b, amount);
        }
    }

    return frames.back();
}

void AnimationPlayer::apply_pose(const AnimationKeyframe& pose) {
    owner().transform().position = pose.position;
    owner().transform().rotation = pose.rotation;
    owner().transform().scale = pose.scale;
}

void AnimationPlayer::on_update(float delta_time) {
    if (!playing_ || paused_ || current_clip_index_ < 0 ||
        delta_time <= 0.0f) {
        return;
    }

    const AnimationClip& clip = clips_[current_clip_index_];

    time_ += delta_time;

    if (!clip.loop && time_ >= clip.duration) {
        time_ = clip.duration;
        playing_ = false;
    }

    const AnimationKeyframe target = sample(clip, time_);

    if (transition_time_ < transition_duration_) {
        transition_time_ += delta_time;

        const float amount = std::clamp(
            transition_time_ / safe_duration(transition_duration_),
            0.0f,
            1.0f
        );

        apply_pose(interpolate_pose(transition_start_, target, amount));
    } else {
        apply_pose(target);
    }
}

// ------------------------------------------------------------
// SpriteAnimator
// ------------------------------------------------------------

Sprite& SpriteAnimator::sprite() noexcept {
    return sprite_;
}

const Sprite& SpriteAnimator::sprite() const noexcept {
    return sprite_;
}

void SpriteAnimator::add_clip(const SpriteAnimationClip& clip) {
    clips_.push_back(clip);
}

bool SpriteAnimator::play(const std::string& name) {
    int found = -1;

    for (std::size_t i = 0; i < clips_.size(); ++i) {
        if (clips_[i].name == name &&
            !clips_[i].frames.empty()) {
            found = static_cast<int>(i);
            break;
        }
    }

    if (found < 0) {
        return false;
    }

    current_clip_index_ = found;
    frame_index_ = 0;
    frame_time_ = 0.0f;
    playing_ = true;
    paused_ = false;

    apply_frame();
    return true;
}

void SpriteAnimator::pause() noexcept {
    paused_ = true;
}

void SpriteAnimator::resume() noexcept {
    if (playing_) {
        paused_ = false;
    }
}

void SpriteAnimator::stop() noexcept {
    playing_ = false;
    paused_ = false;
    frame_index_ = 0;
    frame_time_ = 0.0f;
}

bool SpriteAnimator::is_playing() const noexcept {
    return playing_ && !paused_;
}

std::size_t SpriteAnimator::current_frame() const noexcept {
    return frame_index_;
}

const std::string& SpriteAnimator::current_clip() const noexcept {
    static const std::string empty;
    if (current_clip_index_ < 0) {
        return empty;
    }

    return clips_[current_clip_index_].name;
}

void SpriteAnimator::apply_frame() {
    if (current_clip_index_ < 0) {
        return;
    }

    const auto& frames = clips_[current_clip_index_].frames;

    if (frames.empty() || frame_index_ >= frames.size()) {
        return;
    }

    const SpriteAnimationFrame& frame = frames[frame_index_];

    sprite_.source_x = frame.x;
    sprite_.source_y = frame.y;
    sprite_.source_width = frame.width;
    sprite_.source_height = frame.height;
}

void SpriteAnimator::on_update(float delta_time) {
    if (!playing_ || paused_ || current_clip_index_ < 0 ||
        delta_time <= 0.0f) {
        return;
    }

    const SpriteAnimationClip& clip = clips_[current_clip_index_];

    if (clip.frames.empty()) {
        playing_ = false;
        return;
    }

    frame_time_ += delta_time;

    while (frame_time_ >= safe_duration(
        clip.frames[frame_index_].duration
    )) {
        frame_time_ -= safe_duration(
            clip.frames[frame_index_].duration
        );

        if (frame_index_ + 1 < clip.frames.size()) {
            ++frame_index_;
        } else if (clip.loop) {
            frame_index_ = 0;
        } else {
            frame_index_ = clip.frames.size() - 1;
            playing_ = false;
            break;
        }

        apply_frame();
    }
}

// ------------------------------------------------------------
// SkinnedMesh
// ------------------------------------------------------------

bool SkinnedMesh::valid() const noexcept {
    if (base_mesh.vertices.empty() || bones.empty()) {
        return false;
    }

    if (vertex_weights.size() != base_mesh.vertices.size()) {
        return false;
    }

    for (const SkeletonBone& bone : bones) {
        if (bone.parent_index >= static_cast<int>(bones.size())) {
            return false;
        }

        if (bone.parent_index < -1) {
            return false;
        }
    }

    return true;
}

void SkinnedMesh::reset() {
    animated_mesh = base_mesh;
}

BoneKeyframe SkinnedMesh::sample(
    const BoneAnimationTrack& track,
    float time
) const {
    if (track.keyframes.empty()) {
        return {};
    }

    if (time <= track.keyframes.front().time) {
        return track.keyframes.front();
    }

    if (time >= track.keyframes.back().time) {
        return track.keyframes.back();
    }

    for (std::size_t i = 0; i + 1 < track.keyframes.size(); ++i) {
        const BoneKeyframe& a = track.keyframes[i];
        const BoneKeyframe& b = track.keyframes[i + 1];

        if (time >= a.time && time <= b.time) {
            const float span = b.time - a.time;
            const float amount = span > 0.0f
                ? (time - a.time) / span
                : 0.0f;

            BoneKeyframe result;
            result.time = time;
            result.position = interpolate(a.position, b.position, amount);
            result.rotation = interpolate(a.rotation, b.rotation, amount);
            result.scale = interpolate(a.scale, b.scale, amount);

            return result;
        }
    }

    return track.keyframes.back();
}

bool SkinnedMesh::evaluate(
    const SkeletalAnimationClip& clip,
    float time
) {
    if (!valid()) {
        return false;
    }

    time = normalized_time(time, clip.duration, clip.loop);

    std::vector<Matrix4> global_matrices(bones.size());
    std::vector<Matrix4> skin_matrices(bones.size());

    std::vector<Transform3D> poses;
    poses.reserve(bones.size());

    for (const SkeletonBone& bone : bones) {
        poses.push_back(bone.bind_transform);
    }

    for (const BoneAnimationTrack& track : clip.tracks) {
        if (track.bone_index >= bones.size() ||
            track.keyframes.empty()) {
            continue;
        }

        const BoneKeyframe key = sample(track, time);

        Transform3D& pose = poses[track.bone_index];
        pose.position = key.position;
        pose.rotation = key.rotation;
        pose.scale = key.scale;
    }

    // Resolve each bone's world matrix. Parent bones must appear
    // before their children in the bones array.
    for (std::size_t i = 0; i < bones.size(); ++i) {
        const Matrix4 local = poses[i].matrix();
        const int parent = bones[i].parent_index;

        if (parent >= 0) {
            if (static_cast<std::size_t>(parent) >= i) {
                return false;
            }

            global_matrices[i] =
                global_matrices[static_cast<std::size_t>(parent)] * local;
        } else {
            global_matrices[i] = local;
        }

        skin_matrices[i] =
            global_matrices[i] * bones[i].inverse_bind_pose;
    }

    animated_mesh = base_mesh;

    for (std::size_t i = 0; i < base_mesh.vertices.size(); ++i) {
        const Vertex3D& source = base_mesh.vertices[i];
        const VertexBoneWeights& weights = vertex_weights[i];

        Vector3 position{};
        Vector3 normal{};
        float total_weight = 0.0f;

        for (std::size_t j = 0; j < 4; ++j) {
            const float weight = weights.weights[j];
            const int bone_index = weights.bone_indices[j];

            if (weight <= 0.0f || bone_index < 0 ||
                static_cast<std::size_t>(bone_index) >= bones.size()) {
                continue;
            }

            const Matrix4& matrix =
                skin_matrices[static_cast<std::size_t>(bone_index)];

            position += matrix.transform_point(source.position) * weight;
            normal += matrix.transform_direction(source.normal) * weight;

            total_weight += weight;
        }

        if (total_weight > 0.000001f) {
            position = position / total_weight;
            normal = normal.normalized();

            animated_mesh.vertices[i].position = position;
            animated_mesh.vertices[i].normal = normal;
        }
    }

    return true;
}

// ------------------------------------------------------------
// SkeletalAnimationPlayer
// ------------------------------------------------------------

SkinnedMesh& SkeletalAnimationPlayer::skinned_mesh() noexcept {
    return mesh_;
}

const SkinnedMesh& SkeletalAnimationPlayer::skinned_mesh() const noexcept {
    return mesh_;
}

void SkeletalAnimationPlayer::add_clip(
    const SkeletalAnimationClip& clip
) {
    clips_.push_back(clip);
}

bool SkeletalAnimationPlayer::play(const std::string& name) {
    for (std::size_t i = 0; i < clips_.size(); ++i) {
        if (clips_[i].name == name) {
            current_clip_index_ = static_cast<int>(i);
            time_ = 0.0f;
            playing_ = true;
            paused_ = false;

            mesh_.evaluate(clips_[i], 0.0f);
            return true;
        }
    }

    return false;
}

void SkeletalAnimationPlayer::pause() noexcept {
    paused_ = true;
}

void SkeletalAnimationPlayer::resume() noexcept {
    if (playing_) {
        paused_ = false;
    }
}

void SkeletalAnimationPlayer::stop() noexcept {
    playing_ = false;
    paused_ = false;
    time_ = 0.0f;
    current_clip_index_ = -1;
    mesh_.reset();
}

bool SkeletalAnimationPlayer::is_playing() const noexcept {
    return playing_ && !paused_;
}

float SkeletalAnimationPlayer::current_time() const noexcept {
    return time_;
}

const std::string& SkeletalAnimationPlayer::current_clip() const noexcept {
    static const std::string empty;

    if (current_clip_index_ < 0) {
        return empty;
    }

    return clips_[current_clip_index_].name;
}

void SkeletalAnimationPlayer::on_update(float delta_time) {
    if (!playing_ || paused_ || current_clip_index_ < 0 ||
        delta_time <= 0.0f) {
        return;
    }

    const SkeletalAnimationClip& clip = clips_[current_clip_index_];

    time_ += delta_time;

    if (!clip.loop && time_ >= clip.duration) {
        time_ = clip.duration;
        playing_ = false;
    }

    mesh_.evaluate(clip, time_);
}

}
