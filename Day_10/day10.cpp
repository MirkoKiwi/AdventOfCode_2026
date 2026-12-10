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

    for ( std::size_t i{}; i < n; ++i ) {
        const Point start{ grid.robots[i] };
        gridDist[start.x * grid.cols + start.y] = 0;
        queue.emplace_back(start);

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
    for ( const Grid &g : grid ) {
        part1 *= minGridInstructions(g);
    }
    // const auto part2{  };

    std::cout << part1 << "\n";
    // std::cout << part2 << "\n";

    return 0;
}