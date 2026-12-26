#include <SemanticAnalyser.hpp>
#include <iostream>

void SemanticAnalyser::semanticError(SourceLocation loc, std::string error) {
  throw std::runtime_error("Semantic error at " + std::to_string(loc.line) +
                           ":" + std::to_string(loc.column) + " " + error);
}

void SemanticAnalyser::registerBuiltins() {
  functionSymbolTable["malloc"] = {voidPtrType, {intType}, false, true};
  functionSymbolTable["waitgroup_new"] = {waitGroupType, {}, false, true};
  functionSymbolTable["waitgroup_add"] = {
      voidType, {waitGroupType, intType}, false, true};
  functionSymbolTable["waitgroup_done"] = {
      voidType, {waitGroupType}, false, true};
  functionSymbolTable["waitgroup_wait"] = {
      voidType, {waitGroupType}, false, true};
  functionSymbolTable["printf"] = {intType, {stringType}, true, true};
  functionSymbolTable["scanf"] = {intType, {stringType}, true, true};
}

SemanticAnalyser::SemanticAnalyser(Parser &parser) : parser(parser) {
  ast = parser.parse();
  std::cout << "AST built\n";
  analyseAST();
  std::cout << "Semantic Analysis Done\n";
}

void SemanticAnalyser::analyseAST() { analyseProgram(ast.get()); }

void SemanticAnalyser::analyseProgram(Program *program) {
  registerBuiltins();
  enterScope();

  for (auto &stmt : program->statements) {
    if (FunctionStmt *func = dynamic_cast<FunctionStmt *>(stmt.get())) {
      if (functionSymbolTable.count(func->identifier) != 0) {
        semanticError(func->loc, "Function already exists " + func->identifier);
      }
      std::vector<Type *> argTypes;
      argTypes.reserve(func->arguments.size());
      for (const auto &[_, type] : func->arguments) {
        argTypes.push_back(type);
      }
      functionSymbolTable[func->identifier] = {func->dataType,
                                               std::move(argTypes)};
    }
  }

  for (auto &stmt : program->statements) {
    stmt.get()->analyse(*this);
  }
  exitScope();
}

void SemanticAnalyser::analyseExpressionStmt(ExpressionStmt *stmt) {
  stmt->expression.get()->analyse(*this);
}

Type *SemanticAnalyser::analyseLiteralExpr(LiteralExpr *expr) {
  return expr->dataType;
}

Type *SemanticAnalyser::analyseVariableExpr(VariableExpr *expr) {
  if (lookUpVariable(expr->name) == nullptr)
    semanticError(expr->loc, "Unknown variable found " + expr->name);

  return expr->dataType = lookUpVariable(expr->name);
}

Type *SemanticAnalyser::analyseBinaryExpr(BinaryExpr *expr) {

  Type *leftType = expr->left->analyse(*this);
  Type *rightType = expr->right->analyse(*this);

  switch (expr->op) {

  case TOKEN_TYPE::PLUS:
  case TOKEN_TYPE::MINUS:
  case TOKEN_TYPE::ASTERISK:
  case TOKEN_TYPE::SLASH: {

    if (!isNumeric(leftType) || !isNumeric(rightType)) {
      semanticError(expr->loc, "Invalid operand type for arithmetic operator");
    }

    if (areTypesEqual(leftType, rightType)) {
      return expr->dataType = leftType;
    }

    if (areTypesEqual(leftType, intType) &&
        areTypesEqual(rightType, floatType)) {

      expr->left = std::make_unique<CastExpr>(std::move(expr->left), floatType);
      return expr->dataType = floatType;
    }

    if (areTypesEqual(leftType, floatType) &&
        areTypesEqual(rightType, intType)) {

      expr->right =
          std::make_unique<CastExpr>(std::move(expr->right), floatType);
      return expr->dataType = floatType;
    }

    semanticError(expr->loc, "Type mismatch in arithmetic expression");
  }

  case TOKEN_TYPE::ASSIGN: {

    if (!expr->left->isLValue()) {
      semanticError(expr->loc, "Left side of assignment must be assignable");
    }

    checkAssignable(expr->right, rightType, leftType, expr->loc);
    return expr->dataType = leftType;
  }

  case TOKEN_TYPE::EQUAL:
  case TOKEN_TYPE::NOT_EQUAL:
  case TOKEN_TYPE::LESS:
  case TOKEN_TYPE::GREATER: {

    if (!isNumeric(leftType) || !isNumeric(rightType)) {
      semanticError(expr->loc, "Invalid operand type for comparison");
    }

    if (!areTypesEqual(leftType, rightType)) {

      if (areTypesEqual(leftType, intType) &&
          areTypesEqual(rightType, floatType)) {

        expr->left =
            std::make_unique<CastExpr>(std::move(expr->left), floatType);

      } else if (areTypesEqual(leftType, floatType) &&
                 areTypesEqual(rightType, intType)) {

        expr->right =
            std::make_unique<CastExpr>(std::move(expr->right), floatType);

      } else {
        semanticError(expr->loc, "Type mismatch in comparison");
      }
    }

    return expr->dataType = intType;
  }

  case TOKEN_TYPE::OR:
  case TOKEN_TYPE::AND: {
    if (!areTypesEqual(leftType, intType) ||
        !areTypesEqual(rightType, intType)) {
      semanticError(expr->loc, "Logical operators require int");
    }
    return expr->dataType = intType;
  }

  default:
    semanticError(expr->loc, "Unknown binary operator");
  }
  return nullptr;
}

void SemanticAnalyser::analyseDeclarationStmt(DeclarationStmt *stmt) {
  if (scopes.back().count(stmt->identifier) != 0)
    semanticError(stmt->loc, "Identifier exists");

  if (stmt->expr != nullptr) {
    Type *right_type = stmt->expr.get()->analyse(*this);
    checkAssignable(stmt->expr, right_type, stmt->dataType, stmt->loc);
  }

  addVariableToScope(stmt->identifier, stmt->dataType);
}

Type *SemanticAnalyser::analyseUnaryExpr(UnaryExpr *expr) {
  Type *dataType = expr->operand.get()->analyse(*this);
  switch (expr->op) {
  case TOKEN_TYPE::ASTERISK: {
    if (!isPointer(dataType) || isVoidPointer(dataType)) {
      semanticError(expr->loc, "Cant use * unary on a non pointer");
    }
    return dataType->pointee;
  }
  case TOKEN_TYPE::AMPERSAND: {
    if (!expr->operand->isLValue()) {
      semanticError(expr->loc, "Operand of & must be an lvalue");
    }

    Type *operandType = expr->operand->analyse(*this);

    return makePointerType(operandType);
  }
  default:
    semanticError(expr->loc, "Unsupported unary operator");
  }
  return nullptr;
}