#include <sketch/sequence.hpp>

#include "../bench/sequence.hpp"
#include "check.hpp"

#include <limits>
#include <string>

namespace {

void collect_words(std::vector<std::string>& words, std::string word, int remaining) {
    words.push_back(word);
    if (remaining == 0) return;
    collect_words(words, word + 'a', remaining - 1);
    collect_words(words, word + 'b', remaining - 1);
}

void check_lis(std::vector<int>& values, int remaining) {
    const auto indices = sketch::lis_indices(values);
    CHECK(indices == baseline::lis_indices(values));
    for (std::size_t i = 0; i < indices.size(); ++i) {
        CHECK(indices[i] < values.size());
        if (i > 0) {
            CHECK(indices[i - 1] < indices[i]);
            CHECK(values[indices[i - 1]] < values[indices[i]]);
        }
    }
    if (remaining == 0) return;
    for (int value : {-1, 0, 1}) {
        values.push_back(value);
        check_lis(values, remaining - 1);
        values.pop_back();
    }
}

}

int main() {
    using namespace std::string_view_literals;
    using Indices = std::vector<std::size_t>;
    CHECK(sketch::kmp_find_all("aaaa", "aa") == Indices{0, 1, 2});
    CHECK(sketch::kmp_find_all("abababaca", "ababaca") == Indices{2});
    CHECK(sketch::kmp_find_all("a\0a\0"sv, "a\0"sv) == Indices{0, 2});
    CHECK(sketch::kmp_find_all("ab", "") == Indices{0, 1, 2});
    CHECK(sketch::levenshtein_distance("kitten", "sitting") == 3);
    CHECK(sketch::levenshtein_distance("ab", "ba") == 2);
    CHECK(sketch::levenshtein_distance("a\0b"sv, "ab") == 1);

    std::vector<std::string> words;
    collect_words(words, "", 5);
    for (const auto& a : words) {
        for (const auto& b : words) {
            CHECK(sketch::kmp_find_all(a, b) == baseline::find_all(a, b));
            CHECK(sketch::levenshtein_distance(a, b) == baseline::levenshtein_distance(a, b));
        }
    }

    const int sample[]{3, 1, 2, 2, 5, 4, 6};
    CHECK(sketch::lis_indices(sample) == Indices{1, 3, 5, 6});
    const int extremes[]{std::numeric_limits<int>::min(), 0, std::numeric_limits<int>::max()};
    CHECK(sketch::lis_indices(extremes) == Indices{0, 1, 2});
    std::vector<int> values;
    check_lis(values, 7);
}
