#pragma once
#include <string>
#include <memory>
#include <unordered_set>
#include <vector>

// Forward declarations
class Engine;
#include "parser.h" 

struct Expr {
    virtual ~Expr() = default;
    virtual int eval(Engine& engine) const = 0;
    virtual void collectVars(std::unordered_set<std::string>& vars) const = 0;
};

struct Number : Expr {
    int value;
    explicit Number(int v);
    int eval(Engine& engine) const override;
    void collectVars(std::unordered_set<std::string>& vars) const override;
};

struct Variable : Expr {
    std::string name;
    explicit Variable(const std::string& n);
    int eval(Engine& engine) const override;
    void collectVars(std::unordered_set<std::string>& vars) const override;
};

struct BinaryOp : Expr {
    char op;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;

    BinaryOp(char o, std::unique_ptr<Expr> l, std::unique_ptr<Expr> r);
    int eval(Engine& engine) const override;
    void collectVars(std::unordered_set<std::string>& vars) const override;
};

struct UnaryOp : Expr {
    char op;
    std::unique_ptr<Expr> operand;

    UnaryOp(char o, std::unique_ptr<Expr> expr);
    int eval(Engine& engine) const override;
    void collectVars(std::unordered_set<std::string>& vars) const override;
};

class ASTBuilder {
public:
    static std::unique_ptr<Expr> buildFromRPN(const std::vector<Token>& rpn);
};