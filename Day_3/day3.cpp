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



[[nodiscard]] std::uint64_t shiftRight(
        const std::span<const std::uint64_t> row,
        const std::size_t idx,
        const std::size_t ws,
        const unsigned bs
    ) noexcept {
    
    if ( !bs ) {
        return row[idx + ws];
    }

    return (row[idx + ws] >> bs) | (row[idx + ws + 1] << (64 - bs));
}

[[nodiscard]] std::uint64_t shiftLeft(
        const std::span<const std::uint64_t> row,
        const std::size_t idx,
        const std::size_t ws,
        const unsigned bs
    ) noexcept {
    
    if ( !bs ) {
        return row[idx - ws];
    }
    
    return (row[idx - ws] << bs) | (row[idx - ws - 1] >> (64 - bs));
}


[[nodiscard]] std::int64_t countAllSquares(const std::string_view input) {
    std::vector<std::string_view> g{};
    for ( std::size_t pos{0}; pos < input.size(); ) {
        const auto end  { input.find('\n', pos) };
        auto       line { end == std::string_view::npos ? input.substr(pos) : input.substr(pos, end - pos) };
        if ( !line.empty() && line.back() == '\r' ) {
            line.remove_suffix(1);
        }
        if ( !line.empty() && line.front() != '\0' ) {
            g.emplace_back(line);
        }
        if ( end == std::string_view::npos ) {
            break;
        }
        pos = end + 1;
    }

    const int rows {static_cast<int>(g.size()) };
    const int cols {rows ? static_cast<int>(g[0].size()) : 0 };
    if ( !rows || !cols ) {
        return 0ll;
    }

    const int    maxSpan { std::min(rows, cols) - 1 };
    std::int64_t total   { 0ll };

    for ( std::int64_t dr { 0ll }; dr <= maxSpan; ++dr ) {
        for ( std::int64_t dc { 1ll }; dc <= maxSpan - dr; ++dc ) {
            const std::int64_t span{dr + dc};
            
            for ( std::int64_t r { 0ll }; r < rows - span; ++r ) {
                for ( std::int64_t c { dr }; c < cols - dc; ++c ) {
                    if ( g[r][c] == '#' &&
                         g[r + dr][c + dc] == '#' &&
                         g[r + dc][c - dr] == '#' &&
                         g[r + span][c + dc - dr] == '#' ) {
                        
                        ++total;
                    }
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
    const auto part2 { countAllSquares(*chars) };

    std::cout << part1 << "\n";
    std::cout << part2 << "\n";

    return 0;
}