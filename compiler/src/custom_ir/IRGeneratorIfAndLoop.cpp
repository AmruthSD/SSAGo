#include <CustomIRGenerator.hpp>

namespace custom_ir {

Value *IRGenerator::generateIfElse(IfStmt *stmt) {
  Value *condValue = stmt->condition->codegen(*this);
  Function *function = builder.GetInsertBlock()->parent;

  BasicBlockIR *thenBB = function->createBlock("then");
  BasicBlockIR *elseBB = function->createBlock("else");
  BasicBlockIR *mergeBB = function->createBlock("ifcont");
  builder.CreateCondBranch(condValue, thenBB, elseBB);

  builder.setInsertPoint(thenBB);
  stmt->thenBranch->codegen(*this);
  if (!builder.GetInsertBlock()->hasTerminator())
    builder.CreateBranch(mergeBB);

  builder.setInsertPoint(elseBB);

  if (stmt->elseBranch)
    stmt->elseBranch->codegen(*this);
  if (!builder.GetInsertBlock()->hasTerminator())
    builder.CreateBranch(mergeBB);

  builder.setInsertPoint(mergeBB);
  return nullptr;
}

Value *IRGenerator::generateWhile(WhileStmt *stmt) {
  Function *function = builder.GetInsertBlock()->parent;

  BasicBlockIR *condBB = function->createBlock("while.cond");
  BasicBlockIR *bodyBB = function->createBlock("while.body");
  BasicBlockIR *afterBB = function->createBlock("while.after");

  builder.CreateBranch(condBB);
  builder.setInsertPoint(condBB);
  Value *condValue = toBool(stmt->condition->codegen(*this));
  builder.CreateCondBranch(condValue, bodyBB, afterBB);

  builder.setInsertPoint(bodyBB);
  breakTargets.push_back(afterBB);
  continueTargets.push_back(condBB);

  stmt->thenBranch->codegen(*this);
  builder.CreateBranch(condBB);

  breakTargets.pop_back();
  continueTargets.pop_back();

  if (!builder.GetInsertBlock()->hasTerminator())
    builder.CreateBranch(afterBB);

  builder.setInsertPoint(afterBB);

  return nullptr;
}

Value *IRGenerator::generateBreak(BreakStmt *stmt) {

  Function *function = builder.GetInsertBlock()->parent;
  builder.CreateBranch(breakTargets.back());
  BasicBlockIR *unreachable = function->createBlock("after.break");

  builder.setInsertPoint(unreachable);
  return nullptr;
}

Value *IRGenerator::generateContinue(ContinueStmt *stmt) {
  Function *function = builder.GetInsertBlock()->parent;
  builder.CreateBranch(continueTargets.back());
  BasicBlockIR *unreachable = function->createBlock("after.continue");

  builder.setInsertPoint(unreachable);
  return nullptr;
}

} // namespace custom_ir