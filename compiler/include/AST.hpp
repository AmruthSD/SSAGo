#pragma once

#include <CustomIR.hpp>
#include <Lexer.hpp>
#include <Type.hpp>
#include <llvm/IR/Value.h>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class SemanticAnalyser;
class IRGenerator;

class ASTNode {
public:
  virtual ~ASTNode() = default;
  SourceLocation loc{};
};

template <typename T, typename... Args>
std::unique_ptr<T> makeNode(SourceLocation loc, Args &&...args) {
  auto node = std::make_unique<T>(std::forward<Args>(args)...);
  node->loc = loc;
  return node;
}

class Statement;
class Expr;

class Program : public ASTNode {
public:
  std::vector<std::unique_ptr<Statement>> statements;

  Program();
  explicit Program(std::vector<std::unique_ptr<Statement>> stmts);

  void analyse(SemanticAnalyser &analyser);
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen);
};

class Statement : public ASTNode {
public:
  virtual ~Statement() = default;
  virtual void analyse(SemanticAnalyser &analyser) = 0;
  virtual custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) = 0;
};

class ExpressionStmt : public Statement {
public:
  std::unique_ptr<Expr> expression;

  explicit ExpressionStmt(std::unique_ptr<Expr> expr);
  void analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class Expr : public ASTNode {
public:
  Type *dataType;
  virtual ~Expr() = default;
  virtual Type *analyse(SemanticAnalyser &analyser) = 0;
  virtual custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) = 0;
  virtual custom_ir::Value *codegenLValue(custom_ir::IRGenerator &irGen) {
    throw std::runtime_error("LValue codegen not allowed");
  };

  virtual bool isLValue() { return false; }
};

class BinaryExpr : public Expr {
public:
  TOKEN_TYPE op;
  std::unique_ptr<Expr> left;
  std::unique_ptr<Expr> right;

  BinaryExpr(TOKEN_TYPE oper, std::unique_ptr<Expr> lhs,
             std::unique_ptr<Expr> rhs);

  Type *analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class LiteralExpr : public Expr {
public:
  std::string value;

  explicit LiteralExpr(const std::string &val, Type *dataType);
  Type *analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class CastExpr : public Expr {
public:
  std::unique_ptr<Expr> expr = nullptr;

  explicit CastExpr(std::unique_ptr<Expr> expr, Type *dataType);
  Type *analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class VariableExpr : public Expr {
public:
  std::string name;

  explicit VariableExpr(const std::string &n);
  Type *analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
  custom_ir::Value *codegenLValue(custom_ir::IRGenerator &irGen) override;
  bool isLValue() override;
};

class CallExpr : public Expr {
public:
  std::unique_ptr<Expr> callee;
  std::vector<std::unique_ptr<Expr>> arguments;

  CallExpr(std::unique_ptr<Expr> callee,
           std::vector<std::unique_ptr<Expr>> args);
  Type *analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class UnaryExpr : public Expr {
public:
  TOKEN_TYPE op;
  std::unique_ptr<Expr> operand;

  UnaryExpr(TOKEN_TYPE op, std::unique_ptr<Expr> operand);
  Type *analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
  custom_ir::Value *codegenLValue(custom_ir::IRGenerator &irGen) override;
  bool isLValue() override;
};

class SizeofExpr : public Expr {
public:
  Type *targetType;
  SizeofExpr(Type *targetType);
  Type *analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class DeclarationStmt : public Statement {
public:
  std::string identifier;
  Type *dataType;
  std::unique_ptr<Expr> expr = nullptr;

  DeclarationStmt(std::string identifier, Type *dataType,
                  std::unique_ptr<Expr> expr);

  void analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class BlockStmt : public Statement {
public:
  std::vector<std::unique_ptr<Statement>> body;

  BlockStmt(std::vector<std::unique_ptr<Statement>> body);

  void analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class FunctionStmt : public Statement {
public:
  std::string identifier;
  Type *dataType;
  std::vector<std::pair<std::string, Type *>> arguments;
  std::unique_ptr<BlockStmt> body;
  FunctionStmt(std::string identifier, Type *dataType,
               std::unique_ptr<BlockStmt> body,
               std::vector<std::pair<std::string, Type *>> args);

  void analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class ReturnStmt : public Statement {
public:
  std::unique_ptr<Expr> expr;

  ReturnStmt(std::unique_ptr<Expr> expr);
  void analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class IfStmt : public Statement {
public:
  std::unique_ptr<Expr> condition;
  std::unique_ptr<Statement> thenBranch;
  std::unique_ptr<Statement> elseBranch;

  IfStmt(std::unique_ptr<Expr> condition, std::unique_ptr<Statement> thenBranch,
         std::unique_ptr<Statement> elseBranch);
  void analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class WhileStmt : public Statement {
public:
  std::unique_ptr<Expr> condition;
  std::unique_ptr<Statement> thenBranch;

  WhileStmt(std::unique_ptr<Expr> condition,
            std::unique_ptr<Statement> thenBranch);
  void analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class BreakStmt : public Statement {
public:
  BreakStmt() {}
  void analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class ContinueStmt : public Statement {
public:
  ContinueStmt() {}
  void analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};

class GoStmt : public Statement {
public:
  std::string callee;
  std::vector<std::unique_ptr<Expr>> arguments;

  GoStmt(std::string callee, std::vector<std::unique_ptr<Expr>> args);
  void analyse(SemanticAnalyser &analyser) override;
  custom_ir::Value *codegen(custom_ir::IRGenerator &irGen) override;
};