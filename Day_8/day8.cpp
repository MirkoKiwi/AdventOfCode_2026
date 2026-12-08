#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <charconv>




[[nodiscard]] std::optional<std::string> getChars(const std::filesystem::path &path) {
    std::ifstream file{path, std::ios::binary};
    if ( !file ) {
        return std::nullopt;
    }

    const auto size{ std::filesystem::file_size(path) };
    std::string chars(static_cast<std::size_t>(size), '\0');
    
    file.read(chars.data(), static_cast<std::streamsize>(size));
    chars.resize(static_cast<std::size_t>(file.gcount()));

    return chars;
}




struct Params {
    std::string_view seed{};
    std::uint64_t    start{};
    std::uint64_t    length{};
};



[[nodiscard]] std::uint64_t parseU64(std::string_view sv) noexcept {
    std::uint64_t value{};
    std::from_chars(sv.data(), sv.data() + sv.size(), value);

    return value;
}


[[nodiscard]] Params parseParams(std::string_view input) {
    Params params;
    std::size_t pos{};

    while ( pos < input.size() ) {
        std::size_t end{ input.find('\n', pos) };
        if ( end == std::string_view::npos ) {
            end = input.size();
        }

        std::string_view line{input.substr(pos, end - pos)};
        pos = end + 1;

        while ( !line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t') ) {
            line.remove_suffix(1);
        }
        if ( line.empty() ) {
            continue;
        }

        const std::size_t colon{ line.find(": ") };
        if ( colon == std::string_view::npos ) {
            continue;
        }

        const std::string_view key{ line.substr(0, colon) };
        const std::string_view val{ line.substr(colon + 2) };

        if ( key == "Seed" ) {
            params.seed = val;
        } 
        else if ( key == "Password start" ) {
            params.start = parseU64(val);
        } 
        else if ( key == "Password length" ) {
            params.length = parseU64(val);
        }
    }

    return params;
}


[[nodiscard]] inline std::uint64_t tri(std::uint64_t n) noexcept {
    return (n % 2ull == 0ull) ? (n / 2ull) * (n - 1ull) : n * ((n - 1ull) / 2ull);
}

[[nodiscard]] char charAt(std::string_view seed, std::uint64_t idx) noexcept {
    const std::uint64_t l0{ seed.size() };
    constexpr std::uint64_t maxN{ 0x16A09E668ull }; // max so that tri(n) dont overflow ui64 :)

    while ( idx >= l0 ) {
        const std::uint64_t k{idx - l0};

        std::uint64_t lo{ 1ull };
        std::uint64_t hi{ 2ull };
        while ( hi <= maxN && tri(hi) <= k ) {
            lo = hi;
            hi = std::min(hi * 2ull, maxN + 1ull);
        }
        while ( lo + 1ull < hi ) {
            const std::uint64_t mid{lo + (hi - lo) / 2ull};
            if ( tri(mid) <= k ) {
                lo = mid;
            } 
            else {
                hi = mid;
            }
        }

        const std::uint64_t offset{k - tri(lo)};
        idx = 2ull * lo - 2ull - offset;
    }

    return seed[idx];
}

[[nodiscard]] std::string getPassword(const Params& params) {
    if ( params.seed.empty() || params.start == 0ull ) {
        return "";
    }

    std::string password;
    password.reserve( static_cast<std::size_t>(params.length) );

    const std::uint64_t startIdx{ params.start - 1ull };
    for ( std::uint64_t i{}; i < params.length; ++i ) {
        password.push_back(charAt(params.seed, startIdx + i));
    }

    return password;
}




int main([[maybe_unused]] int argc, char* argv[]) {
    const auto exeDir{ std::filesystem::weakly_canonical(argv[0]).parent_path() };
    const auto fileName{ exeDir / "input.txt" };
    const auto chars{ getChars(fileName) };
    if ( !chars ) {
        std::cerr << "Error opening " << fileName << "\n";
        return 1;
    }

    Params params{ parseParams(*chars) };

    const auto part1{ getPassword(params) };
    
    params.start += 100'000'000'000'000ull;
    const auto part2{ getPassword(params) };

    std::cout << part1 << "\n";
    std::cout << part2 << "\n";

    return 0;
}