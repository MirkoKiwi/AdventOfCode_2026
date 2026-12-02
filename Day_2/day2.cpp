#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <array>
#include <string>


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



int main() {
    const std::filesystem::path fileName { "input.txt" };
    const auto chars { getChars(fileName) };
    if ( !chars ) {
        std::cerr << "Error opening " << fileName << "\n";
        return 1;
    }

    const auto part1 = computeDistance(*chars);
    std::cout << part1 << "\n";

    return 0;
}