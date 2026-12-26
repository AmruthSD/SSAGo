#include <SemanticAnalyser.hpp>

void SemanticAnalyser::enterScope() { scopes.emplace_back(); }

void SemanticAnalyser::exitScope() { scopes.pop_back(); }

Type *SemanticAnalyser::lookUpVariable(std::string varName) {
  for (int i = scopes.size() - 1; i >= 0; i--) {
    if (scopes[i].find(varName) != scopes[i].end())
      return scopes[i][varName];
  }
  return nullptr;
}

void SemanticAnalyser::addVariableToScope(std::string varName, Type *type) {
  scopes[scopes.size() - 1][varName] = type;
}

void SemanticAnalyser::checkAssignable(std::unique_ptr<Expr> &rhs,
                                       Type *rhsType, Type *expected,
                                       SourceLocation loc) {
  if (areTypesEqual(rhsType, expected))
    return;
  if (isPointer(expected) && isVoidPointer(rhsType))
    return;
  if (isNumeric(rhsType) && isNumeric(expected)) {
    rhs = makeNode<CastExpr>(loc, std::move(rhs), expected);
    return;
  }
  semanticError(loc, "Type mismatch");
}