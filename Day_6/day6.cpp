#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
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




struct Graph {
    std::vector<std::string> names{};
    std::vector<std::vector<std::size_t>> adj{};
    std::unordered_map<std::string_view, std::size_t> nameToId{};
};

struct Point {
    std::int64_t x{};
    std::int64_t y{};
};




[[nodiscard]] std::size_t getId(Graph &graph, std::string_view name) {
    if ( const auto it{ graph.nameToId.find(name) }; it != graph.nameToId.end() ) {
        return it->second;
    }

    const std::size_t id{ graph.names.size() };
    
    graph.nameToId.emplace(name, id);
    graph.names.emplace_back(name);
    graph.adj.emplace_back();
    
    return id;
}

void addEdge(Graph &graph, std::size_t u, std::size_t v) {
    if ( u == v ) {
        return;
    }
    if ( std::find(graph.adj[u].begin(), graph.adj[u].end(), v) == graph.adj[u].end() ) {
        graph.adj[u].emplace_back(v);
        graph.adj[v].emplace_back(u);
    }
}

[[nodiscard]] Graph parseGraph(std::string_view input) {
    Graph graph;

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

        const std::size_t dash{ line.find('-') };
        if ( dash == std::string_view::npos ) {
            continue;
        }

        const std::size_t u{ getId(graph, line.substr(0, dash)) };
        std::string_view rest{ line.substr(dash + 1) };

        while ( !rest.empty() ) {
            const std::size_t comma{ rest.find(',') };
            const std::string_view neighbor{
                comma == std::string_view::npos ? rest : rest.substr(0, comma)
            };
            addEdge(graph, u, getId(graph, neighbor));

            if ( comma == std::string_view::npos ) {
                break;
            }
            rest.remove_prefix(comma + 1);
        }
    }

    return graph;
}

[[nodiscard]] std::string findMiddleLight(const Graph& graph) {
    const std::size_t n{ graph.adj.size() };
    std::vector<bool> visited(n, false);
    std::vector<std::size_t> edge;

    for ( std::size_t i{}; i < n; ++i ) {
        if ( graph.adj[i].size() < 4ull ) {
            visited[i] = true;
            edge.emplace_back(i);
        }
    }

    while (!edge.empty()) {
        std::vector<std::size_t> nextEdge;
        
        for ( const std::size_t u : edge ) {
            for ( const std::size_t v : graph.adj[u] ) {
                if ( !visited[v] ) {
                    visited[v] = true;
                    nextEdge.emplace_back(v);
                }
            }
        }
        if ( nextEdge.empty() ) {
            return graph.names[edge.front()];
        }

        edge = std::move(nextEdge);
    }

    return "";
}




[[nodiscard]] std::vector<Point> buildGridCoords(const Graph &graph) {
    const std::size_t n{ graph.adj.size() };
    std::vector<Point> coords(n);
    std::vector<bool> assigned(n, false);

    std::size_t corner{ n };
    for ( std::size_t i{}; i < n; ++i ) {
        if ( graph.adj[i].size() == 2ull ) {
            corner = i;
            break;
        }
    }
    if ( corner == n ) {
        return coords;
    }

    std::vector<std::size_t> prevRow;
    
    assigned[corner] = true;
    coords[corner] = {0, 0};
    prevRow.emplace_back(corner);

    std::size_t curr{graph.adj[corner][0]};
    assigned[curr] = true;
    coords[curr] = {1, 0};
    prevRow.emplace_back(curr);

    while ( graph.adj[curr].size() == 3ull ) {
        for ( const std::size_t next : graph.adj[curr] ) {
            if ( !assigned[next] && graph.adj[next].size() <= 3ull ) {
                assigned[next] = true;
                coords[next] = {static_cast<std::int64_t>(prevRow.size()), 0};
                prevRow.emplace_back(next);
                curr = next;
                break;
            }
        }
    }

    const std::size_t width{ prevRow.size() };
    for ( std::size_t y{ 1ull }; y < width; ++y ) {
        std::vector<std::size_t> row;
        row.reserve(width);

        for ( std::size_t x{}; x < width; ++x ) {
            for ( const std::size_t next : graph.adj[prevRow[x]] ) {
                if ( !assigned[next] ) {
                    assigned[next] = true;
                    coords[next] = {static_cast<std::int64_t>(x), static_cast<std::int64_t>(y)};
                    row.emplace_back(next);
                    break;
                }
            }
        }

        prevRow = std::move(row);
    }

    return coords;
}


[[nodiscard]] std::string findLightCoords(const Graph &graph, std::string_view targetName) {
    const auto coords{ buildGridCoords(graph) };

    const Point g1{ coords[graph.nameToId.at("1")] };
    const Point g2{ coords[graph.nameToId.at("2")] };
    const Point g3{ coords[graph.nameToId.at("3")] };
    const Point gt{ coords[graph.nameToId.at(targetName)] };

    constexpr Point p1{47, 30};
    constexpr Point p2{29, 59};
    constexpr Point p3{56, 35};

    const std::int64_t ux{ g2.x - g1.x };
    const std::int64_t uy{ g2.y - g1.y };
    const std::int64_t vx{ g3.x - g1.x };
    const std::int64_t vy{ g3.y - g1.y };
    const std::int64_t wx{ gt.x - g1.x };
    const std::int64_t wy{ gt.y - g1.y };

    const std::int64_t det{ ux * vy - uy * vx };
    const std::int64_t alphaNum{ wx * vy - wy * vx };
    const std::int64_t betaNum{ ux * wy - uy * wx };

    const std::int64_t x{ p1.x + (alphaNum * (p2.x - p1.x) + betaNum * (p3.x - p1.x)) / det };
    const std::int64_t y{ p1.y + (alphaNum * (p2.y - p1.y) + betaNum * (p3.y - p1.y)) / det };

    return std::to_string(x) + "," + std::to_string(y);
}




int main([[maybe_unused]] int argc, char* argv[]) {
    const auto exeDir{ std::filesystem::weakly_canonical(argv[0]).parent_path() };
    const auto fileName{ exeDir / "input.txt" };
    const auto chars{ getChars(fileName) };
    if ( !chars ) {
        std::cerr << "Error opening " << fileName << "\n";
        return 1;
    }

    const Graph graph{ parseGraph(*chars) };
    const auto part1{ findMiddleLight(graph) };
    const auto part2{ findLightCoords(graph, "2026") };

    std::cout << part1 << "\n";
    std::cout << part2 << "\n";

    return 0;
}