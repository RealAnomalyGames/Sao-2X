
#include "sao/assets/asset_pipeline.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>

namespace sao {

namespace fs = std::filesystem;

AssetPipeline::AssetPipeline(AudioManager* audio_manager)
    : audio_manager_(audio_manager) {
}

void AssetPipeline::set_audio_manager(
    AudioManager* audio_manager
) noexcept {
    audio_manager_ = audio_manager;
}

std::string AssetPipeline::lowercase(std::string value) {
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        }
    );

    return value;
}

std::string AssetPipeline::normalize_path(
    const std::string& path
) {
    std::error_code error;

    fs::path input(path);
    fs::path normalized = fs::weakly_canonical(input, error);

    if (error) {
        normalized = input.lexically_normal();
    }

    return normalized.generic_string();
}

std::string AssetPipeline::extension_of(
    const std::string& path
) {
    return lowercase(fs::path(path).extension().string());
}

AssetType AssetPipeline::type_from_extension(
    const std::string& extension
) {
    const std::string ext = lowercase(
        extension.empty() || extension[0] == '.'
            ? extension
            : "." + extension
    );

    if (ext == ".bmp" || ext == ".png" ||
        ext == ".jpg" || ext == ".jpeg" ||
        ext == ".tga" || ext == ".ppm") {
        return AssetType::Texture;
    }

    if (ext == ".wav" || ext == ".ogg" ||
        ext == ".mp3" || ext == ".flac") {
        return AssetType::Audio;
    }

    if (ext == ".obj" || ext == ".fbx" ||
        ext == ".gltf" || ext == ".glb" ||
        ext == ".dae") {
        return AssetType::Model;
    }

    if (ext == ".fnt") {
        return AssetType::Font;
    }

    if (ext == ".mat") {
        return AssetType::Material;
    }

    return AssetType::Unknown;
}

AssetType AssetPipeline::type_from_path(
    const std::string& path
) {
    return type_from_extension(extension_of(path));
}

void AssetPipeline::set_error(const std::string& message) {
    last_error_ = message;
}

const std::string& AssetPipeline::last_error() const noexcept {
    return last_error_;
}

void AssetPipeline::clear_error() noexcept {
    last_error_.clear();
}

std::vector<AssetMetadata> AssetPipeline::scan(
    const std::string& directory,
    bool recursive
) {
    assets_.clear();
    clear_error();

    std::error_code error;
    const fs::path root(directory);

    if (!fs::exists(root, error) ||
        !fs::is_directory(root, error)) {
        set_error("Asset directory does not exist: " + directory);
        return assets_;
    }

    auto add_file = [this](const fs::directory_entry& entry) {
        std::error_code file_error;

        if (!entry.is_regular_file(file_error)) {
            return;
        }

        AssetMetadata metadata;
        metadata.path = normalize_path(entry.path().string());
        metadata.name = entry.path().filename().string();
        metadata.extension = extension_of(metadata.path);
        metadata.type = type_from_extension(metadata.extension);
        metadata.file_size = entry.file_size(file_error);

        assets_.push_back(std::move(metadata));
    };

    if (recursive) {
        fs::recursive_directory_iterator iterator(
            root,
            fs::directory_options::skip_permission_denied,
            error
        );

        const fs::recursive_directory_iterator end;

        while (iterator != end) {
            if (error) {
                error.clear();
                iterator.increment(error);
                continue;
            }

            add_file(*iterator);
            iterator.increment(error);
        }
    } else {
        fs::directory_iterator iterator(
            root,
            fs::directory_options::skip_permission_denied,
            error
        );

        const fs::directory_iterator end;

        while (iterator != end) {
            if (error) {
                error.clear();
                iterator.increment(error);
                continue;
            }

            add_file(*iterator);
            iterator.increment(error);
        }
    }

    std::sort(
        assets_.begin(),
        assets_.end(),
        [](const AssetMetadata& a, const AssetMetadata& b) {
            return a.path < b.path;
        }
    );

    return assets_;
}

const std::vector<AssetMetadata>&
AssetPipeline::assets() const noexcept {
    return assets_;
}

const AssetMetadata* AssetPipeline::find_asset(
    const std::string& path
) const noexcept {
    const std::string normalized = normalize_path(path);

    for (const auto& asset : assets_) {
        if (asset.path == normalized) {
            return &asset;
        }
    }

    return nullptr;
}

std::shared_ptr<Texture> AssetPipeline::load_texture(
    const std::string& path
) {
    clear_error();

    const std::string key = normalize_path(path);

    const auto cached = textures_.find(key);
    if (cached != textures_.end()) {
        return cached->second;
    }

    if (!fs::exists(key)) {
        set_error("Texture file does not exist: " + key);
        return nullptr;
    }

    const std::string extension = extension_of(key);

    auto texture = std::make_shared<Texture>();

    // The current Texture class provides BMP decoding.
    if (extension != ".bmp") {
        set_error(
            "Unsupported texture format. "
            "The current texture decoder supports BMP: " + key
        );
        return nullptr;
    }

    if (!texture->load_bmp(key) || !texture->is_valid()) {
        set_error("Failed to load texture: " + key);
        return nullptr;
    }

    textures_[key] = texture;
    return texture;
}

std::shared_ptr<Model> AssetPipeline::load_model(
    const std::string& path
) {
    clear_error();

    const std::string key = normalize_path(path);

    const auto cached = models_.find(key);
    if (cached != models_.end()) {
        return cached->second;
    }

    if (!fs::exists(key)) {
        set_error("Model file does not exist: " + key);
        return nullptr;
    }

    if (extension_of(key) != ".obj") {
        set_error(
            "Unsupported model format. "
            "The current model importer supports OBJ: " + key
        );
        return nullptr;
    }

    Model model = Model::load_obj(key);

    if (model.mesh.empty()) {
        set_error("Failed to import OBJ model: " + key);
        return nullptr;
    }

    auto result = std::make_shared<Model>(std::move(model));
    models_[key] = result;

    return result;
}

std::shared_ptr<AudioClip> AssetPipeline::load_audio(
    const std::string& path
) {
    clear_error();

    const std::string key = normalize_path(path);

    const auto cached = audio_.find(key);
    if (cached != audio_.end()) {
        return cached->second;
    }

    if (!audio_manager_) {
        set_error("No AudioManager has been assigned to AssetPipeline.");
        return nullptr;
    }

    if (!fs::exists(key)) {
        set_error("Audio file does not exist: " + key);
        return nullptr;
    }

    auto clip = audio_manager_->load(key);

    if (!clip) {
        set_error("AudioManager failed to load: " + key);
        return nullptr;
    }

    audio_[key] = clip;
    return clip;
}

bool AssetPipeline::read_font_file(
    const std::string& path,
    FontAsset& output
) {
    std::ifstream file(path);

    if (!file) {
        set_error("Could not open font descriptor: " + path);
        return false;
    }

    std::string line;

    while (std::getline(file, line)) {
        std::istringstream stream(line);

        std::string command;
        stream >> command;

        if (command.empty() || command[0] == '#') {
            continue;
        }

        std::unordered_map<std::string, std::string> values;

        std::string token;

        while (stream >> token) {
            const std::size_t equals = token.find('=');

            if (equals == std::string::npos) {
                continue;
            }

            std::string key = token.substr(0, equals);
            std::string value = token.substr(equals + 1);

            if (!value.empty() && value.front() == '"') {
                while (value.empty() || value.back() != '"') {
                    std::string continuation;

                    if (!(stream >> continuation)) {
                        break;
                    }

                    value += " " + continuation;
                }

                if (value.size() >= 2 &&
                    value.front() == '"' &&
                    value.back() == '"') {
                    value = value.substr(1, value.size() - 2);
                }
            }

            values[key] = value;
        }

        auto number = [&values](
            const std::string& key,
            int fallback = 0
        ) {
            const auto found = values.find(key);

            if (found == values.end()) {
                return fallback;
            }

            try {
                return std::stoi(found->second);
            } catch (...) {
                return fallback;
            }
        };

        if (command == "common") {
            output.line_height = number("lineHeight");
            output.base = number("base");
            output.atlas_width = number("scaleW");
            output.atlas_height = number("scaleH");
        } else if (command == "page") {
            const int id = number("id");

            if (id < 0 || id > 255) {
                continue;
            }

            if (output.pages.size() <= static_cast<std::size_t>(id)) {
                output.pages.resize(static_cast<std::size_t>(id) + 1);
            }

            const auto found = values.find("file");

            if (found != values.end()) {
                output.pages[static_cast<std::size_t>(id)] =
                    found->second;
            }
        } else if (command == "char") {
            FontGlyph glyph;

            glyph.id = number("id", -1);
            glyph.x = number("x");
            glyph.y = number("y");
            glyph.width = number("width");
            glyph.height = number("height");
            glyph.x_offset = number("xoffset");
            glyph.y_offset = number("yoffset");
            glyph.x_advance = number("xadvance");
            glyph.page = number("page");

            if (glyph.id >= 0) {
                output.glyphs[glyph.id] = glyph;
            }
        }
    }

    if (!output.is_valid()) {
        set_error("Font descriptor contains no valid glyph data: " + path);
        return false;
    }

    // Resolve atlas page paths relative to the descriptor.
    const fs::path parent = fs::path(path).parent_path();

    for (auto& page : output.pages) {
        if (!page.empty() && fs::path(page).is_relative()) {
            page = (parent / page).lexically_normal().string();
        }
    }

    return true;
}

std::shared_ptr<FontAsset> AssetPipeline::load_font(
    const std::string& path
) {
    clear_error();

    const std::string key = normalize_path(path);

    const auto cached = fonts_.find(key);
    if (cached != fonts_.end()) {
        return cached->second;
    }

    if (extension_of(key) != ".fnt") {
        set_error("Font importer currently supports BMFont .fnt files.");
        return nullptr;
    }

    auto font = std::make_shared<FontAsset>();

    if (!read_font_file(key, *font)) {
        return nullptr;
    }

    fonts_[key] = font;
    return font;
}

bool AssetPipeline::read_material_file(
    const std::string& path,
    MaterialAsset& output
) {
    std::ifstream file(path);

    if (!file) {
        set_error("Could not open material file: " + path);
        return false;
    }

    std::string line;

    while (std::getline(file, line)) {
        const std::size_t comment = line.find('#');

        if (comment != std::string::npos) {
            line.erase(comment);
        }

        const std::size_t equals = line.find('=');

        if (equals == std::string::npos) {
            continue;
        }

        std::string key = line.substr(0, equals);
        std::string value = line.substr(equals + 1);

        auto trim = [](std::string& text) {
            const auto first = text.find_first_not_of(" \t\r\n");

            if (first == std::string::npos) {
                text.clear();
                return;
            }

            const auto last = text.find_last_not_of(" \t\r\n");
            text = text.substr(first, last - first + 1);
        };

        trim(key);
        trim(value);
        key = lowercase(key);

        auto parse_float = [&value](float& destination) {
            try {
                std::size_t used = 0;
                const float parsed = std::stof(value, &used);

                if (used != value.size()) {
                    return false;
                }

                destination = parsed;
                return true;
            } catch (...) {
                return false;
            }
        };

        auto parse_color = [&value](Color3& color) {
            std::istringstream values(value);
            char separator = 0;

            if (!(values >> color.r)) return false;
            if (!(values >> separator) || separator != ',') return false;
            if (!(values >> color.g)) return false;
            if (!(values >> separator) || separator != ',') return false;
            if (!(values >> color.b)) return false;

            return true;
        };

        if (key == "diffuse") {
            if (!parse_color(output.material.diffuse)) {
                set_error("Invalid diffuse color in material: " + path);
                return false;
            }
        } else if (key == "ambient") {
            if (!parse_color(output.material.ambient)) {
                set_error("Invalid ambient color in material: " + path);
                return false;
            }
        } else if (key == "specular") {
            if (!parse_color(output.material.specular)) {
                set_error("Invalid specular color in material: " + path);
                return false;
            }
        } else if (key == "shininess") {
            if (!parse_float(output.material.shininess)) {
                set_error("Invalid shininess in material: " + path);
                return false;
            }
        } else if (key == "opacity") {
            if (!parse_float(output.material.opacity)) {
                set_error("Invalid opacity in material: " + path);
                return false;
            }
        } else if (key == "diffuse_texture") {
            output.diffuse_texture = value;
        } else if (key == "normal_texture") {
            output.normal_texture = value;
        } else if (key == "specular_texture") {
            output.specular_texture = value;
        }
    }

    const fs::path parent = fs::path(path).parent_path();

    auto resolve = [&parent](std::string& texture_path) {
        if (!texture_path.empty() &&
            fs::path(texture_path).is_relative()) {
            texture_path =
                (parent / texture_path).lexically_normal().string();
        }
    };

    resolve(output.diffuse_texture);
    resolve(output.normal_texture);
    resolve(output.specular_texture);

    output.material.opacity = std::clamp(
        output.material.opacity, 0.0f, 1.0f
    );

    output.material.shininess = std::max(
        0.0f, output.material.shininess
    );

    return true;
}

std::shared_ptr<MaterialAsset> AssetPipeline::load_material(
    const std::string& path
) {
    clear_error();

    const std::string key = normalize_path(path);

    const auto cached = materials_.find(key);
    if (cached != materials_.end()) {
        return cached->second;
    }

    if (extension_of(key) != ".mat") {
        set_error("Material importer supports .mat files.");
        return nullptr;
    }

    auto material = std::make_shared<MaterialAsset>();

    if (!read_material_file(key, *material)) {
        return nullptr;
    }

    materials_[key] = material;
    return material;
}

std::shared_ptr<std::vector<std::uint8_t>>
AssetPipeline::load_binary(const std::string& path) {
    clear_error();

    const std::string key = normalize_path(path);

    const auto cached = binaries_.find(key);
    if (cached != binaries_.end()) {
        return cached->second;
    }

    std::ifstream file(key, std::ios::binary);

    if (!file) {
        set_error("Could not open resource file: " + key);
        return nullptr;
    }

    auto data = std::make_shared<std::vector<std::uint8_t>>();

    file.seekg(0, std::ios::end);
    const std::streamoff size = file.tellg();

    if (size < 0) {
        set_error("Could not determine resource size: " + key);
        return nullptr;
    }

    file.seekg(0, std::ios::beg);

    data->resize(static_cast<std::size_t>(size));

    if (size > 0) {
        file.read(
            reinterpret_cast<char*>(data->data()),
            size
        );

        if (!file) {
            set_error("Failed while reading resource: " + key);
            return nullptr;
        }
    }

    binaries_[key] = data;
    return data;
}

bool AssetPipeline::unload(const std::string& path) {
    const std::string key = normalize_path(path);

    bool removed = false;

    removed |= textures_.erase(key) > 0;
    removed |= models_.erase(key) > 0;
    removed |= audio_.erase(key) > 0;
    removed |= fonts_.erase(key) > 0;
    removed |= materials_.erase(key) > 0;
    removed |= binaries_.erase(key) > 0;

    return removed;
}

void AssetPipeline::clear_cache() {
    textures_.clear();
    models_.clear();
    audio_.clear();
    fonts_.clear();
    materials_.clear();
    binaries_.clear();
}

std::size_t AssetPipeline::cached_asset_count() const noexcept {
    return textures_.size() +
           models_.size() +
           audio_.size() +
           fonts_.size() +
           materials_.size() +
           binaries_.size();
}

}
