#include "parser.h"
#include <stack>
#include <cctype>
#include <stdexcept>

static int priority(const std::string& op) {
    if (op == "+" || op == "-") return 1;
    if (op == "*" || op == "/") return 2;
    return 0;
}



std::vector<Token> Parser::tokenize(const std::string& expr) {
    std::vector<Token> tokens;

    for (size_t i = 0; i < expr.size();) {
        if (isspace(expr[i])) {
            ++i;
            continue;
        }

        if (isdigit(expr[i])) {
            std::string num;
            while (i < expr.size() && isdigit(expr[i])) {
                num += expr[i++];
            }
            tokens.push_back({ TokenType::Number, num });
            continue;
        }


        if (isalpha(expr[i])) {
            std::string id;
            while (i < expr.size() && (isalnum(expr[i]) || expr[i] == '_')) {
                id += expr[i++];
            }
            tokens.push_back({ TokenType::Identifier, id });
            continue;
        }


        char c = expr[i++];
        if (c == '+' || c == '-' || c == '*' || c == '/') {
            tokens.push_back({ TokenType::Operator, std::string(1, c) });
        }
        else if (c == '(') {
            tokens.push_back({ TokenType::LeftParen, "(" });
        }
        else if (c == ')') {
            tokens.push_back({ TokenType::RightParen, ")" });
        }
        else {
            throw std::runtime_error("Unknown character in expression");
        }
    }

    return tokens;
}



std::vector<Token> Parser::toRPN(const std::vector<Token>& tokens) {
    std::vector<Token> output;
    std::stack<Token> ops;

    for (const auto& t : tokens) {
        if (t.type == TokenType::Number || t.type == TokenType::Identifier) {
            output.push_back(t);
        }
        else if (t.type == TokenType::Operator) {
            while (!ops.empty() &&
                ops.top().type == TokenType::Operator &&
                priority(ops.top().value) >= priority(t.value)) {
                output.push_back(ops.top());
                ops.pop();
            }
            ops.push(t);
        }
        else if (t.type == TokenType::LeftParen) {
            ops.push(t);
        }
        else if (t.type == TokenType::RightParen) {
            while (!ops.empty() && ops.top().type != TokenType::LeftParen) {
                output.push_back(ops.top());
                ops.pop();
            }
            if (ops.empty())
                throw std::runtime_error("Mismatched parentheses");
            ops.pop(); 
        }
    }

    while (!ops.empty()) {
        if (ops.top().type == TokenType::LeftParen)
            throw std::runtime_error("Mismatched parentheses");
        output.push_back(ops.top());
        ops.pop();
    }

    return output;
}


std::set<std::string> Parser::extractDependencies(const std::vector<Token>& rpn) {
    std::set<std::string> deps;

    for (const auto& t : rpn) {
        if (t.type == TokenType::Identifier) {
            deps.insert(t.value);
        }
    }

    return deps;
}
