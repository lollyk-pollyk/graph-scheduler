#include "engin.h"
#include "grahh.h"
#include "parser.h"
#include "ast.h"
#include <stdexcept>
#include <algorithm>
#include <iostream>
#include <cctype>
#include <stack>
#include "graph_sfml_visualizer.h"

// ========== КОНСТРУКТОР и ДЕСТРУКТОР ==========
Engine::Engine() {
    // graph автоматически инициализируется
}

Engine::~Engine() {
    // Явная реализация деструктора
}

// ========== ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ==========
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

// ========== ОСНОВНЫЕ МЕТОДЫ ==========
void Engine::addExpression(const std::string& line) {
    std::cout << "=== DEBUG addExpression ===" << std::endl;
    std::cout << "Line: '" << line << "'" << std::endl;

    auto pos = line.find('=');
    if (pos == std::string::npos) {
        throw std::runtime_error("Invalid expression: no '=' in: " + line);
    }

    std::string lhs = trim(line.substr(0, pos));
    std::string rhs = trim(line.substr(pos + 1));

    if (lhs.empty()) {
        throw std::runtime_error("Empty left-hand side");
    }

    std::cout << "LHS: '" << lhs << "' RHS: '" << rhs << "'" << std::endl;

    // Сохраняем оригинальное выражение
    originalExpressions[lhs] = rhs;
    std::cout << "Saved original expression: " << lhs << " = " << rhs << std::endl;

    try {
        // Токенизируем правую часть
        auto tokens = Parser::tokenize(rhs);

        std::cout << "Tokens: ";
        for (const auto& t : tokens) {
            std::cout << "[" << t.value << "] ";
        }
        std::cout << std::endl;

        // Конвертируем в RPN
        auto rpn = Parser::toRPN(tokens);

        std::cout << "RPN: ";
        for (const auto& t : rpn) {
            std::cout << t.value << " ";
        }
        std::cout << std::endl;

        // Извлекаем зависимости
        auto deps = Parser::extractDependencies(rpn);

        std::cout << "Dependencies: ";
        for (const auto& dep : deps) {
            std::cout << dep << " ";
        }
        std::cout << std::endl;

        // Сохраняем RPN
        expressions[lhs] = rpn;
        std::cout << "Saved RPN for " << lhs << std::endl;

        // Строим AST
        asts[lhs] = ASTBuilder::buildFromRPN(rpn);
        std::cout << "Built AST for " << lhs << std::endl;

        // Создаем ленивое значение
        lazyValues[lhs] = std::make_shared<LazyValue<int>>(
            [this, lhs]() {
                return this->computeVariableInternal(lhs);
            }
        );

        // === ФИКС: Если выражение не имеет зависимостей (константа), вычисляем сразу ===
        if (deps.empty() || (deps.size() == 1 && deps.find(lhs) != deps.end())) {
            try {
                int constValue = asts[lhs]->eval(*this);
                values[lhs] = constValue;
                // Предварительно вычисляем ленивое значение для констант
                lazyValues[lhs] = std::make_shared<LazyValue<int>>(
                    [constValue]() { return constValue; }
                );
                std::cout << "[CONST] Immediate evaluation: " << lhs << " = " << constValue << std::endl;
            }
            catch (const std::exception& e) {
                std::cout << "[INFO] Cannot evaluate " << lhs << " immediately: " << e.what() << std::endl;
            }
        }

        // Добавляем зависимости в граф
        for (const auto& dep : deps) {
            if (dep != lhs) {
                graph.addEdge(dep, lhs);
                std::cout << "Added edge: " << dep << " -> " << lhs << std::endl;
            }
        }

    }
    catch (const std::exception& e) {
        // Откатываем изменения при ошибке
        originalExpressions.erase(lhs);
        expressions.erase(lhs);
        asts.erase(lhs);
        values.erase(lhs);
        lazyValues.erase(lhs);
        throw std::runtime_error("Failed to parse expression '" + lhs + " = " + rhs + "': " + e.what());
    }

    std::cout << "=== END addExpression ===" << std::endl;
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
            std::cout << "Evaluated " << v << " = " << values[v] << std::endl;
        }
    }
}

// Ленивое вычисление всего графа
void Engine::evaluateLazy() {
    validate();
    auto order = graph.topologicalSort();

    // Для ленивых вычислений мы просто убеждаемся, что все значения могут быть вычислены
    // Но не вычисляем их до тех пор, пока они не понадобятся
    std::cout << "[LAZY] Graph validated, ready for lazy evaluation" << std::endl;
    std::cout << "[LAZY] Variables in dependency order:" << std::endl;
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

// Ленивое получение значения
int Engine::getValueLazy(const std::string& name) {
    auto lazyIt = lazyValues.find(name);
    if (lazyIt == lazyValues.end()) {
        // Если нет ленивого значения, проверяем обычное значение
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
    std::cout << "\n=== Computation Status ===" << std::endl;
    for (const auto& pair : originalExpressions) {
        const auto& name = pair.first;
        bool computed = isVariableComputed(name);
        std::cout << name << ": " << (computed ? "[COMPUTED]" : "[NOT COMPUTED]");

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
                std::cout << " [ERROR]";
            }
        }
        std::cout << std::endl;
    }
    std::cout << "=========================\n" << std::endl;
}

std::vector<std::string> Engine::getDependencies(const std::string& name) const {
    std::vector<std::string> result;
    auto edges = graph.getAllEdges();

    for (const auto& edge : edges) {
        if (edge.second == name) { // Если edge.to == name
            result.push_back(edge.first); // edge.from является зависимостью
        }
    }

    return result;
}

int Engine::computeVariableInternal(const std::string& name) {
    // Проверка на рекурсию
    if (inProgress[name]) {
        throw std::runtime_error("Cyclic dependency detected while computing " + name);
    }

    inProgress[name] = true;

    try {
        // Получаем зависимости
        auto deps = getDependencies(name);

        // Рекурсивно вычисляем зависимости
        for (const auto& dep : deps) {
            if (!isVariableComputed(dep)) {
                computeVariableInternal(dep);
            }
        }

        // Вычисляем текущую переменную
        auto it = asts.find(name);
        if (it == asts.end() || !it->second) {
            throw std::runtime_error("AST not found for variable: " + name);
        }

        int result = it->second->eval(*this);
        values[name] = result; // Кэшируем значение
        std::cout << "[LAZY] Computed " << name << " = " << result << std::endl;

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