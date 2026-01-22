#include "parser.h"
#include <stack>
#include <cctype>
#include <stdexcept>
#include <iostream>

static int precedence(const std::string& op) {
    if (op == "u-") return 3;       
    if (op == "*" || op == "/") return 2;
    if (op == "+" || op == "-") return 1;
    return 0;
}

std::vector<Token> Parser::tokenize(const std::string& expr) {
    std::vector<Token> tokens;

    for (size_t i = 0; i < expr.size(); ++i) {
        char c = expr[i];

        if (isspace(c)) continue;

        if (isdigit(c)) {
            std::string num;
            while (i < expr.size() && isdigit(expr[i])) {
                num += expr[i++];
            }
            i--; 
            tokens.push_back({ TokenType::Number, num });
            continue;
        }

        if (isalpha(c) || c == '_') {
            std::string id;
            while (i < expr.size() && (isalnum(expr[i]) || expr[i] == '_')) {
                id += expr[i++];
            }
            i--;
            tokens.push_back({ TokenType::Identifier, id });
            continue;
        }


        if (c == '(') {
            tokens.push_back({ TokenType::LeftParen, "(" });
            continue;
        }

        if (c == ')') {
            tokens.push_back({ TokenType::RightParen, ")" });
            continue;
        }


        if (c == '+' || c == '-' || c == '*' || c == '/') {
            if (c == '-') {
                bool isUnaryMinus = false;

                if (tokens.empty()) {
                    isUnaryMinus = true;
                }
                else {
                    const Token& last = tokens.back();
                    
                    if (last.type == TokenType::Operator ||
                        last.type == TokenType::LeftParen ||
                        last.type == TokenType::UnaryMinus) {
                        isUnaryMinus = true;
                    }
                }

                if (isUnaryMinus) {
                    tokens.push_back({ TokenType::UnaryMinus, "u-" });
                }
                else {
                    tokens.push_back({ TokenType::Operator, "-" });
                }
            }
            else {
                tokens.push_back({ TokenType::Operator, std::string(1, c) });
            }
            continue;
        }

        throw std::runtime_error("Unknown character: " + std::string(1, c));
    }

    for (const auto& t : tokens) std::cout << t.value << " ";
    std::cout << std::endl;

    return tokens;
}

std::vector<Token> Parser::toRPN(const std::vector<Token>& tokens) {
    std::vector<Token> output;
    std::stack<Token> ops;


    for (const auto& t : tokens) std::cout << t.value << " ";
    std::cout << std::endl;

    for (const auto& token : tokens) {
        switch (token.type) {
        case TokenType::Number:
        case TokenType::Identifier:
            output.push_back(token);

            break;

        case TokenType::UnaryMinus:
            while (!ops.empty() && ops.top().type != TokenType::LeftParen &&
                precedence(ops.top().value) >= precedence(token.value)) {
                output.push_back(ops.top());
                ops.pop();
            }
            ops.push(token);
            break;

        case TokenType::Operator:
            while (!ops.empty() && ops.top().type != TokenType::LeftParen &&
                precedence(ops.top().value) >= precedence(token.value)) {
                output.push_back(ops.top());
                ops.pop();
            }
            ops.push(token);
            break;

        case TokenType::LeftParen:
            ops.push(token);
            break;

        case TokenType::RightParen:
            std::cout << "  Process ')'" << std::endl;
            while (!ops.empty() && ops.top().type != TokenType::LeftParen) {
                output.push_back(ops.top());
                ops.pop();
            }
            if (ops.empty()) {
                throw std::runtime_error("Mismatched parentheses");
            }
            ops.pop();


            if (!ops.empty() && ops.top().type == TokenType::UnaryMinus) {
                output.push_back(ops.top());
                ops.pop();
            }
            break;
        }
    }

    while (!ops.empty()) {
        if (ops.top().type == TokenType::LeftParen) {
            throw std::runtime_error("Mismatched parentheses");
        }
        output.push_back(ops.top());
        ops.pop();
    }

    
    for (const auto& t : output) std::cout << t.value << " ";
    return output;
}

std::set<std::string> Parser::extractDependencies(const std::vector<Token>& rpn) {
    std::set<std::string> deps;

    for (const auto& token : rpn) {
        if (token.type == TokenType::Identifier) {
            deps.insert(token.value);
        }
    }

    return deps;
}