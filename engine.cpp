#include "engin.h"
#include "grahh.h"
#include "parser.h"
#include "ast.h"
#include <stdexcept>
#include <algorithm>
#include <iostream>
#include <cctype>
#include <stack>
#include <fstream>
#include "graph_sfml_visualizer.h"


Engine::Engine(){};

Engine::~Engine(){};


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
    if (pos == std::string::npos) {
        throw std::runtime_error("Invalid expression: no '=' in: " + line);
    }

    std::string lhs = trim(line.substr(0, pos));
    std::string rhs = trim(line.substr(pos + 1));

    if (lhs.empty()) {
        throw std::runtime_error("Empty left-hand side");
    }


    if (originalExpressions.find(lhs) != originalExpressions.end()) {
        throw std::runtime_error("Variable '" + lhs + "' already exists. Use updateExpression() instead.");
    }


    
    originalExpressions[lhs] = rhs;

    try {
        auto tokens = Parser::tokenize(rhs);

        auto rpn = Parser::toRPN(tokens);

        auto deps = Parser::extractDependencies(rpn);

        expressions[lhs] = rpn;

        asts[lhs] = ASTBuilder::buildFromRPN(rpn);


        lazyValues[lhs] = std::make_shared<LazyValue<int>>(
            [this, lhs]() {
                return this->computeVariableInternal(lhs);
            }
        );

        if (deps.empty() || (deps.size() == 1 && deps.find(lhs) != deps.end())) {
            try {
                int constValue = asts[lhs]->eval(*this);
                values[lhs] = constValue;
                lazyValues[lhs] = std::make_shared<LazyValue<int>>(
                    [constValue]() { return constValue; }
                );
                
            }
            catch (const std::exception& e) {
                std::cout << "[INFO] Cannot evaluate " << lhs << " immediately: " << e.what() << std::endl;
            }
        }

        for (const auto& dep : deps) {
            if (dep != lhs) {
                graph.addEdge(dep, lhs);
            }
        }

    }
    catch (const std::exception& e) {
        originalExpressions.erase(lhs);
        expressions.erase(lhs);
        asts.erase(lhs);
        values.erase(lhs);
        lazyValues.erase(lhs);
        throw std::runtime_error("Failed to parse expression '" + lhs + " = " + rhs + "': " + e.what());
    }

}

void Engine::validate() {
    graph.checkCycles();
}

void Engine::evaluate() {
    validate();
    auto order = graph.topologicalSort();

    for (const auto& v : order) {
        auto it = asts.find(v);
        if (it != asts.end() && it->second) {
            values[v] = it->second->eval(*this);
        }
    }
}


void Engine::evaluateLazy() {
    validate();
    auto order = graph.topologicalSort();
    for (const auto& v : order) {
        std::cout << "  " << v << std::endl;
    }
}

int Engine::getValue(const std::string& name) {
    auto it = values.find(name);
    if (it == values.end())
        throw std::runtime_error("Unknown variable: " + name);
    return it->second;
}

int Engine::getValueLazy(const std::string& name) {
    auto lazyIt = lazyValues.find(name);
    if (lazyIt == lazyValues.end()) {
        auto it = values.find(name);
        if (it == values.end())
            throw std::runtime_error("Unknown variable: " + name);
        return it->second;
    }

    return lazyIt->second->get();
}

bool Engine::isVariableComputed(const std::string& name) const {
    auto lazyIt = lazyValues.find(name);
    if (lazyIt == lazyValues.end()) {
        return values.find(name) != values.end();
    }
    return lazyIt->second->isComputed();
}

void Engine::computeVariable(const std::string& name) {
    auto lazyIt = lazyValues.find(name);
    if (lazyIt == lazyValues.end()) {
        throw std::runtime_error("Unknown variable: " + name);
    }

    lazyIt->second->get();
}

void Engine::resetVariable(const std::string& name) {
    auto lazyIt = lazyValues.find(name);
    if (lazyIt != lazyValues.end()) {
        lazyIt->second->reset();
    }

    values.erase(name);
}

void Engine::resetAllComputations() {
    for (auto& pair : lazyValues) {
        pair.second->reset();
    }
    values.clear();
    inProgress.clear();
}

void Engine::printComputationStatus() const {
    for (const auto& pair : originalExpressions) {
        const auto& name = pair.first;
        bool computed = isVariableComputed(name);

        if (computed) {
            try {
                if (auto lazyIt = lazyValues.find(name); lazyIt != lazyValues.end() && lazyIt->second->isComputed()) {
                    std::cout << " = " << lazyIt->second->get();
                }
                else if (auto valIt = values.find(name); valIt != values.end()) {
                    std::cout << " = " << valIt->second;
                }
            }
            catch (...) {
                std::cout << " ERROR";
            }
        }
        std::cout << std::endl;
    }
}

std::vector<std::string> Engine::getDependencies(const std::string& name) const {
    std::vector<std::string> result;
    auto edges = graph.getAllEdges();

    for (const auto& edge : edges) {
        if (edge.second == name) {
            result.push_back(edge.first); 
        }
    }

    return result;
}

int Engine::computeVariableInternal(const std::string& name) {
    if (inProgress[name]) {
        throw std::runtime_error("Cyclic dependency detected while computing " + name);
    }

    inProgress[name] = true;

    try {
        auto deps = getDependencies(name);
        for (const auto& dep : deps) {
            if (!isVariableComputed(dep)) {
                computeVariableInternal(dep);
            }
        }

        auto it = asts.find(name);
        if (it == asts.end() || !it->second) {
            throw std::runtime_error("AST not found for variable: " + name);
        }

        int result = it->second->eval(*this);
        values[name] = result; 

        inProgress[name] = false;
        return result;

    }
    catch (...) {
        inProgress[name] = false;
        throw;
    }
}

void Engine::clear() {
    graph = Graph();
    expressions.clear();
    originalExpressions.clear();
    asts.clear();
    values.clear();
    lazyValues.clear();
    inProgress.clear();
}

void Engine::visualizeGraphSFML() {
    try {
        GraphSFMLVisualizer visualizer(graph, values, originalExpressions, *this);
        visualizer.run();
    }
    catch (const std::exception& e) {
        std::cerr << "SFML Visualization error: " << e.what() << std::endl;
        std::cerr << "Make sure SFML is properly installed!\n";
    }
}

bool Engine::hasVariable(const std::string& name) const {
    return originalExpressions.find(name) != originalExpressions.end();
}


void Engine::updateExpression(const std::string& line) {

    auto pos = line.find('=');
    if (pos == std::string::npos) {
        throw std::runtime_error("Invalid expression: no '=' in: " + line);
    }

    std::string lhs = trim(line.substr(0, pos));
    std::string rhs = trim(line.substr(pos + 1));

    if (lhs.empty()) {
        throw std::runtime_error("Empty left-hand side");
    }

    if (!hasVariable(lhs)) {
        addExpression(line);
        return;
    }


    std::vector<std::string> dependentVars;
    for (const auto& pair : expressions) {
        const std::string& varName = pair.first;
        if (varName == lhs) continue;  

        auto deps = Parser::extractDependencies(pair.second);
        if (deps.find(lhs) != deps.end()) {
            dependentVars.push_back(varName);
        }
    }

    for (const auto& varName : dependentVars) {

        expressions.erase(varName);
        originalExpressions.erase(varName);
        asts.erase(varName);
        values.erase(varName);
        lazyValues.erase(varName);
        inProgress.erase(varName);
    }

    expressions.erase(lhs);
    asts.erase(lhs);
    values.erase(lhs);
    lazyValues.erase(lhs);
    inProgress.erase(lhs);

    Graph newGraph;

    originalExpressions[lhs] = rhs;

    try {

        auto tokens = Parser::tokenize(rhs);
        auto rpn = Parser::toRPN(tokens);
        auto newDeps = Parser::extractDependencies(rpn);

        expressions[lhs] = rpn;
        asts[lhs] = ASTBuilder::buildFromRPN(rpn);


        for (const auto& dep : newDeps) {
            if (dep != lhs) {
                if (hasVariable(dep)) {
                    newGraph.addEdge(dep, lhs);
                    std::cout << "Added edge (new): " << dep << " -> " << lhs << std::endl;
                }
            }
        }

        for (const auto& pair : expressions) {
            const std::string& varName = pair.first;
            if (varName == lhs) continue; 


            bool wasDependent = false;
            for (const auto& depVar : dependentVars) {
                if (varName == depVar) {
                    wasDependent = true;
                    break;
                }
            }
            if (wasDependent) continue;


            auto varDeps = Parser::extractDependencies(pair.second);
            for (const auto& dep : varDeps) {
                if (dep != varName) {
                    if (hasVariable(dep)) {
                        newGraph.addEdge(dep, varName);
                    }
                }
            }
        }

        graph = std::move(newGraph);

        lazyValues[lhs] = std::make_shared<LazyValue<int>>(
            [this, lhs]() {
                return this->computeVariableInternal(lhs);
            }
        );

        if (newDeps.empty() || (newDeps.size() == 1 && newDeps.find(lhs) != newDeps.end())) {
            try {
                int constValue = asts[lhs]->eval(*this);
                values[lhs] = constValue;
                lazyValues[lhs] = std::make_shared<LazyValue<int>>(
                    [constValue]() { return constValue; }
                );
                
            }
            catch (...) {
            }
        }


    }
    catch (const std::exception& e) {
        originalExpressions.erase(lhs);
        expressions.erase(lhs);
        asts.erase(lhs);
        values.erase(lhs);
        lazyValues.erase(lhs);
        throw std::runtime_error("Failed to update expression '" + lhs + " = " + rhs + "': " + e.what());
    }

}


void Engine::addExpressionsFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }

    std::string line;
    int lineNum = 0;

    while (std::getline(file, line)) {
        lineNum++;

        if (line.empty() || line[0] == '#') {
            continue;
        }

        size_t commentPos = line.find('#');
        if (commentPos != std::string::npos) {
            line = line.substr(0, commentPos);
        }

        line.erase(0, line.find_first_not_of(" \t"));
        line.erase(line.find_last_not_of(" \t") + 1);

        if (line.empty()) continue;

        try {
            addExpression(line);
        }
        catch (const std::exception& e) {
            throw std::runtime_error("Error on line " + std::to_string(lineNum) +
                ": " + std::string(e.what()));
        }
    }

    file.close();
}