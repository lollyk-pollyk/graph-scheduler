#pragma once
#include <unordered_map>
#include <vector>
#include <string>

class Graph {
public:
    void addEdge(const std::string& from, const std::string& to);
    void checkCycles() const;

    const std::unordered_map<std::string, std::vector<std::string>>& edges() const;

private:
    std::unordered_map<std::string, std::vector<std::string>> adj;

    void dfs(const std::string& v,
        std::unordered_map<std::string, int>& color) const;
};
