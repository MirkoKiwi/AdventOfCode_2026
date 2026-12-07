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
#include <unordered_map>
#include <vector>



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




struct Point {
    std::int64_t x{};
    std::int64_t y{};
};

enum class InstructionType {
    At,
    Offset,
    Between
};

struct Instruction {
    InstructionType   type{};
    Point            point{};
    std::string_view a{};
    std::string_view b{};
};



[[nodiscard]] std::int64_t parseI64(std::string_view sv) {
    if ( !sv.empty() && sv.front() == '+' ) {
        sv.remove_prefix(1);
    }

    std::int64_t value{};
    std::from_chars(sv.data(), sv.data() + sv.size(), value);
    
    return value;
}

[[nodiscard]] Point parsePoint(std::string_view sv) {
    const std::size_t comma{sv.find(',')};
    
    return {
        .x{parseI64(sv.substr(0, comma))},
        .y{parseI64(sv.substr(comma + 1))}
    };
}


[[nodiscard]] std::unordered_map<std::string_view, Instruction> parseInstructions(const std::string_view input) {
    std::unordered_map<std::string_view, Instruction> instructions;

    std::size_t pos{};
    while ( pos < input.size() ) {
        std::size_t end{ input.find('\n', pos) };
        if ( end == std::string_view::npos ) {
            end = input.size();
        }

        std::string_view line{ input.substr(pos, end - pos) };
        pos = end + 1;

        while ( !line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t') ) {
            line.remove_suffix(1);
        }
        if ( line.empty() ) {
            continue;
        }

        const std::size_t isPos{ line.find(" is ") };
        if ( isPos == std::string_view::npos ) {
            continue;
        }

        const std::string_view name{ line.substr(0, isPos) };
        const std::string_view rhs{ line.substr(isPos + 4) };

        if ( rhs.starts_with("at ") ) {
            instructions.emplace(name, Instruction{
                .type{ InstructionType::At },
                .point{ parsePoint(rhs.substr(3)) }
            });
        } 
        else if ( rhs.starts_with("between ") ) {
            const std::string_view rest{ rhs.substr(8) };
            const std::size_t andPos{ rest.find(" and ") };
            
            instructions.emplace(name, Instruction{
                .type{ InstructionType::Between },
                .a{ rest.substr(0, andPos) },
                .b{ rest.substr(andPos + 5) }
            });
        } 
        else {
            const std::size_t fromPos{ rhs.find(" from ") };
            
            instructions.emplace(name, Instruction{
                .type{InstructionType::Offset},
                .point{parsePoint(rhs.substr(0, fromPos))},
                .a{rhs.substr(fromPos + 6)}
            });
        }
    }

    return instructions;
}


[[nodiscard]] Point solve(
    std::string_view name,
    const std::unordered_map<std::string_view, Instruction> &instructions,
    std::unordered_map<std::string_view, Point> &cache
) {
    if ( const auto it{ cache.find(name) }; it != cache.end() ) {
        return it->second;
    }

    const Instruction &instruction{ instructions.at(name)};
    Point result{};

    switch (instruction.type) {
        case InstructionType::At: {
            result = instruction.point;
            break;
        }
        case InstructionType::Offset: {
            const Point base{ solve(instruction.a, instructions, cache) };
            
            result = {.x{base.x + instruction.point.x}, .y{base.y + instruction.point.y}};
            
            break;
        }
        case InstructionType::Between: {
            const Point p1{ solve(instruction.a, instructions, cache) };
            const Point p2{ solve(instruction.b, instructions, cache) };

            result = {.x{(p1.x + p2.x) / 2}, .y{(p1.y + p2.y) / 2}};
            
            break;
        }
    }

    cache.emplace(name, result);
    return result;
}



constexpr std::string_view ITEM_TO_FIND{ "SHOVEL" };


int main([[maybe_unused]] int argc, char* argv[]) {
    const auto exeDir{ std::filesystem::weakly_canonical(argv[0]).parent_path() };
    const auto fileName{ exeDir / "input.txt" };
    const auto chars{ getChars(fileName) };
    if ( !chars ) {
        std::cerr << "Error opening " << fileName << "\n";
        return 1;
    }

    const auto instructions{ parseInstructions(*chars) };
    std::unordered_map<std::string_view, Point> cache;

    const auto part1{ solve(ITEM_TO_FIND, instructions, cache) };
    // const auto part2{  };

    std::cout << part1.x << "," << part1.y << "\n";
    // std::cout << part2 << "\n";

    return 0;
}