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
#include <queue>
#include <span>
#include <unordered_map>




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




constexpr std::int64_t INF{ LLONG_MAX };


struct Point {
    std::size_t x{};
    std::size_t y{};
};

struct Grid {
    std::size_t                   rows{};
    std::size_t                   cols{};
    std::vector<std::string_view> grid{};
    std::vector<Point>            robots{};
    std::vector<Point>            shelters{};
};



static inline void flush(Grid &current, std::vector<Grid> &grid) {
    if ( !current.grid.empty() ) {
        current.rows = current.grid.size();
        current.cols = current.grid[0].size();

        grid.emplace_back(std::move(current));
        current = Grid{};
    }
}

[[nodiscard]] std::vector<Grid> parseGrid(std::string_view input) {
    std::vector<Grid> grid;
    Grid current;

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
            flush(current, grid);
            continue;
        }

        const std::size_t row{ current.grid.size() };
        for ( std::size_t col{}; col < line.size(); ++col ) {
            if ( line[col] == '@' ) {
                current.robots.emplace_back(row, col);
            }
            else if ( line[col] == 'S' ) {
                current.shelters.emplace_back(row, col);
            }
        }
        current.grid.emplace_back(line);
    }

    flush(current, grid);
    return grid;
}


[[nodiscard]] std::uint64_t hungarian(const std::vector<std::int64_t> &cost, std::size_t n, std::size_t m) {
    std::vector<std::int64_t> u( n + 1ull, 0 );
    std::vector<std::int64_t> v( m + 1ull, 0 );
    std::vector<std::size_t>  p( m + 1ull, 0ull );
    std::vector<std::size_t>  way( m + 1ull, 0ull );
    std::vector<std::int64_t> minv( m + 1ull, INF );
    std::vector<std::uint8_t> used( m + 1ull, 0u );

    for ( std::size_t i{ 1ull }; i <= n; ++i ) {
        p[0] = i;
        std::size_t j0{ 0ull };
        std::fill(minv.begin(), minv.end(), INF);
        std::fill(used.begin(), used.end(), 0u);

        do {
            used[j0] = 1u;
            const std::size_t i0{ p[j0] };
            std::int64_t delta{ INF };
            std::size_t j1{ 0ull };

            for ( std::size_t j{ 1ull }; j <= m; ++j ) {
                if ( !used[j] ) {
                    const std::int64_t c{ cost[i0 * (m + 1ull) + j] };
                    if ( c < INF ) {
                        const std::int64_t cur{ c - u[i0] - v[j] };
                        if ( cur < minv[j] ) {
                            minv[j] = cur;
                            way[j]  = j0;
                        }
                    }
                    if ( minv[j] < delta ) {
                        delta = minv[j];
                        j1    = j;
                    }
                }
            }

            for ( std::size_t j{}; j <= m; ++j ) {
                if ( used[j] ) {
                    u[p[j]] += delta;
                    v[j]    -= delta;
                }
                else if ( minv[j] < INF ) {
                    minv[j] -= delta;
                }
            }

            j0 = j1;
        } while ( p[j0] != 0ull );

        do {
            const std::size_t j1{ way[j0] };
            p[j0] = p[j1];
            j0    = j1;
        } while ( j0 != 0ull );
    }

    std::uint64_t total{};
    for ( std::size_t j{ 1ull }; j <= m; ++j ) {
        if ( p[j] != 0ull ) {
            total += static_cast<std::uint64_t>(cost[p[j] * (m + 1ull) + j]);
        }
    }

    return total;
}


void bfs(const Grid &grid, std::span<const Point> sources, std::vector<std::int64_t> &gridDist, std::vector<Point> &queue) {
    auto enqueueNeighbor = [&](std::size_t nr, std::size_t nc, std::int64_t nextDist) {
        if ( grid.grid[nr][nc] == '#' ) {
            return;
        }
        const std::size_t nIdx{ nr * grid.cols + nc };
        if ( gridDist[nIdx] == -1 ) {
            gridDist[nIdx] = nextDist;
            queue.emplace_back(nr, nc);
        }
    };

    for ( const Point &s : sources ) {
        enqueueNeighbor(s.x, s.y, 0ll);
    }

    for ( std::size_t head{}; head < queue.size(); ++head ) {
        const Point cur{ queue[head] };
        const std::int64_t nextDist{ gridDist[cur.x * grid.cols + cur.y] + 1 };

        if ( cur.x > 0ull ) {
            enqueueNeighbor(cur.x - 1ull, cur.y, nextDist);
        }
        if ( cur.x + 1ull < grid.rows ) {
            enqueueNeighbor(cur.x + 1ull, cur.y, nextDist);
        }
        if ( cur.y > 0ull ) {
            enqueueNeighbor(cur.x, cur.y - 1ull, nextDist);
        }
        if ( cur.y + 1ull < grid.cols ) {
            enqueueNeighbor(cur.x, cur.y + 1ull, nextDist);
        }
    }
}


[[nodiscard]] std::uint64_t minGridInstructions(const Grid &grid) {
    const std::size_t n{ grid.robots.size() };
    const std::size_t m{ grid.shelters.size() };
    if ( n == 0ull ) {
        return 0ull;
    }

    const std::size_t totalCells{ grid.rows * grid.cols };
    std::vector<std::int64_t> gridDist(totalCells, -1);
    std::vector<Point> queue;
    queue.reserve(totalCells);

    std::vector<std::int64_t> cost((n + 1ull) * (m + 1ull), INF);

    for ( std::size_t i{}; i < n; ++i ) {
        const Point start{ grid.robots[i] };
        bfs(grid, std::span<const Point>{&start, 1ull}, gridDist, queue);

        for ( std::size_t j{}; j < m; ++j ) {
            const Point s{ grid.shelters[j] };
            const std::int64_t d{ gridDist[s.x * grid.cols + s.y] };
            if ( d >= 0 ) {
                cost[(i + 1ull) * (m + 1ull) + (j + 1ull)] = d;
            }
        }

        for ( const Point visited : queue ) {
            gridDist[visited.x * grid.cols + visited.y] = -1;
        }
        queue.clear();
    }

    return hungarian(cost, n, m);
}




[[nodiscard]] std::uint64_t minBroadcastInstructions(const Grid &grid) {
    const std::size_t n{ grid.robots.size() };
    if ( n == 0ull ) {
        return 0ull;
    }

    const std::size_t totalCells{ grid.rows * grid.cols };
    std::vector<std::int64_t> gridDist(totalCells, -1);
    std::vector<Point> queue;
    queue.reserve(totalCells);
    bfs(grid, grid.shelters, gridDist, queue);

    std::vector<std::uint16_t> nextCell(totalCells * 4ull);
    for ( std::size_t r{}; r < grid.rows; ++r ) {
        for ( std::size_t c{}; c < grid.cols; ++c ) {
            const std::size_t idx{ r * grid.cols + c };
            const std::uint16_t self{ static_cast<std::uint16_t>(idx) };
            nextCell[idx * 4ull + 0ull] = (r > 0ull && grid.grid[r - 1ull][c] != '#')
                ? static_cast<std::uint16_t>(idx - grid.cols) : self;
            nextCell[idx * 4ull + 1ull] = (r + 1ull < grid.rows && grid.grid[r + 1ull][c] != '#')
                ? static_cast<std::uint16_t>(idx + grid.cols) : self;
            nextCell[idx * 4ull + 2ull] = (c > 0ull && grid.grid[r][c - 1ull] != '#')
                ? static_cast<std::uint16_t>(idx - 1ull) : self;
            nextCell[idx * 4ull + 3ull] = (c + 1ull < grid.cols && grid.grid[r][c + 1ull] != '#')
                ? static_cast<std::uint16_t>(idx + 1ull) : self;
        }
    }

    std::u16string start(n, u'\0');
    for ( std::size_t i{}; i < n; ++i ) {
        start[i] = static_cast<char16_t>(grid.robots[i].x * grid.cols + grid.robots[i].y);
    }
    std::sort(start.begin(), start.end());

    auto evalHeuristic = [&](const std::u16string &s, std::uint32_t &maxH, std::uint32_t &sumH) -> bool {
        maxH = 0u;
        sumH = 0u;
        for ( const char16_t cell : s ) {
            const std::int64_t d{ gridDist[static_cast<std::size_t>(cell)] };
            if ( d < 0 ) {
                return false;
            }
            const std::uint32_t ud{ static_cast<std::uint32_t>(d) };
            maxH = std::max(maxH, ud);
            sumH += ud;
        }
        return true;
    };

    std::uint32_t rootMaxH{};
    std::uint32_t rootSumH{};
    if ( !evalHeuristic(start, rootMaxH, rootSumH) || rootSumH == 0u ) {
        return 0ull;
    }

    struct StateNode {
        std::uint32_t  f{};
        std::uint32_t  g{};
        std::uint32_t  sumH{};
        std::u16string state{};

        bool operator>(const StateNode &o) const noexcept {
            if ( f != o.f ) {
                return f > o.f;
            }
            if ( g != o.g ) {
                return g < o.g;
            }
            return sumH > o.sumH;
        }
    };

    std::unordered_map<std::u16string, std::uint32_t> bestG;
    bestG.emplace(start, 0u);

    std::priority_queue<StateNode, std::vector<StateNode>, std::greater<StateNode>> pq;
    pq.push({rootMaxH, 0u, rootSumH, start});

    std::u16string nxt(n, u'\0');
    std::vector<std::uint8_t> stay(n);

    while ( !pq.empty() ) {
        const StateNode top{ pq.top() };
        pq.pop();

        if ( top.g != bestG[top.state] ) {
            continue;
        }
        if ( top.sumH == 0u ) {
            return top.g;
        }

        const std::uint32_t nextG{ top.g + 1u };
        for ( std::size_t d{}; d < 4ull; ++d ) {
            for ( std::size_t i{}; i < n; ++i ) {
                const std::uint16_t curCell{ static_cast<std::uint16_t>(top.state[i]) };
                const std::uint16_t cand{ nextCell[static_cast<std::size_t>(curCell) * 4ull + d] };
                
                nxt[i]  = static_cast<char16_t>(cand);
                stay[i] = static_cast<std::uint8_t>(cand == curCell ? 1u : 0u);
            }

            bool changed{ true };
            while ( changed ) {
                changed = false;
                for ( std::size_t i{}; i < n; ++i ) {
                    if ( !stay[i] ) {
                        for ( std::size_t j{}; j < n; ++j ) {
                            if ( stay[j] && nxt[i] == top.state[j] ) {
                                stay[i] = 1u;
                                nxt[i]  = top.state[i];
                                changed = true;
                                
                                break;
                            }
                        }
                    }
                }
            }

            std::sort(nxt.begin(), nxt.end());
            if ( nxt == top.state ) {
                continue;
            }

            std::uint32_t h{};
            std::uint32_t sumH{};
            if ( !evalHeuristic(nxt, h, sumH) ) {
                continue;
            }

            const auto [it, inserted]{ bestG.try_emplace(nxt, nextG) };
            if ( inserted || nextG < it->second ) {
                it->second = nextG;
                pq.push({nextG + h, nextG, sumH, nxt});
            }
        }
    }

    return 0ull;
}






int main([[maybe_unused]] int argc, char *argv[]) {
    const auto exeDir{ std::filesystem::weakly_canonical(argv[0]).parent_path() };
    const auto fileName{ exeDir / "input.txt" };
    const auto chars{ getChars(fileName) };
    if ( !chars ) {
        std::cerr << "Error opening " << fileName << "\n";
        return 1;
    }

    const std::vector<Grid> grid{ parseGrid(*chars) };

    auto part1{ 1ull };
    auto part2{ 1ull };
    for ( const Grid &g : grid ) {
        part1 *= minGridInstructions(g);
        part2 *= minBroadcastInstructions(g);
    }

    std::cout << part1 << "\n";
    std::cout << part2 << "\n";

    return 0;
}