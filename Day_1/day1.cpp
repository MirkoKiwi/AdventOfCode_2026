#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <optional>
#include <ranges>
#include <utility>
#include <vector>



struct IdFreq {
    std::int64_t id   {};
    std::size_t  freq {};
};

[[nodiscard]] std::optional<std::vector<std::int64_t>> getIds(const std::filesystem::path &path) {
    std::ifstream file{path};
    if ( !file ) {
        return std::nullopt;
    }

    std::vector<std::int64_t> ids{};
    std::int64_t id{};
    while ( file >> id ) {
        ids.push_back(id);
    }

    return ids;
}

[[nodiscard]] std::optional<std::int64_t> topKProducts(std::vector<std::int64_t> ids, 
                                                       const int64_t kTop, 
                                                       const auto comp) {

    std::ranges::sort(ids);

    std::vector<IdFreq> freqs{};
    const std::size_t n { ids.size() };
    freqs.reserve(n);
    for ( std::size_t i { 0 }; i < n;  ) {
        std::size_t j { i + 1 };
        
        while ( j < n && ids[j] == ids[i] ) {
            ++j;
        }

        freqs.emplace_back(ids[i], j - i);
        i = j;
    }

    std::ranges::partial_sort(freqs, freqs.begin() + kTop, comp, &IdFreq::freq);

    std::int64_t product { 1 };
    for ( const auto &entry : freqs | std::views::take(kTop) ) {
        product *= entry.id;
    }

    return product;
}



int main() {
    const std::filesystem::path fileName{"input.txt"};
    auto ids = getIds(fileName);
    if ( !ids ) {
        std::cerr << "Error opening " << fileName << "\n";
        return 1;
    }

    const auto part1 = topKProducts((*ids), 3, std::ranges::greater{});
    const auto part2 = topKProducts(std::move(*ids), 3, std::ranges::less{});

    std::cout << *part1 << '\n'
              << *part2 << '\n';

    return 0;
}