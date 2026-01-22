#pragma once
#include <string>
#include <vector>
#include <set>

enum class TokenType {
    Number,
    Identifier,
    Operator,
    UnaryMinus,
    LeftParen,
    RightParen
};

struct Token {
    TokenType type;
    std::string value;
};

class Parser {
public:
    static std::vector<Token> tokenize(const std::string& expr);
    static std::vector<Token> toRPN(const std::vector<Token>& tokens);
    static std::set<std::string> extractDependencies(const std::vector<Token>& rpn);
};