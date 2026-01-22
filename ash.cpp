#include "ast.h"
#include "engin.h"
#include "parser.h"
#include <stack>
#include <stdexcept>
#include <iostream>


// Реализация Number
Number::Number(int v) : value(v) {}

int Number::eval(Engine&) const {
    std::cout << "AST Number::eval: returning " << value << std::endl;
    return value;
}

void Number::collectVars(std::unordered_set<std::string>&) const {
    // Ничего не делаем
}

// Реализация Variable
Variable::Variable(const std::string& n) : name(n) {}

int Variable::eval(Engine& engine) const {
    std::cout << "AST Variable::eval: requesting value for '" << name << "'" << std::endl;
    int value = engine.getValue(name);
    std::cout << "AST Variable::eval: got value " << value << " for '" << name << "'" << std::endl;
    return value;
}

void Variable::collectVars(std::unordered_set<std::string>& vars) const {
    vars.insert(name);
}

// Реализация BinaryOp
BinaryOp::BinaryOp(char o, std::unique_ptr<Expr> l, std::unique_ptr<Expr> r)
    : op(o), left(std::move(l)), right(std::move(r)) {
}

int BinaryOp::eval(Engine& engine) const {
    int leftVal = left->eval(engine);
    int rightVal = right->eval(engine);

    switch (op) {
    case '+': return leftVal + rightVal;
    case '-': return leftVal - rightVal;
    case '*': return leftVal * rightVal;
    case '/':
        if (rightVal == 0) {
            throw std::runtime_error("Division by zero");
        }
        return leftVal / rightVal;
    default:
        throw std::runtime_error("Unknown operator: " + std::string(1, op));
    }
}

void BinaryOp::collectVars(std::unordered_set<std::string>& vars) const {
    left->collectVars(vars);
    right->collectVars(vars);
}

// Реализация UnaryOp
UnaryOp::UnaryOp(char o, std::unique_ptr<Expr> expr)
    : op(o), operand(std::move(expr)) {
}

int UnaryOp::eval(Engine& engine) const {
    int val = operand->eval(engine);
    switch (op) {
    case '-': return -val;
    default:
        throw std::runtime_error("Unknown unary operator: " + std::string(1, op));
    }
}

void UnaryOp::collectVars(std::unordered_set<std::string>& vars) const {
    operand->collectVars(vars);
}

// Реализация ASTBuilder
std::unique_ptr<Expr> ASTBuilder::buildFromRPN(const std::vector<Token>& rpn) {
    std::stack<std::unique_ptr<Expr>> stack;

    for (const auto& token : rpn) {
        if (token.type == TokenType::Number) {
            stack.push(std::unique_ptr<Number>(new Number(std::stoi(token.value))));
        }
        else if (token.type == TokenType::Identifier) {
            stack.push(std::unique_ptr<Variable>(new Variable(token.value)));
        }
        else if (token.type == TokenType::UnaryMinus) {
            if (stack.empty()) {
                throw std::runtime_error("Invalid RPN expression: unary minus without operand");
            }

            auto operand = std::move(stack.top());
            stack.pop();

            // Обрабатываем несколько унарных минусов подряд
            if (auto* unary = dynamic_cast<UnaryOp*>(operand.get())) {
                if (unary->op == '-') {
                    // -(-x) = x, просто возвращаем внутренний операнд
                    stack.push(std::move(unary->operand));
                    continue;
                }
            }

            // Если операнд - число, вычисляем сразу
            if (auto* num = dynamic_cast<Number*>(operand.get())) {
                stack.push(std::unique_ptr<Number>(new Number(-num->value)));
                continue;
            }

            // Обычный унарный минус
            stack.push(std::unique_ptr<UnaryOp>(new UnaryOp('-', std::move(operand))));
        }
        else if (token.type == TokenType::Operator) {
            if (stack.size() < 2) {
                throw std::runtime_error("Invalid RPN expression: binary operator needs two operands");
            }

            auto right = std::move(stack.top());
            stack.pop();
            auto left = std::move(stack.top());
            stack.pop();

            // Оптимизация: если оба операнда - числа, вычисляем сразу
            auto* leftNum = dynamic_cast<Number*>(left.get());
            auto* rightNum = dynamic_cast<Number*>(right.get());

            if (leftNum && rightNum) {
                int leftVal = leftNum->value;
                int rightVal = rightNum->value;
                int result;

                switch (token.value[0]) {
                case '+': result = leftVal + rightVal; break;
                case '-': result = leftVal - rightVal; break;
                case '*': result = leftVal * rightVal; break;
                case '/':
                    if (rightVal == 0) throw std::runtime_error("Division by zero");
                    result = leftVal / rightVal;
                    break;
                default: throw std::runtime_error("Unknown operator");
                }

                stack.push(std::unique_ptr<Number>(new Number(result)));
            }
            else {
                stack.push(std::unique_ptr<BinaryOp>(
                    new BinaryOp(token.value[0], std::move(left), std::move(right))
                ));
            }
        }
    }

    if (stack.size() != 1) {
        throw std::runtime_error("Invalid RPN expression: stack has " +
            std::to_string(stack.size()) + " elements, expected 1");
    }

    return std::move(stack.top());
}