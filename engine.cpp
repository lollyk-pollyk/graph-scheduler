#include "engin.h"
#include <stdexcept>
#include <algorithm>
#include <cctype>

static std::string ltrim(const std::string& s) {
    size_t i = 0;
    while (i < s.size() && std::isspace(s[i])) i++;
    return s.substr(i);
}

static std::string rtrim(const std::string& s) {
    size_t i = s.size();
    while (i > 0 && std::isspace(s[i - 1])) i--;
    return s.substr(0, i);
}

std::string Engine::trim(const std::string& s) {
    return rtrim(ltrim(s));
}


void Engine::addExpression(const std::string& line) {
    auto pos = line.find('=');
    if (pos == std::string::npos)
        throw std::runtime_error("Invalid expression: no '='");

    std::string lhs = trim(line.substr(0, pos));
    std::string rhs = trim(line.substr(pos + 1));

    if (lhs.empty())
        throw std::runtime_error("Empty left-hand side");


    auto tokens = Parser::tokenize(rhs);
    auto rpn = Parser::toRPN(tokens);
    auto deps = Parser::extractDependencies(rpn);


    expressions[lhs] = rpn;

    for (const auto& dep : deps) {
        if (dep != lhs) {
            graph.addEdge(dep, lhs);
        }
    }
}


void Engine::validate() {
    graph.checkCycles();
}
