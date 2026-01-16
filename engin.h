#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "grahh.h"
#include "parser.h"

class Engine {
public:
    void addExpression(const std::string& line);
    void validate();

private:
    Graph graph;
    std::unordered_map<std::string, std::vector<Token>> expressions;
    static std::string trim(const std::string& s);
};
