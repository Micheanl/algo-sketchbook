#pragma once

#include <sketch/upload.hpp>

#include <filesystem>
#include <fstream>

namespace replay {
using Rows = std::vector<sketch::DirtyRow>;
using Batch = std::span<const Rows>;

inline std::vector<Rows> read_frames(const std::filesystem::path& file) {
    std::ifstream input(file);
    std::vector<Rows> batch;
    int previous = -1, id;
    while (input >> id) {
        sketch::DirtyRow row{};
        if (id < 0 || id < previous || !(input >> row.y >> row.left >> row.right))
            throw std::invalid_argument("invalid frame trace");
        if (previous != id) batch.emplace_back();
        batch.back().push_back(row);
        previous = id;
    }
    if (!input.eof() || batch.empty()) throw std::invalid_argument("unreadable or empty frame trace");
    return batch;
}

}
