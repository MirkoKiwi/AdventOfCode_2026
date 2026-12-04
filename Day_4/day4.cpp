#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>



[[nodiscard]] std::optional<std::string> getChars(const std::filesystem::path &path) {
    std::ifstream file{path, std::ios::binary};
    if ( !file ) {
        return std::nullopt;
    }

    const auto  size { std::filesystem::file_size(path) };
    std::string chars(static_cast<std::size_t>(size), '\0');
    
    file.read(chars.data(), static_cast<std::streamsize>(size));
    chars.resize(static_cast<std::size_t>(file.gcount()));

    return chars;
}


[[nodiscard]] std::size_t minPeriod(const std::string_view &line) noexcept {
    const std::size_t n { line.size() };

    for ( std::size_t p { 1ull }; p < n; ++p ) {
        const std::size_t limit { std::min(p, n - p) };
        bool valid { true };

        for ( std::size_t r { 0ull }; r < limit; ++r ) {
            char expected { '?' };

            for ( std::size_t i { r }; i < n; i += p ) {
                const char ch { line[i] };
                
                if ( ch == '?' ) {
                    continue;
                }
                
                if ( expected == '?' ) {
                    expected = ch;
                } 
                else if ( expected != ch ) {
                    valid = false;
                    break;
                }
            }

            if ( !valid ) {
                break;
            }
        }

        if ( valid ) {
            return p;
        }
    }

    return n;
}



[[nodiscard]] std::int64_t totalInstructions(const std::string_view input) noexcept {
    std::size_t  n     { input.size() };
    std::int64_t total { 0ull };

    for ( std::size_t pos { 0ull }; pos < n;  ) {
        const auto end  { input.find('\n', pos) };
        auto       line { (end == std::string_view::npos) ? input.substr(pos) : input.substr(pos, end - pos) };
        
        if ( !line.empty() && line.back() == '\r' ) {
            line.remove_suffix(1);
        }
        if ( !line.empty() ) {
            total += static_cast<std::int64_t>(minPeriod(line));
        }
        if ( end == std::string_view::npos ) {
            break;
        }
        pos = end + 1;
    }

    return total;
}


[[nodiscard]] std::string strip(const std::string_view input) {
    std::string result {};
    result.reserve(input.size());
    
    for ( std::size_t i { 0ull }; i < input.size(); ++i ) {
        if ( input[i] != '\r' && input[i] != '\n' && input[i] != '\t' ) {
            result.push_back(input[i]);
        }
    }

    return result;
}


int main([[maybe_unused]] int argc, char* argv[]) {
    const auto exeDir   { std::filesystem::weakly_canonical(argv[0]).parent_path() };
    const auto fileName { exeDir / "input.txt" };
    const auto chars    { getChars(fileName) };
    if ( !chars ) {
        std::cerr << "Error opening " << fileName << "\n";
        return 1;
    }

    const auto part1{totalInstructions(*chars)};
    const auto part2{totalInstructions(strip(*chars)) };

    std::cout << part1 << "\n";
    std::cout << part2 << "\n";

    return 0;
}