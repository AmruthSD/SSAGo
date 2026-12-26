#include <CommonExternalFunctions.hpp>
#include <SemanticAnalyser.hpp>

void SemanticAnalyser::analyseFunctionStmt(FunctionStmt *func) {
  if (lookUpVariable(func->identifier) != nullptr)
    semanticError(func->loc, "function identifier is used " + func->identifier);

  std::vector<Type *> argumentTypes;
  for (auto [u, v] : func->arguments) {
    argumentTypes.push_back(v);
  }

  functionSymbolTable[func->identifier] = {func->dataType, argumentTypes};

  current_function_type = func->dataType;
  enterScope();
  for (auto param : func->arguments) {
    if (scopes.back().count(param.first) != 0)
      semanticError(func->loc, "Argument identifier is being used");
    addVariableToScope(param.first, param.second);
  }
  func->body->analyse(*this);

  exitScope();
  current_function_type = nullptr;
}

void SemanticAnalyser::analyseBlock(BlockStmt *stmt) {
  enterScope();
  for (int i = 0; i < stmt->body.size(); i++) {
    stmt->body[i]->analyse(*this);
  }

  exitScope();
}

void SemanticAnalyser::analyseReturn(ReturnStmt *stmt) {
  if (current_function_type == nullptr)
    semanticError(stmt->loc, "Return cant be in the global scope");

  if (current_function_type->base == DATA_TYPE::DATATYPE_VOID) {
    if (stmt->expr != nullptr) {
      semanticError(stmt->loc, "Void func non void return");
    }
    return;
  }
  if (stmt->expr == nullptr) {
    semanticError(stmt->loc, "Non void function has void return");
  }

  Type *exprDataType = stmt->expr->analyse(*this);
  checkAssignable(stmt->expr, exprDataType, current_function_type, stmt->loc);
}

Type *SemanticAnalyser::analyseFunctionCall(CallExpr *expr) {
  auto *var = dynamic_cast<VariableExpr *>(expr->callee.get());
  if (!var)
    semanticError(expr->loc, "Invalid function call target");

  std::string functionName = var->name;

  auto it = functionSymbolTable.find(functionName);
  if (it == functionSymbolTable.end())
    semanticError(expr->loc, "Function not declared: " + functionName);

  FunctionSymbolTableEntry &prop = it->second;
  if (prop.isVariadic) {
    if (expr->arguments.size() < prop.argumentsTypes.size())
      semanticError(expr->loc, "Too few arguments in the call");
  } else if (prop.argumentsTypes.size() != expr->arguments.size())
    semanticError(expr->loc, "Number of arguments are not right in call for " +
                                 functionName);

  for (int i = 0; i < prop.argumentsTypes.size(); i++) {
    Type *expr_type = expr->arguments[i]->analyse(*this);
    Type *expected = prop.argumentsTypes[i];
    if (areTypesEqual(expr_type, expected))
      continue;
    if (isNumeric(expr_type) && isNumeric(expected))
      expr->arguments[i] = std::make_unique<CastExpr>(
          std::move(expr->arguments[i]), prop.argumentsTypes[i]);
    else if (isPointer(expected) && isVoidPointer(expr_type)) {
      continue;
    } else
      semanticError(expr->arguments[i]->loc, "Argument type mismatch in call");
  }

  for (int i = prop.argumentsTypes.size(); i < expr->arguments.size(); i++) {
    expr->arguments[i]->analyse(*this);
  }

  return prop.returnType;
}

Type *SemanticAnalyser::analyseSizeofExpr(SizeofExpr *expr) {
  if (expr->targetType == nullptr ||
      expr->targetType->base == DATA_TYPE::DATATYPE_VOID)
    semanticError(expr->loc, "Sizeof cant have type void be null");

  return intType;
}