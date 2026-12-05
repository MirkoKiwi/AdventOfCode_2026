#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_set>
#include <variant>
#include <vector>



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



// [A]: appends A to displayed value, if it was 0 replaces with A instead
// [*A]: multiplies the displayed value A times, if it was 0 leaves the value as 0
// [/A]: divides the displayed value by A rounded down
// [A->B]: replaces all instances of A in the displayed value with B
// [oct]: replaces the displayed value with the digits of its octal representation
// [bksp]: removes the rightmost digit of the displayed value


enum class ButtonType {
    Append,
    Mul,
    Div,
    Replace,
    Oct,
    Bksp
};

struct Button {
    ButtonType    type{};
    std::uint64_t val{};
    std::uint64_t pow10{};
    std::string   from{};
    std::string   to{};
};


[[nodiscard]] std::uint64_t parseU64(std::string_view sv) {
    std::uint64_t value{};
    std::from_chars(sv.data(), sv.data() + sv.size(), value);
    
    return value;
}


[[nodiscard]] std::vector<Button> parseButtons(std::string_view input) {
    std::vector<Button> buttons;
    std::size_t pos{ 0ull };

    while ( pos < input.size() ) {
        const std::size_t open  { input.find('[', pos) };
        if ( open == std::string_view::npos ) {
            break;
        }
        const std::size_t close { input.find(']', open + 1) };
        if ( close == std::string_view::npos ) {
            break;
        }

        const std::string_view token { input.substr(open + 1, close - open - 1) };
        if ( token == "oct" ) {
            buttons.push_back({.type{ ButtonType::Oct }});
        } 
        else if ( token == "bksp" ) {
            buttons.push_back({.type{ ButtonType::Bksp }});
        } 
        else if ( token.starts_with('*') ) {
            buttons.push_back({.type{ ButtonType::Mul }, .val{ parseU64(token.substr(1)) }});
        } 
        else if ( token.starts_with('/') ) {
            buttons.push_back({.type{ ButtonType::Div }, .val{ parseU64(token.substr(1)) }});
        } 
        else if ( const std::size_t arrow{ token.find("->") }; arrow != std::string_view::npos ) {
            buttons.push_back({
                .type { ButtonType::Replace },
                .from { std::string{token.substr(0, arrow)} },
                .to   { std::string{token.substr(arrow + 2)} }
            });
        } 
        else {
            std::uint64_t pow10{ 1ull };
            for ( std::size_t i { 0ull }; i < token.size(); ++i ) {
                pow10 *= 10ull;
            }
            buttons.push_back({
                .type  { ButtonType::Append },
                .val   { parseU64(token) },
                .pow10 { pow10 }
            });
        }

        pos = close + 1;
    }

    return buttons;
}


[[nodiscard]] std::uint64_t toOctalDigits(std::uint64_t n) {
    if ( n == 0ull ) {
        return 0ull;
    }
    std::uint64_t result{ 0ull };
    std::uint64_t place{ 1ull };
    
    while ( n > 0ull ) {
        result += (n % 8ull) * place;
        n /= 8ull;
        place *= 10ull;
    }

    return result;
}


[[nodiscard]] std::uint64_t replaceDigits(std::uint64_t n, std::string_view from, std::string_view to) {
    const std::string s{ std::to_string(n) };
    std::string out;
    out.reserve(s.size());

    std::size_t pos{ 0ull };
    while ( pos < s.size() ) {
        if ( !from.empty() && s.compare(pos, from.size(), from) == 0 ) {
            out.append(to);
            pos += from.size();
        } 
        else {
            out.push_back(s[pos]);
            ++pos;
        }
    }

    return parseU64(out);
}


[[nodiscard]] std::uint64_t pressButton(const Button &btn, std::uint64_t value) {
    switch ( btn.type ) {
        case ButtonType::Append:  return value * btn.pow10 + btn.val;
        case ButtonType::Mul:     return value * btn.val;
        case ButtonType::Div:     return (btn.val != 0ull) ? value / btn.val : value;
        case ButtonType::Replace: return replaceDigits(value, btn.from, btn.to);
        case ButtonType::Oct:     return toOctalDigits(value);
        case ButtonType::Bksp:    return value / 10ull;
    }

    return value;
}



[[nodiscard]] std::uint64_t getReachableSum(std::string_view input, std::optional<std::size_t> maxPresses, std::optional<std::uint64_t> maxVal) {
    const std::vector<Button> buttons{ parseButtons(input) };

    std::unordered_set<std::uint64_t> visited{ 0ull };
    std::vector<std::uint64_t> edge{ 0ull };

    for ( std::size_t step{ 0ull }; !edge.empty() && (!maxPresses || step < *maxPresses); ++step ) {
        std::vector<std::uint64_t> nextEdge;

        for ( const std::uint64_t val : edge ) {
            for ( const Button &btn : buttons ) {
                const std::uint64_t nextVal{ pressButton(btn, val) };

                if ( maxVal && nextVal > *maxVal ) {
                    continue;
                }
                
                if ( visited.insert(nextVal).second ) {
                    nextEdge.emplace_back(nextVal);
                }
            }
        }

        edge = std::move(nextEdge);
    }

    std::uint64_t sum{ 0ull };
    for ( const std::uint64_t val : visited ) {
        sum += val;
    }
    return sum;
}



constexpr std::size_t   MICROWAVE_PRESSES { 3ull };
constexpr std::uint64_t MICROWAVE_MAX_VAL { 9999ull };


int main([[maybe_unused]] int argc, char* argv[]) {
    const auto exeDir   { std::filesystem::weakly_canonical(argv[0]).parent_path() };
    const auto fileName { exeDir / "input.txt" };
    const auto chars    { getChars(fileName) };
    if ( !chars ) {
        std::cerr << "Error opening " << fileName << "\n";
        return 1;
    }

    const auto part1 { getReachableSum(*chars, MICROWAVE_PRESSES, std::nullopt) };
    const auto part2 { getReachableSum(*chars, std::nullopt, MICROWAVE_MAX_VAL) };

    std::cout << part1 << "\n";
    std::cout << part2 << "\n";

    return 0;
}