#pragma once
#include "../../sdk/host_abi.h"
#include <filesystem>

namespace urwcn::render {
struct FontConfig {
    std::filesystem::path file;
    long face{};
    int pixels{},min_pixels{};
    double scale{1.0};

    Status load(const HostApi&);
};
}
