#include <SemanticAnalyser.hpp>

void SemanticAnalyser::analyseIfElse(IfStmt *stmt) {
  Type *type = stmt->condition->analyse(*this);

  if (!isNumeric(type))
    semanticError(stmt->loc, "Condition is not numeric ");
  stmt->thenBranch->analyse(*this);
  if (stmt->elseBranch != nullptr)
    stmt->elseBranch->analyse(*this);
}

void SemanticAnalyser::analyseWhile(WhileStmt *stmt) {
  loop_number++;
  Type *type = stmt->condition->analyse(*this);

  if (!isNumeric(type))
    semanticError(stmt->loc, "Condition is not numeric ");
  stmt->thenBranch->analyse(*this);
  loop_number--;
}

void SemanticAnalyser::analyseBreak(BreakStmt *stmt) {
  if (loop_number == 0) {
    semanticError(stmt->loc, "No Break Outside loops");
  }
}
void SemanticAnalyser::analyseContinue(ContinueStmt *stmt) {
  if (loop_number == 0) {
    semanticError(stmt->loc, "No Continue Outside loops");
  }
}