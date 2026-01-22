#include "grahh.h"
#include <algorithm>
#include <stack>
#include <iostream>
#include <functional>  
#include <map>

void Graph::addEdge(const std::string& from, const std::string& to) {
    adjacencyList[to].push_back(from);
}

void Graph::checkCycles() const {
    std::unordered_map<std::string, int> color; // 0 - белый, 1 - серый, 2 - чёрный

    std::function<void(const std::string&)> dfs = [&](const std::string& v) {
        color[v] = 1; // Серый

        auto it = adjacencyList.find(v);
        if (it != adjacencyList.end()) {
            for (const auto& neighbor : it->second) {
                if (color[neighbor] == 0) {
                    dfs(neighbor);
                }
                else if (color[neighbor] == 1) {
                    throw std::runtime_error("Cycle detected involving: " + v);
                }
            }
        }

        color[v] = 2; // Чёрный
        };

    // Запускаем DFS от всех вершин
    for (const auto& pair : adjacencyList) {
        const std::string& vertex = pair.first;
        if (color[vertex] == 0) {
            dfs(vertex);
        }
    }
}

std::vector<std::string> Graph::topologicalSort() const {
    std::unordered_map<std::string, int> color;
    std::vector<std::string> result;

    std::function<void(const std::string&)> dfs = [&](const std::string& v) {
        color[v] = 1;

        auto it = adjacencyList.find(v);
        if (it != adjacencyList.end()) {
            for (const auto& neighbor : it->second) {
                if (color[neighbor] == 0) {
                    dfs(neighbor);
                }
            }
        }

        result.push_back(v);
        };

    for (const auto& pair : adjacencyList) {
        const std::string& vertex = pair.first;
        if (color[vertex] == 0) {
            dfs(vertex);
        }
    }

    std::reverse(result.begin(), result.end());
    return result;
}

std::unordered_set<std::string> Graph::getAllVertices() const {
    std::unordered_set<std::string> vertices;

    // Добавляем все вершины из adjacencyList
    for (const auto& pair : adjacencyList) {
        const std::string& vertex = pair.first;
        vertices.insert(vertex);

        // Также добавляем вершины, которые могут быть только в зависимостях
        for (const auto& dep : pair.second) {
            vertices.insert(dep);
        }
    }

    return vertices;
}

std::vector<std::pair<std::string, std::string>> Graph::getAllEdges() const {
    std::vector<std::pair<std::string, std::string>> edges;

    for (const auto& pair : adjacencyList) {
        const std::string& to = pair.first;
        for (const auto& from : pair.second) {
            edges.push_back(std::make_pair(from, to)); // from -> to
        }
    }

    return edges;
}