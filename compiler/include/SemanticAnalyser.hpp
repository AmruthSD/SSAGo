#pragma once

#include <AST.hpp>
#include <CommonExternalFunctions.hpp>
#include <Parser.hpp>
#include <memory>
#include <stack>
#include <unordered_map>

struct FunctionSymbolTableEntry {
  Type *returnType;
  std::vector<Type *> argumentsTypes;
  bool isVariadic = false;
  bool isExternal = false;
};

class SemanticAnalyser {
private:
  Parser parser;
  int loop_number = 0;
  std::vector<std::unordered_map<std::string, Type *>> scopes;
  std::unordered_map<std::string, FunctionSymbolTableEntry> functionSymbolTable;
  Type *current_function_type = new Type{DATA_TYPE::DATATYPE_INT, nullptr};

  void enterScope();
  void exitScope();
  Type *lookUpVariable(std::string varName);
  void addVariableToScope(std::string varName, Type *type);
  void semanticError(SourceLocation loc, std::string error);
  void registerBuiltins();
  void checkAssignable(std::unique_ptr<Expr> &rhs, Type *rhsType,
                       Type *expected, SourceLocation loc);

public:
  std::unique_ptr<Program> ast;
  SemanticAnalyser(Parser &parser);
  void analyseAST();
  void analyseProgram(Program *program);
  void analyseDeclarationStmt(DeclarationStmt *stmt);
  void analyseFunctionStmt(FunctionStmt *stmt);
  void analyseBlock(BlockStmt *stmt);
  void analyseReturn(ReturnStmt *stmt);
  void analyseIfElse(IfStmt *stmt);
  void analyseExpressionStmt(ExpressionStmt *stmt);
  void analyseWhile(WhileStmt *stmt);
  void analyseBreak(BreakStmt *stmt);
  void analyseContinue(ContinueStmt *stmt);
  void analyseGoFunc(GoStmt *stmt);
  Type *analyseBinaryExpr(BinaryExpr *expr);
  Type *analyseLiteralExpr(LiteralExpr *expr);
  Type *analyseVariableExpr(VariableExpr *expr);
  Type *analyseUnaryExpr(UnaryExpr *expr);
  Type *analyseFunctionCall(CallExpr *expr);
  Type *analyseSizeofExpr(SizeofExpr *expr);
};
