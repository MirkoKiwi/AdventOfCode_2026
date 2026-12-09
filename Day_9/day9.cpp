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
#include <array>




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





struct Board {
    std::size_t                   rows{};
    std::size_t                   cols{};
    std::vector<std::string_view> grid{};
    std::vector<std::int8_t>      edges{};
    std::vector<std::uint8_t>     inQueue{};
    std::vector<std::size_t>      queue{};
};


[[nodiscard]] inline std::size_t hIdx(const Board& board, std::size_t row, std::size_t col) noexcept {
    return row * (board.cols + 1ull) + col;
}

[[nodiscard]] inline std::size_t vIdx(const Board& board, std::size_t row, std::size_t col) noexcept {
    return board.rows * (board.cols + 1ull) + row * board.cols + col;
}


void enqueueCell(Board &board, std::size_t row, std::size_t col) {
    if ( board.grid[row][col] == '#' ) {
        return;
    }
    const std::size_t idx{ row * board.cols + col };
    if ( !board.inQueue[idx] ) {
        board.inQueue[idx] = 1u;
        board.queue.emplace_back(idx);
    }
}

void enqueueEdgeNeighbors(Board &board, std::size_t edge) {
    const std::size_t hCount{ board.rows * (board.cols + 1ull)};
    if ( edge < hCount ) {
        const std::size_t row{ edge / (board.cols + 1ull) };
        const std::size_t col{ edge % (board.cols + 1ull) };
        if ( col > 0ull ) {
            enqueueCell(board, row, col - 1ull);
        }
        if ( col < board.cols ) {
            enqueueCell(board, row, col);
        }
    } 
    else {
        const std::size_t vEdge{ edge - hCount };
        const std::size_t row{ vEdge / board.cols };
        const std::size_t col{ vEdge % board.cols };
        if ( row > 0ull ) {
            enqueueCell(board, row - 1ull, col);
        }
        if ( row < board.rows ) {
            enqueueCell(board, row, col);
        }
    }
}


struct LinkUndo {
    std::size_t u{};
    std::size_t v{};
    std::size_t a{};
    std::size_t b{};
    std::size_t oldEndA{};
    std::size_t oldEndB{};
    std::size_t oldLenA{};
    std::size_t oldLenB{};
    bool        closedLoop{};
};

struct LoopState {
    bool                       active{};
    std::size_t                totalTraces{};
    std::vector<std::uint8_t>  deg{};
    std::vector<std::size_t>   otherEnd{};
    std::vector<std::size_t>   compLen{};
    std::vector<std::size_t>   edgePath{};
    std::vector<LinkUndo>      linkPath{};
};


[[nodiscard]] bool linkCells(LoopState &state, std::size_t u, std::size_t v) {
    if ( state.deg[u] >= 2u || state.deg[v] >= 2u ) {
        return false;
    }

    const std::size_t a{ state.otherEnd[u] };
    const std::size_t b{ state.otherEnd[v] };
    const bool closedLoop{ a == v };

    if ( closedLoop && state.compLen[u] < state.totalTraces ) {
        return false;
    }

    state.linkPath.push_back({
        .u{ u },
        .v{ v },
        .a{ a },
        .b{ b },
        .oldEndA{ state.otherEnd[a] },
        .oldEndB{ state.otherEnd[b] },
        .oldLenA{ state.compLen[a] },
        .oldLenB{ state.compLen[b] },
        .closedLoop{ closedLoop }
    });

    ++state.deg[u];
    ++state.deg[v];

    if ( !closedLoop ) {
        const std::size_t mergedLen{ state.compLen[a] + state.compLen[b] };
        state.otherEnd[a] = b;
        state.otherEnd[b] = a;
        state.compLen[a]  = mergedLen;
        state.compLen[b]  = mergedLen;
    }

    return true;
}

[[nodiscard]] bool linkEdge(LoopState &state, const Board &board, std::size_t edge) {
    const std::size_t hCount{ board.rows * (board.cols + 1ull) };
    if ( edge < hCount ) {
        const std::size_t row{ edge / (board.cols + 1ull) };
        const std::size_t col{ edge % (board.cols + 1ull) };
        if ( col == 0ull || col == board.cols ) {
            return false;
        }

        return linkCells(state, row * board.cols + (col - 1ull), row * board.cols + col);
    }

    const std::size_t vEdge{ edge - hCount };
    const std::size_t row{ vEdge / board.cols };
    const std::size_t col{ vEdge % board.cols };
    if ( row == 0ull || row == board.rows ) {
        return false;
    }

    return linkCells(state, (row - 1ull) * board.cols + col, row * board.cols + col);
}

void undoTo(Board &board, LoopState &state, std::size_t edgeMark, std::size_t linkMark) {
    while ( state.linkPath.size() > linkMark ) {
        const LinkUndo undo{ state.linkPath.back() };
        state.linkPath.pop_back();

        --state.deg[undo.u];
        --state.deg[undo.v];
        if ( !undo.closedLoop ) {
            state.otherEnd[undo.a] = undo.oldEndA;
            state.otherEnd[undo.b] = undo.oldEndB;
            state.compLen[undo.a]  = undo.oldLenA;
            state.compLen[undo.b]  = undo.oldLenB;
        }
    }

    while ( state.edgePath.size() > edgeMark ) {
        const std::size_t edge{ state.edgePath.back() };
        state.edgePath.pop_back();
        board.edges[edge] = -1;
    }
}



[[nodiscard]] bool propagate(Board &board, LoopState &state) {
    for ( std::size_t head{}; head < board.queue.size(); ++head ) {
        const std::size_t idx{ board.queue[head] };
        board.inQueue[idx] = 0u;

        const std::size_t row{ idx / board.cols };
        const std::size_t col{ idx % board.cols };
        if ( board.grid[row][col] == '#' ) {
            continue;
        }

        const std::array<std::size_t, 4u> edgeIdx{
            vIdx(board, row, col),
            vIdx(board, row + 1ull, col),
            hIdx(board, row, col),
            hIdx(board, row, col + 1ull)
        };

        std::int64_t ones{};
        std::int64_t unknowns{};
        for ( const std::size_t ei : edgeIdx ) {
            if ( board.edges[ei] == 1 ) {
                ++ones;
            }
            else if ( board.edges[ei] == -1 ) {
                ++unknowns;
            }
        }

        if ( state.active && (ones > 2 || ones + unknowns < 2) ) {
            for ( std::size_t i{ head + 1ull }; i < board.queue.size(); ++i ) {
                board.inQueue[board.queue[i]] = 0u;
            }
            board.queue.clear();

            return false;
        }

        if ( unknowns > 0 && (ones == 2 || ones + unknowns == 2) ) {
            const std::int8_t fill{ static_cast<std::int8_t>(ones == 2 ? 0 : 1) };
            for ( const std::size_t ei : edgeIdx ) {
                if ( board.edges[ei] == -1 ) {
                    board.edges[ei] = fill;
                    if ( state.active ) {
                        state.edgePath.emplace_back(ei);
                        if ( fill == 1 && !linkEdge(state, board, ei) ) {
                            for ( std::size_t i{ head + 1ull }; i < board.queue.size(); ++i ) {
                                board.inQueue[board.queue[i]] = 0u;
                            }
                            board.queue.clear();
                            return false;
                        }
                    }
                    enqueueEdgeNeighbors(board, ei);
                }
            }
        }
    }

    board.queue.clear();
    return true;
}

void propagate(Board &board) {
    LoopState unused{};
    (void)propagate(board, unused);
}


/*  ???
[[nodiscard]] bool testEdge(Board &board, std::size_t edge, std::int8_t val, std::vector<std::size_t> &path) {
    path.clear();
    board.edges[edge] = val;
    path.emplace_back(edge);
    enqueueEdgeNeighbors(board, edge);

    const bool ok{ propagate(board, &path )};
    for ( const std::size_t changed : path ) {
        board.edges[changed] = -1;
    }

    return ok;
}
*/

void setTileEdges(Board& board, std::size_t row, std::size_t col, std::int8_t up, std::int8_t down, std::int8_t left, std::int8_t right) {
    board.edges[vIdx(board, row, col)]        = up;
    board.edges[vIdx(board, row + 1ull, col)] = down;
    board.edges[hIdx(board, row, col)]        = left;
    board.edges[hIdx(board, row, col + 1ull)] = right;
}


[[nodiscard]] Board parseGrid(std::string_view input) {
    Board board;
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
        if ( !line.empty() ) {
            board.grid.emplace_back(line);
        }
    }

    if ( board.grid.empty() ) {
        return board;
    }

    board.rows = board.grid.size();
    board.cols = board.grid[0].size();

    const std::size_t totalEdges{ board.rows * (board.cols + 1ull) + (board.rows + 1ull) * board.cols };

    board.edges.assign(totalEdges, -1);
    board.inQueue.assign(board.rows * board.cols, 0u);

    for ( std::size_t row{}; row < board.rows; ++row ) {
        board.edges[hIdx(board, row, 0ull)]       = 0;
        board.edges[hIdx(board, row, board.cols)] = 0;
    }
    for ( std::size_t col{}; col < board.cols; ++col ) {
        board.edges[vIdx(board, 0ull, col)]       = 0;
        board.edges[vIdx(board, board.rows, col)] = 0;
    }

    for ( std::size_t row{}; row < board.rows; ++row ) {
        for ( std::size_t col{}; col < board.cols; ++col ) {
            switch ( board.grid[row][col] ) {
                case '#': setTileEdges(board, row, col, 0, 0, 0, 0); break;
                case '|': setTileEdges(board, row, col, 1, 1, 0, 0); break;
                case '-': setTileEdges(board, row, col, 0, 0, 1, 1); break;
                case 'F': setTileEdges(board, row, col, 0, 1, 0, 1); break;
                case '7': setTileEdges(board, row, col, 0, 1, 1, 0); break;
                case 'L': setTileEdges(board, row, col, 1, 0, 0, 1); break;
                case 'J': setTileEdges(board, row, col, 1, 0, 1, 0); break;
                
                default:  enqueueCell(board, row, col);              break;
            }
        }
    }

    return board;
}


[[nodiscard]] std::uint64_t tileBaseTime(std::int8_t up, std::int8_t down, std::int8_t left, std::int8_t right) noexcept {
    if ( up < 0 || down < 0 || left < 0 || right < 0 ) {
        return 0ull;
    }

    const int mask{ (up << 3) | (down << 2) | (left << 1) | right };
    switch ( mask ) {
        case 0b1100: return 2ull;   // |
        case 0b0011: return 3ull;   // -
        case 0b0101: return 5ull;   // F
        case 0b0110: return 7ull;   // 7
        case 0b1001: return 11ull;  // L
        case 0b1010: return 13ull;  // J
        
        default:     return 0ull;
    }
}


[[nodiscard]] std::size_t pickBranch(const Board &board) noexcept {
    std::size_t bestEdge{ board.edges.size() };
    std::int64_t bestUnknowns{ 5 };

    for ( std::size_t row{}; row < board.rows; ++row ) {
        for ( std::size_t col{}; col < board.cols; ++col ) {
            if ( board.grid[row][col] == '#' ) {
                continue;
            }

            const std::array<std::size_t, 4u> edgeIdx{
                vIdx(board, row, col),
                vIdx(board, row + 1ull, col),
                hIdx(board, row, col),
                hIdx(board, row, col + 1ull)
            };

            std::int64_t unknowns{};
            std::size_t firstUnknown{ board.edges.size() };
            for ( const std::size_t ei : edgeIdx ) {
                if ( board.edges[ei] == -1 ) {
                    if ( firstUnknown == board.edges.size() ) {
                        firstUnknown = ei;
                    }
                    ++unknowns;
                }
            }

            if ( unknowns == 2 ) {
                return firstUnknown;
            }
            if ( unknowns > 0 && unknowns < bestUnknowns ) {
                bestUnknowns = unknowns;
                bestEdge = firstUnknown;
            }
        }
    }

    return bestEdge;
}


[[nodiscard]] bool dfs(Board &board, LoopState &state) {
    const std::size_t edge{ pickBranch(board) };
    if ( edge == board.edges.size() ) {
        return true;
    }

    for ( const std::int8_t val : {std::int8_t{1}, std::int8_t{0}} ) {
        const std::size_t edgeMark{ state.edgePath.size() };
        const std::size_t linkMark{ state.linkPath.size() };

        board.edges[edge] = val;
        state.edgePath.emplace_back(edge);

        bool ok{ val == 0 || linkEdge(state, board, edge) };
        if ( ok ) {
            enqueueEdgeNeighbors(board, edge);
            ok = propagate(board, state);
        }

        if ( ok && dfs(board, state) ) {
            return true;
        }

        undoTo(board, state, edgeMark, linkMark);
    }

    return false;
}


[[nodiscard]] std::uint64_t getPrintTime(Board &board, bool fullCircuit = false) {
    if ( board.rows == 0ull || board.cols == 0ull ) {
        return 0ull;
    }

    if ( !fullCircuit ) {
        propagate(board);
    }
    else {
        const std::size_t cellCount{ board.rows * board.cols };
        LoopState state;
        state.active = true;
        state.deg.assign(cellCount, 0u);
        state.otherEnd.resize(cellCount);
        state.compLen.assign(cellCount, 1ull);

        for ( std::size_t i{}; i < cellCount; ++i ) {
            state.otherEnd[i] = i;
            if ( board.grid[i / board.cols][i % board.cols] != '#' ) {
                ++state.totalTraces;
            }
        }

        for ( std::size_t edge{}; edge < board.edges.size(); ++edge ) {
            if ( board.edges[edge] == 1 && !linkEdge(state, board, edge) ) {
                return 0ull;
            }
        }

        if ( !dfs(board, state) ) {
            return 0ull;
        }
    }

    std::uint64_t total{};
    for ( std::size_t row{}; row < board.rows; ++row ) {
        for ( std::size_t col{}; col < board.cols; ++col ) {
            if ( board.grid[row][col] == '#' ) {
                continue;
            }

            const std::uint64_t base{tileBaseTime(
                board.edges[vIdx(board, row, col)],
                board.edges[vIdx(board, row + 1ull, col)],
                board.edges[hIdx(board, row, col)],
                board.edges[hIdx(board, row, col + 1ull)]
            )};
            const std::uint64_t factor{ 1ull + row + 1000ull * col };

            total += base * factor;
        }
    }

    return total;
}





int main([[maybe_unused]] int argc, char *argv[]) {
    const auto exeDir{ std::filesystem::weakly_canonical(argv[0]).parent_path() };
    const auto fileName{ exeDir / "input.txt" };
    const auto chars{ getChars(fileName) };
    if ( !chars ) {
        std::cerr << "Error opening " << fileName << "\n";
        return 1;
    }

    Board board{parseGrid(*chars)};

    const auto part1{ getPrintTime(board) };
    const auto part2{ getPrintTime(board, true) };

    std::cout << part1 << "\n";
    std::cout << part2 << "\n";

    return 0;
}