#include "grahh.h"
#include <stdexcept>

void Graph::addEdge(const std::string& from, const std::string& to) {
    adj[from].push_back(to);
}

const std::unordered_map<std::string, std::vector<std::string>>&
Graph::edges() const {
    return adj;
}

void Graph::checkCycles() const {
    std::unordered_map<std::string, int> color;

    // Инициализация всех вершин
    for (const auto& pair : adj) {
        const std::string& v = pair.first;
        const std::vector<std::string>& tos = pair.second;

        color[v] = 0;
        for (const auto& to : tos) {
            if (!color.count(to))
                color[to] = 0;
        }
    }

    for (const auto& pair : color) {
        const std::string& v = pair.first;
        if (color[v] == 0)
            dfs(v, color);
    }
}

void Graph::dfs(const std::string& v,
    std::unordered_map<std::string, int>& color) const {
    color[v] = 1; // visiting

    if (adj.count(v)) {
        const auto& tos = adj.at(v);
        for (const auto& to : tos) {
            if (color[to] == 1)
                throw std::runtime_error("Cycle detected involving " + to);
            if (color[to] == 0)
                dfs(to, color);
        }
    }