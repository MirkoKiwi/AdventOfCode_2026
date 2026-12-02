#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <array>
#include <string>
#include <string_view>


constexpr auto makeColorLut() noexcept {
    std::array<std::int8_t, 256> lut{};
    lut.fill(-1);

    lut[static_cast<unsigned char>('r')] = 0;
    lut[static_cast<unsigned char>('o')] = 1;
    lut[static_cast<unsigned char>('y')] = 2;
    lut[static_cast<unsigned char>('g')] = 3;
    lut[static_cast<unsigned char>('b')] = 4;
    lut[static_cast<unsigned char>('v')] = 5;

    return lut;
}

inline constexpr auto colorLut{makeColorLut()};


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


[[nodiscard]] constexpr std::int64_t computeDistance(const std::string_view program) noexcept {
    std::int64_t totalDistance { 0 };
    std::int64_t currPos { 0 };

    for ( const char ch : program ) {
        const std::int64_t nextPos { colorLut[static_cast<unsigned char>(ch)] };
        if ( nextPos < 0 ) {
            continue;
        }

        const std::int64_t diff { nextPos - currPos };
        const std::int64_t step { (diff > 0) ? diff : diff + 6 };

        totalDistance += step;
        currPos = nextPos;
    }

    return totalDistance;
}


[[nodiscard]] constexpr std::string rearrange(const std::string_view program) {
    std::array<std::size_t, 6> counts{};

    for ( const char ch : program ) {
        const int pos { colorLut[static_cast<unsigned char>(ch)] };
        if ( pos >= 0 ) {
            ++counts[pos];
        }
    }

    constexpr std::array<char, 6> colors{'r', 'o', 'y', 'g', 'b', 'v'};
    std::string out{};
    out.reserve(program.size());

    int currPos { 0 };
    int step    { 6 };

    while ( step >= 1 ) {
        const int nextPos { (currPos + step) % 6 };
        
        if ( counts[nextPos] > 0 ) {
            out.append(counts[nextPos], colors[nextPos]);
            counts[nextPos] = 0;
            currPos = nextPos;
            step = 5;
        } 
        else {
            --step;
        }
    }

    return out;
}



int main(int argc, char *argv[]) {
    const auto exeDir   { std::filesystem::weakly_canonical(argv[0]).parent_path() };
    const auto fileName { exeDir / "input.txt" };
    const auto chars    { getChars(fileName) };
    if ( !chars ) {
        std::cerr << "Error opening " << fileName << "\n";
        return 1;
    }

    const auto part1 = computeDistance(*chars);
    const auto part2 = computeDistance(rearrange(*chars));

    std::cout << part1 << "\n";
    std::cout << part2 << "\n";

    return 0;
}