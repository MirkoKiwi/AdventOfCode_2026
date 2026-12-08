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
#include <cmath>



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


[[nodiscard]] std::unordered_map<std::string_view, std::vector<Instruction>> parseInstructions(const std::string_view input) {
    std::unordered_map<std::string_view, std::vector<Instruction>> instructions;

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
            instructions[name].push_back(Instruction{
                .type{ InstructionType::At },
                .point{ parsePoint(rhs.substr(3)) }
            });
        } 
        else if ( rhs.starts_with("between ") ) {
            const std::string_view rest{ rhs.substr(8) };
            const std::size_t andPos{ rest.find(" and ") };
            
            instructions[name].push_back(Instruction{
                .type{ InstructionType::Between },
                .a{ rest.substr(0, andPos) },
                .b{ rest.substr(andPos + 5) }
            });
        } 
        else {
            const std::size_t fromPos{ rhs.find(" from ") };
            
            instructions[name].push_back(Instruction{
                .type{ InstructionType::Offset },
                .point{ parsePoint(rhs.substr(0, fromPos)) },
                .a{ rhs.substr(fromPos + 6) }
            });
        }
    }

    return instructions;
}


[[nodiscard]] Point solve(
    std::string_view name,
    const std::unordered_map<std::string_view, std::vector<Instruction>> &instructions,
    std::unordered_map<std::string_view, Point> &cache
) {
    if ( const auto it{ cache.find(name) }; it != cache.end() ) {
        return it->second;
    }

    std::unordered_map<std::string_view, std::vector<std::string_view>> adj;
    for ( const auto &[lhs, list] : instructions ) {
        for ( const Instruction &inst : list ) {
            if ( inst.type == InstructionType::Offset ) {
                adj[lhs].emplace_back(inst.a);
                adj[inst.a].emplace_back(lhs);
            } 
            else if ( inst.type == InstructionType::Between ) {
                adj[lhs].emplace_back(inst.a);
                adj[inst.a].emplace_back(lhs);
                adj[lhs].emplace_back(inst.b);
                adj[inst.b].emplace_back(lhs);
            }
        }
    }

    std::unordered_map<std::string_view, std::size_t> varToCol;
    std::vector<std::string_view> vars;

    varToCol.emplace(name, 0ull);
    vars.emplace_back(name);

    for ( std::size_t head{}; head < vars.size(); ++head ) {
        const std::string_view u{ vars[head] };
        if ( const auto it{ adj.find(u) }; it != adj.end() ) {
            for ( const std::string_view v : it->second ) {
                if ( varToCol.emplace(v, vars.size()).second ) {
                    vars.emplace_back(v);
                }
            }
        }
    }

    const std::size_t numVars{ vars.size() };
    std::vector<std::vector<long double>> mat;

    for ( const std::string_view var : vars ) {
        const auto it{ instructions.find(var) };
        if ( it == instructions.end() ) {
            continue;
        }
        for ( const Instruction &inst : it->second ) {
            std::vector<long double> row(numVars + 2ull, 0.0L);

            switch ( inst.type ) {
                case InstructionType::At:
                    row[varToCol[var]] += 1.0L;
                    row[numVars]        = static_cast<long double>(inst.point.x);
                    row[numVars + 1ull] = static_cast<long double>(inst.point.y);
                    break;
                case InstructionType::Offset:
                    row[varToCol[var]]    += 1.0L;
                    row[varToCol[inst.a]] -= 1.0L;
                    row[numVars]           = static_cast<long double>(inst.point.x);
                    row[numVars + 1ull]    = static_cast<long double>(inst.point.y);
                    break;
                case InstructionType::Between:
                    row[varToCol[var]]    += 2.0L;
                    row[varToCol[inst.a]] -= 1.0L;
                    row[varToCol[inst.b]] -= 1.0L;
                    break;
            }

            mat.emplace_back(std::move(row));
        }
    }

    const std::size_t numRows{ mat.size() };
    const std::size_t targetCol{ varToCol[name] };
    std::size_t targetPivotRow{ numRows };
    std::size_t pivotRow{};

    for ( std::size_t col{}; col < numVars && pivotRow < numRows; ++col ) {
        std::size_t best{ pivotRow };
        for ( std::size_t r{ pivotRow + 1ull }; r < numRows; ++r ) {
            if ( std::abs(mat[r][col]) > std::abs(mat[best][col]) ) {
                best = r;
            }
        }
        if ( std::abs(mat[best][col]) < 1e-12L ) {
            continue;
        }

        std::swap(mat[pivotRow], mat[best]);

        const long double invPivot{ 1.0L / mat[pivotRow][col] };
        std::vector<std::size_t> nzCols;
        for ( std::size_t c{}; c < numVars + 2ull; ++c ) {
            mat[pivotRow][c] *= invPivot;
            if ( std::abs(mat[pivotRow][c]) > 1e-15L ) {
                nzCols.push_back(c);
            } 
            else {
                mat[pivotRow][c] = 0.0L;
            }
        }
        mat[pivotRow][col] = 1.0L;

        for ( std::size_t r{}; r < numRows; ++r ) {
            if ( r == pivotRow ) {
                continue;
            }
            const long double factor{ mat[r][col] };
            if ( std::abs(factor) < 1e-15L ) {
                continue;
            }
            for ( const std::size_t c : nzCols ) {
                mat[r][c] -= factor * mat[pivotRow][c];
            }
            mat[r][col] = 0.0L;
        }

        if ( col == targetCol ) {
            targetPivotRow = pivotRow;
        }
        ++pivotRow;
    }

    if ( targetPivotRow == numRows ) {
        return {};
    }

    const Point result{
        .x{ std::llround(mat[targetPivotRow][numVars]) },
        .y{ std::llround(mat[targetPivotRow][numVars + 1ull]) }
    };
    cache.emplace(name, result);

    return result;
}



namespace Items {
    constexpr std::string_view SHOVEL{ "SHOVEL" };
    constexpr std::string_view X{ "X" };
}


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

    const auto part1{ solve(Items::SHOVEL, instructions, cache) };
    const auto part2{ solve(Items::X, instructions, cache) };

    std::cout << part1.x << "," << part1.y << "\n";
    std::cout << part2.x << "," << part2.y << "\n";

    return 0;
}