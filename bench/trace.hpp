#pragma once

#include <sketch/upload.hpp>

#include <filesystem>
#include <fstream>

namespace replay {
using Rows = std::vector<sketch::DirtyRow>;
using Batch = std::span<const Rows>;

inline std::vector<Rows> read_frames(const std::filesystem::path& file, std::size_t pairs = 0) {
    std::ifstream input(file);
    std::vector<Rows> batch;
    int previous = -1, id;
    while (input >> id) {
        sketch::DirtyRow row{};
        if (id < 0 || id < previous || !(input >> row.y >> row.left >> row.right))
            throw std::invalid_argument("invalid frame trace");
        if (pairs) {
            if (!id || static_cast<std::size_t>(id) > pairs)
                throw std::invalid_argument("pair out of range");
            batch.resize(static_cast<std::size_t>(id));
        } else if (previous != id)
            batch.emplace_back();
        batch.back().push_back(row);
        previous = id;
    }
    if (pairs) batch.resize(pairs);
    if (!input.eof() || batch.empty()) throw std::invalid_argument("unreadable or empty frame trace");
    return batch;
}

}
