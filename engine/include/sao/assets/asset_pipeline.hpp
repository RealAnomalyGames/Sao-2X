
#pragma once

#include "sao/audio/audio_clip.hpp"
#include "sao/audio/audio_manager.hpp"
#include "sao/rendering/model.hpp"
#include "sao/rendering/texture.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace sao {

enum class AssetType {
    Unknown,
    Texture,
    Audio,
    Model,
    Font,
    Material,
    Binary
};

struct AssetMetadata {
    std::string path;
    std::string name;
    std::string extension;
    AssetType type = AssetType::Unknown;
    std::uintmax_t file_size = 0;
};

struct FontGlyph {
    int id = 0;
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    int x_offset = 0;
    int y_offset = 0;
    int x_advance = 0;
    int page = 0;
};

struct FontAsset {
    int line_height = 0;
    int base = 0;
    int atlas_width = 0;
    int atlas_height = 0;

    std::vector<std::string> pages;
    std::unordered_map<int, FontGlyph> glyphs;

    bool is_valid() const noexcept {
        return line_height > 0 && !glyphs.empty();
    }
};

struct MaterialAsset {
    Material material;
    std::string diffuse_texture;
    std::string normal_texture;
    std::string specular_texture;
};

class AssetPipeline {
public:
    explicit AssetPipeline(AudioManager* audio_manager = nullptr);

    void set_audio_manager(AudioManager* audio_manager) noexcept;

    static AssetType type_from_extension(
        const std::string& extension
    );

    static AssetType type_from_path(const std::string& path);

    std::vector<AssetMetadata> scan(
        const std::string& directory,
        bool recursive = true
    );

    const std::vector<AssetMetadata>& assets() const noexcept;

    const AssetMetadata* find_asset(
        const std::string& path
    ) const noexcept;

    std::shared_ptr<Texture> load_texture(
        const std::string& path
    );

    std::shared_ptr<Model> load_model(
        const std::string& path
    );

    std::shared_ptr<AudioClip> load_audio(
        const std::string& path
    );

    std::shared_ptr<FontAsset> load_font(
        const std::string& path
    );

    std::shared_ptr<MaterialAsset> load_material(
        const std::string& path
    );

    std::shared_ptr<std::vector<std::uint8_t>> load_binary(
        const std::string& path
    );

    bool unload(const std::string& path);
    void clear_cache();

    std::size_t cached_asset_count() const noexcept;

    const std::string& last_error() const noexcept;
    void clear_error() noexcept;

private:
    static std::string normalize_path(const std::string& path);
    static std::string lowercase(std::string value);
    static std::string extension_of(const std::string& path);

    bool read_font_file(
        const std::string& path,
        FontAsset& output
    );

    bool read_material_file(
        const std::string& path,
        MaterialAsset& output
    );

    void set_error(const std::string& message);

    AudioManager* audio_manager_ = nullptr;

    std::vector<AssetMetadata> assets_;

    std::unordered_map<std::string, std::shared_ptr<Texture>>
        textures_;

    std::unordered_map<std::string, std::shared_ptr<Model>>
        models_;

    std::unordered_map<std::string, std::shared_ptr<AudioClip>>
        audio_;

    std::unordered_map<std::string, std::shared_ptr<FontAsset>>
        fonts_;

    std::unordered_map<std::string, std::shared_ptr<MaterialAsset>>
        materials_;

    std::unordered_map<
        std::string,
        std::shared_ptr<std::vector<std::uint8_t>>
    > binaries_;

    std::string last_error_;
};

}
