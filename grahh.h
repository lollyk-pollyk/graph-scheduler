#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <stdexcept>

class Graph {
private:
    // adjacencyList[to] = список переменных, от которых зависит to
    std::unordered_map<std::string, std::vector<std::string>> adjacencyList;

public:
    Graph() = default;

    // Добавить ребро from -> to (from зависит от to)
    void addEdge(const std::string& from, const std::string& to);

    // Проверить на циклы
    void checkCycles() const;

    // Топологическая сортировка
    std::vector<std::string> topologicalSort() const;

    // Получить все вершины
    std::unordered_set<std::string> getAllVertices() const;

    // Получить все рёбра
    std::vector<std::pair<std::string, std::string>> getAllEdges() const;
};