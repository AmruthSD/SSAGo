#include <SemanticAnalyser.hpp>

void SemanticAnalyser::analyseGoFunc(GoStmt *expr) {
  std::string functionName = expr->callee;
  auto it = functionSymbolTable.find(functionName);
  if (it == functionSymbolTable.end())
    semanticError(expr->loc, "Function not declared: " + functionName);

  FunctionSymbolTableEntry &prop = it->second;
  if (prop.isExternal)
    semanticError(expr->loc, "Cannot spam external function in go");

  if (prop.argumentsTypes.size() != expr->arguments.size())
    semanticError(expr->loc, "Number of arguments are not right in call for " +
                                 functionName);

  for (int i = 0; i < prop.argumentsTypes.size(); i++) {
    Type *expr_type = expr->arguments[i]->analyse(*this);
    checkAssignable(expr->arguments[i], expr_type, prop.argumentsTypes[i],
                    expr->arguments[i]->loc);
  }
}