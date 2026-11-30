#pragma once

#include <cstddef>
#include <string_view>

struct EmbeddedAsset {
    const unsigned char* data = nullptr;
    std::size_t size = 0;
};

EmbeddedAsset findEmbeddedAsset(std::string_view name);
