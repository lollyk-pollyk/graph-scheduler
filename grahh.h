#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <stdexcept>

class Graph {
private:
    std::unordered_map<std::string, std::vector<std::string>> adjacencyList;

public:
    Graph() = default;
    void addEdge(const std::string& from, const std::string& to);
    void checkCycles() const;
    std::vector<std::string> topologicalSort() const;
    std::unordered_set<std::string> getAllVertices() const;
    std::vector<std::pair<std::string, std::string>> getAllEdges() const;
};