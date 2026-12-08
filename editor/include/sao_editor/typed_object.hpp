
#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace sao_editor {

enum class ObjectType {
    Sprite,
    AudioFile,
    Button,
    Label,
    Frame,
    Cube3D,
    Model3D,
    Sky
};

struct Transform2DData {
    float x = 0.0f;
    float y = 0.0f;
    float scale_x = 1.0f;
    float scale_y = 1.0f;
    float rotation = 0.0f;
    int layer = 0;
};

struct Transform3DData {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float scale_x = 1.0f;
    float scale_y = 1.0f;
    float scale_z = 1.0f;
    float rotation_x = 0.0f;
    float rotation_y = 0.0f;
    float rotation_z = 0.0f;
};

struct SpriteData {
    Transform2DData transform;
    std::string image;
    std::string script;
};

struct AudioFileData {
    std::string file;
    float volume = 1.0f;
    float speed = 1.0f;
};

struct ButtonData {
    Transform2DData transform;
    std::string text = "Button";
    std::string font;
    float width = 160.0f;
    float height = 48.0f;
    std::string script;
};

struct LabelData {
    Transform2DData transform;
    std::string text = "Label";
    std::string font;
    float font_size = 16.0f;
};

struct FrameData {
    Transform2DData transform;
    float width = 320.0f;
    float height = 200.0f;
    std::string background_color = "#FFFFFF";
    std::string border_color = "#000000";
};

struct Cube3DData {
    Transform3DData transform;
};

struct Model3DData {
    Transform3DData transform;
    std::string model_file;
    std::string script;
};

enum class SkySource {
    SixImages,
    Model
};

struct SkyData {
    SkySource source = SkySource::SixImages;

    std::string right_image;
    std::string left_image;
    std::string top_image;
    std::string bottom_image;
    std::string front_image;
    std::string back_image;

    std::string skybox_model;
};

using TypedObjectData = std::variant<
    SpriteData,
    AudioFileData,
    ButtonData,
    LabelData,
    FrameData,
    Cube3DData,
    Model3DData,
    SkyData
>;

struct ObjectDefinition {
    std::uint64_t id = 0;
    std::string name;
    ObjectType type = ObjectType::Sprite;
    TypedObjectData data = SpriteData{};
};

struct SceneObjectInstance {
    std::uint64_t id = 0;
    std::uint64_t definition_id = 0;
    std::string name;
    ObjectType type = ObjectType::Sprite;
    TypedObjectData data = SpriteData{};
};

const char* object_type_name(ObjectType type) noexcept;

class TypedObjectLibrary {
public:
    std::uint64_t create_definition(
        ObjectType type,
        const std::string& name
    );

    bool delete_definition(std::uint64_t id);

    const ObjectDefinition* find_definition(
        std::uint64_t id
    ) const noexcept;

    ObjectDefinition* find_definition(
        std::uint64_t id
    ) noexcept;

    const std::vector<ObjectDefinition>& definitions() const noexcept;

    std::uint64_t instantiate(
        std::uint64_t definition_id,
        std::string instance_name = {}
    );

    bool delete_instance(std::uint64_t instance_id);

    SceneObjectInstance* find_instance(
        std::uint64_t instance_id
    ) noexcept;

    const SceneObjectInstance* find_instance(
        std::uint64_t instance_id
    ) const noexcept;

    const std::vector<SceneObjectInstance>& instances() const noexcept;

private:
    static TypedObjectData make_default_data(ObjectType type);

    std::vector<ObjectDefinition> definitions_;
    std::vector<SceneObjectInstance> instances_;

    std::uint64_t next_definition_id_ = 1;
    std::uint64_t next_instance_id_ = 1;
};

}
