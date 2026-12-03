#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <vector>
#include <string>
#include <string_view>
#include <bit>
#include <span>



[[nodiscard]] std::optional<std::string> getChars(const std::filesystem::path &path) {
    std::ifstream file{path};
    if ( !file ) {
        return std::nullopt;
    }

    const std::streamsize size { static_cast<std::streamsize>(std::filesystem::file_size(path)) };
    std::string chars(size, '\0');
    file.read(chars.data(), size);

    return chars;
}


[[nodiscard]] std::int64_t countSquares(const std::string_view input) {
    const std::size_t n    { input.size() };
    const std::size_t eol  { input.find('\n') };
    const std::size_t cols {
        (eol == std::string_view::npos)
        ? n
        : (eol > 0 && input[eol - 1] == '\r') ? eol - 1 : eol
    };
    if ( !cols ) {
        return 0ll;
    }

    const std::size_t wordsPerRow { (cols + 63) / 64 };
    const std::size_t step        { wordsPerRow + 1 };

    std::vector<std::uint64_t> rows{};
    rows.reserve((n / cols + 1) * step);

    std::size_t rowCount { 0ull };
    for ( std::size_t pos { 0ull }; pos < n;  ) {
        if ( input[pos] == '\r' || input[pos] == '\n' ) {
            ++pos;
            continue;
        }

        const std::size_t base { rowCount * step };
        rows.resize(base + step, 0ull);

        for ( std::size_t col { 0ull }; col < cols && pos < n; ++col, ++pos ) {
            if ( input[pos] == '#' ) {
                rows[base + col / 64] |= (std::uint64_t{ 1ull } << (col % 64));
            }
        }
        ++rowCount;
    }

    std::int64_t total { 0ll };
    const std::span<const std::uint64_t> grid{rows};
    const std::size_t maxSide { std::min(rowCount, cols) };

    for ( std::size_t row { 0ull }; row < rowCount; ++row ) {
        const auto        top     { grid.subspan(row * step, step) };
        const std::size_t maxDist { std::min(rowCount - 1 - row, maxSide - 1) };

        for ( std::size_t dist { 1ull }; dist <= maxDist; ++dist ) {
            const auto        bot       { grid.subspan((row + dist) * step, step) };
            const std::size_t wordShift { dist / 64 };
            const std::size_t bitShift  { dist % 64 };
            const std::size_t limit     { wordsPerRow - wordShift };

            if ( !bitShift ) {
                for ( std::size_t word { 0ull }; word < limit; ++word ) {
                    const std::uint64_t left  { top[word] & bot[word] };
                    const std::uint64_t right { top[word + wordShift] & bot[word + wordShift] };
                    
                    total += std::popcount(left & right);
                }
            } 
            else {
                const std::size_t invShift { 64 - bitShift };
                for ( std::size_t word { 0ull }; word < limit; ++word ) {
                    const std::uint64_t left  { top[word] & bot[word] };
                    const std::uint64_t r0    { top[word + wordShift] & bot[word + wordShift] };
                    const std::uint64_t r1    { top[word + wordShift + 1] & bot[word + wordShift + 1] };
                    const std::uint64_t right { (r0 >> bitShift) | (r1 << invShift) };
                    
                    total += std::popcount(left & right);
                }
            }
        }
    }

    return total;
} 




int main([[maybe_unused]] int argc, char *argv[]) {
    const auto exeDir   { std::filesystem::weakly_canonical(argv[0]).parent_path() };
    const auto fileName { exeDir / "input.txt" };
    const auto chars    { getChars(fileName) };
    if ( !chars ) {
        std::cerr << "Error opening " << fileName << "\n";
        return 1;
    }

    const auto part1 { countSquares(*chars) };
    // const auto part2;

    std::cout << part1 << "\n";
    // std::cout << part2 << "\n";

    return 0;
}