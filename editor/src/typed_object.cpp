
#include "sao_editor/typed_object.hpp"

#include <algorithm>
#include <utility>

namespace sao_editor {

const char* object_type_name(ObjectType type) noexcept {
    switch (type) {
        case ObjectType::Sprite: return "Sprite";
        case ObjectType::AudioFile: return "Audio File";
        case ObjectType::Button: return "Button";
        case ObjectType::Label: return "Label";
        case ObjectType::Frame: return "Frame";
        case ObjectType::Cube3D: return "3D Cube";
        case ObjectType::Model3D: return "3D Model";
        case ObjectType::Sky: return "Sky";
    }

    return "Unknown";
}

TypedObjectData TypedObjectLibrary::make_default_data(
    ObjectType type
) {
    switch (type) {
        case ObjectType::Sprite:
            return SpriteData{};

        case ObjectType::AudioFile:
            return AudioFileData{};

        case ObjectType::Button:
            return ButtonData{};

        case ObjectType::Label:
            return LabelData{};

        case ObjectType::Frame:
            return FrameData{};

        case ObjectType::Cube3D:
            return Cube3DData{};

        case ObjectType::Model3D:
            return Model3DData{};

        case ObjectType::Sky:
            return SkyData{};
    }

    return SpriteData{};
}

std::uint64_t TypedObjectLibrary::create_definition(
    ObjectType type,
    const std::string& name
) {
    if (name.empty()) {
        return 0;
    }

    ObjectDefinition definition;
    definition.id = next_definition_id_++;
    definition.name = name;
    definition.type = type;
    definition.data = make_default_data(type);

    const std::uint64_t id = definition.id;
    definitions_.push_back(std::move(definition));

    return id;
}

bool TypedObjectLibrary::delete_definition(std::uint64_t id) {
    const auto it = std::find_if(
        definitions_.begin(),
        definitions_.end(),
        [id](const ObjectDefinition& definition) {
            return definition.id == id;
        }
    );

    if (it == definitions_.end()) {
        return false;
    }

    // Existing scene instances remain valid.
    definitions_.erase(it);
    return true;
}

const ObjectDefinition* TypedObjectLibrary::find_definition(
    std::uint64_t id
) const noexcept {
    for (const auto& definition : definitions_) {
        if (definition.id == id) {
            return &definition;
        }
    }

    return nullptr;
}

ObjectDefinition* TypedObjectLibrary::find_definition(
    std::uint64_t id
) noexcept {
    for (auto& definition : definitions_) {
        if (definition.id == id) {
            return &definition;
        }
    }

    return nullptr;
}

const std::vector<ObjectDefinition>&
TypedObjectLibrary::definitions() const noexcept {
    return definitions_;
}

std::uint64_t TypedObjectLibrary::instantiate(
    std::uint64_t definition_id,
    std::string instance_name
) {
    const ObjectDefinition* definition =
        find_definition(definition_id);

    if (!definition) {
        return 0;
    }

    // A scene can have only one Sky instance.
    if (definition->type == ObjectType::Sky) {
        for (const auto& instance : instances_) {
            if (instance.type == ObjectType::Sky) {
                return 0;
            }
        }
    }

    SceneObjectInstance instance;
    instance.id = next_instance_id_++;
    instance.definition_id = definition->id;
    instance.name = instance_name.empty()
        ? definition->name
        : std::move(instance_name);
    instance.type = definition->type;

    // Copy the definition's initial properties.
    // The instance can subsequently be edited independently.
    instance.data = definition->data;

    const std::uint64_t id = instance.id;
    instances_.push_back(std::move(instance));

    return id;
}

bool TypedObjectLibrary::delete_instance(std::uint64_t id) {
    const auto it = std::find_if(
        instances_.begin(),
        instances_.end(),
        [id](const SceneObjectInstance& instance) {
            return instance.id == id;
        }
    );

    if (it == instances_.end()) {
        return false;
    }

    instances_.erase(it);
    return true;
}

SceneObjectInstance* TypedObjectLibrary::find_instance(
    std::uint64_t id
) noexcept {
    for (auto& instance : instances_) {
        if (instance.id == id) {
            return &instance;
        }
    }

    return nullptr;
}

const SceneObjectInstance* TypedObjectLibrary::find_instance(
    std::uint64_t id
) const noexcept {
    for (const auto& instance : instances_) {
        if (instance.id == id) {
            return &instance;
        }
    }

    return nullptr;
}

const std::vector<SceneObjectInstance>&
TypedObjectLibrary::instances() const noexcept {
    return instances_;
}

}
