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



enum class Op : std::uint8_t {
    Add,
    Sub
};

enum class Cond : std::uint8_t {
    None,
    Less,
    Greater
};

struct Instruction {
    std::int64_t x{};
    std::int64_t y{};
    Op           op{};
    Cond         cond{Cond::None};
};


[[nodiscard]] std::int64_t parseI64(std::string_view sv) noexcept {
    while ( !sv.empty() && (sv.front() == ' ' || sv.front() == '\t') ) {
        sv.remove_prefix(1ull);
    }
    while ( !sv.empty() && (sv.back() == ' ' || sv.back() == '\t') ) {
        sv.remove_suffix(1ull);
    }
    if ( !sv.empty() && sv.front() == '+' ) {
        sv.remove_prefix(1ull);
    }

    std::int64_t val{};
    std::from_chars(sv.data(), sv.data() + sv.size(), val);
    
    return val;
}



[[nodiscard]] std::vector<Instruction> parseProgram(std::string_view input) {
    std::vector<Instruction> program;
    std::size_t pos{};

    while ( pos < input.size() ) {
        std::size_t end{ input.find('\n', pos) };
        if ( end == std::string_view::npos ) {
            end = input.size();
        }

        std::string_view line{ input.substr(pos, end - pos) };
        pos = end + 1ull;

        while ( !line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t') ) {
            line.remove_suffix(1ull);
        }
        if ( line.empty() ) {
            continue;
        }
    
        Cond cond{ Cond::None };
        std::int64_t y{};

        const std::size_t ifPos{ line.find(" if ") };
        if ( ifPos != std::string_view::npos ) {
            std::string_view condComp{ line.substr(ifPos + 4ull) };
            line = line.substr(0ull, ifPos);

            if ( condComp.starts_with("acc < ") ) {
                cond = Cond::Less;
                condComp.remove_prefix(6ull);
            }
            else if ( condComp.starts_with("acc > ") ) {
                cond = Cond::Greater;
                condComp.remove_prefix(6ull);
            }

            y = parseI64(condComp);
        }

        Op op{ Op::Add };
        std::int64_t x{};
        if ( line.starts_with("acc = acc + ") ) {
            op = Op::Add;
            x = parseI64(line.substr(12ull));
        }
        else if ( line.starts_with("acc = ") && line.ends_with(" - acc") ) {
            op = Op::Sub;
            x = parseI64(line.substr(6ull, line.size() - 12ull));
        }

        program.push_back({
            .x{ x },
            .y{ y },
            .op{ op },
            .cond{ cond }
        });
    }

    return program;
}


[[nodiscard]] std::int64_t run(const std::vector<Instruction> &program, std::int64_t acc) noexcept {
    for ( const Instruction &instr : program ) {
        bool canRun{ true };
        switch ( instr.cond ) {
            case Cond::None:    canRun = true;            break;
            case Cond::Less:    canRun = (acc < instr.y); break;
            case Cond::Greater: canRun = (acc > instr.y); break;

            default: break;
        }

        if ( !canRun ) {
            continue;
        }

        switch ( instr.op ) {
            case Op::Add: acc += instr.x;      break;
            case Op::Sub: acc = instr.x - acc; break;

            default: break;
        }
    }

    return acc;
}



constexpr std::int64_t ITEM_NUMBER{ 2026 };

int main([[maybe_unused]] int argc, char *argv[]) {
    const auto exeDir{ std::filesystem::weakly_canonical(argv[0]).parent_path() };
    const auto fileName{ exeDir / "input.txt" };
    const auto chars{ getChars(fileName) };
    if ( !chars ) {
        std::cerr << "Error opening " << fileName << "\n";
        return 1;
    }

    const std::vector<Instruction> program{ parseProgram(*chars) };
    const auto part1{ run(program, ITEM_NUMBER) };

    std::cout << part1 << "\n";

    return 0;
}