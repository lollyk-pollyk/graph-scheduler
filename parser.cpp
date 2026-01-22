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

    std::cout << "[TOKENIZE] Expression: " << expr << std::endl;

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
            std::cout << "  Number: " << num << std::endl;
            continue;
        }

        if (isalpha(c) || c == '_') {
            std::string id;
            while (i < expr.size() && (isalnum(expr[i]) || expr[i] == '_')) {
                id += expr[i++];
            }
            i--;
            tokens.push_back({ TokenType::Identifier, id });
            std::cout << "  Identifier: " << id << std::endl;
            continue;
        }


        if (c == '(') {
            tokens.push_back({ TokenType::LeftParen, "(" });
            std::cout << "  LeftParen: (" << std::endl;
            continue;
        }

        if (c == ')') {
            tokens.push_back({ TokenType::RightParen, ")" });
            std::cout << "  RightParen: )" << std::endl;
            continue;
        }


        if (c == '+' || c == '-' || c == '*' || c == '/') {
            if (c == '-') {
                bool isUnaryMinus = false;

                if (tokens.empty()) {
                    isUnaryMinus = true;
                    std::cout << "  UnaryMinus (start): u-" << std::endl;
                }
                else {
                    const Token& last = tokens.back();
                    
                    if (last.type == TokenType::Operator ||
                        last.type == TokenType::LeftParen ||
                        last.type == TokenType::UnaryMinus) {
                        isUnaryMinus = true;
                        std::cout << "  UnaryMinus (after " << last.value << "): u-" << std::endl;
                    }
                    else {
                        std::cout << "  BinaryMinus: -" << std::endl;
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
                std::cout << "  Operator: " << c << std::endl;
            }
            continue;
        }

        throw std::runtime_error("Unknown character: " + std::string(1, c));
    }

    std::cout << "[TOKENIZE] Result tokens: ";
    for (const auto& t : tokens) std::cout << t.value << " ";
    std::cout << std::endl;

    return tokens;
}

std::vector<Token> Parser::toRPN(const std::vector<Token>& tokens) {
    std::vector<Token> output;
    std::stack<Token> ops;

    std::cout << "[toRPN] Input tokens: ";
    for (const auto& t : tokens) std::cout << t.value << " ";
    std::cout << std::endl;

    for (const auto& token : tokens) {
        switch (token.type) {
        case TokenType::Number:
        case TokenType::Identifier:
            output.push_back(token);
            std::cout << "  Push to output: " << token.value << std::endl;
            break;

        case TokenType::UnaryMinus:
            while (!ops.empty() && ops.top().type != TokenType::LeftParen &&
                precedence(ops.top().value) >= precedence(token.value)) {
                output.push_back(ops.top());
                std::cout << "  Pop from stack to output: " << ops.top().value << std::endl;
                ops.pop();
            }
            ops.push(token);
            std::cout << "  Push to stack: " << token.value << std::endl;
            break;

        case TokenType::Operator:
            while (!ops.empty() && ops.top().type != TokenType::LeftParen &&
                precedence(ops.top().value) >= precedence(token.value)) {
                output.push_back(ops.top());
                std::cout << "  Pop from stack to output: " << ops.top().value << std::endl;
                ops.pop();
            }
            ops.push(token);
            std::cout << "  Push to stack: " << token.value << std::endl;
            break;

        case TokenType::LeftParen:
            ops.push(token);
            std::cout << "  Push '(' to stack" << std::endl;
            break;

        case TokenType::RightParen:
            std::cout << "  Process ')'" << std::endl;
            while (!ops.empty() && ops.top().type != TokenType::LeftParen) {
                output.push_back(ops.top());
                std::cout << "  Pop from stack to output: " << ops.top().value << std::endl;
                ops.pop();
            }
            if (ops.empty()) {
                throw std::runtime_error("Mismatched parentheses");
            }
            ops.pop();
            std::cout << "  Pop '(' from stack" << std::endl;


            if (!ops.empty() && ops.top().type == TokenType::UnaryMinus) {
                output.push_back(ops.top());
                std::cout << "  Pop unary minus after ')': " << ops.top().value << std::endl;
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
        std::cout << "  Final pop from stack: " << ops.top().value << std::endl;
        ops.pop();
    }

    std::cout << "[toRPN] Result RPN: ";
    for (const auto& t : output) std::cout << t.value << " ";
    std::cout << std::endl << std::endl;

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