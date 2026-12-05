#include "sao_editor/asset_browser.hpp"

namespace sao_editor {

AssetBrowser::AssetBrowser(sao::AssetPipeline* pipeline)
    : pipeline_(pipeline) {}

void AssetBrowser::set_pipeline(
    sao::AssetPipeline* pipeline
) noexcept {
    pipeline_ = pipeline;
}

bool AssetBrowser::refresh(const std::string& directory) {
    directory_ = directory;
    assets_.clear();
    error_.clear();

    if (!pipeline_) {
        error_ = "Asset pipeline is unavailable.";
        return false;
    }

    assets_ = pipeline_->scan(directory, true);

    if (!pipeline_->last_error().empty()) {
        error_ = pipeline_->last_error();
    }

    return error_.empty();
}

const std::vector<sao::AssetMetadata>&
AssetBrowser::assets() const noexcept {
    return assets_;
}

const std::string& AssetBrowser::directory() const noexcept {
    return directory_;
}

const std::string& AssetBrowser::error() const noexcept {
    return error_;
}

}
