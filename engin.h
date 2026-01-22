#pragma once
#include <string>
#include <memory>
#include <unordered_map>
#include <vector>
#include "grahh.h"
#include "lazy.h"


class Graph;


#include "ast.h"

class Engine {
public:
    Engine();
    ~Engine();

    const std::unordered_map<std::string, std::string>& getOriginalExpressions() const {
        return originalExpressions;
    }

    void addExpression(const std::string& line);
    void validate();
    void evaluate();
    void evaluateLazy(); 
    int getValue(const std::string& name);
    int getValueLazy(const std::string& name); 
    void visualizeGraphSFML();
    void clear();
    bool isVariableComputed(const std::string& name) const;
    void computeVariable(const std::string& name);
    void resetVariable(const std::string& name);
    void resetAllComputations();
    void addExpressionsFromFile(const std::string& filename);
    void updateExpression(const std::string& line);
    bool hasVariable(const std::string& name) const;
    void printComputationStatus() const;

private:
    Graph graph;
    std::unordered_map<std::string, std::vector<Token>> expressions;
    std::unordered_map<std::string, std::string> originalExpressions;
    std::unordered_map<std::string, std::unique_ptr<Expr>> asts;
    std::unordered_map<std::string, int> values;
    std::unordered_map<std::string, std::shared_ptr<LazyValue<int>>> lazyValues;
    std::unordered_map<std::string, bool> inProgress;


    std::vector<std::string> getDependencies(const std::string& name) const;
    int computeVariableInternal(const std::string& name);

    static std::string trim(const std::string& s);

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;
};