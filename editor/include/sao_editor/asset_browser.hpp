#pragma once

#include "sao/assets/asset_pipeline.hpp"

#include <string>
#include <vector>

namespace sao_editor {

class AssetBrowser {
public:
    explicit AssetBrowser(sao::AssetPipeline* pipeline = nullptr);

    void set_pipeline(sao::AssetPipeline* pipeline) noexcept;

    bool refresh(const std::string& directory);

    const std::vector<sao::AssetMetadata>& assets() const noexcept;

    const std::string& directory() const noexcept;
    const std::string& error() const noexcept;

private:
    sao::AssetPipeline* pipeline_ = nullptr;

    std::vector<sao::AssetMetadata> assets_;

    std::string directory_;
    std::string error_;
};

}
