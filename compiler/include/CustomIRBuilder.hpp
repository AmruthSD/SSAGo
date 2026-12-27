#pragma once

#include <CustomIR.hpp>
#include <CustomIRGenerator.hpp>

namespace custom_ir {
class IRBuilder {
  ModuleIR *module = nullptr;
  BasicBlockIR *insertPoint = nullptr;

  Instruction *insert(std::unique_ptr<Instruction> inst);

public:
  IRBuilder() = default;
  explicit IRBuilder(ModuleIR *module) : module(module), insertPoint(nullptr) {}

  void setModule(ModuleIR *module) { this->module = module; }
  void setInsertPoint(BasicBlockIR *);
  void ClearInsertionPoint();
  BasicBlockIR *GetInsertBlock();
  bool isInsertPointNull() const { return insertPoint == nullptr; }

  Instruction *CreateBinary(Opcode op, Value *lhs, Value *rhs, Type *resType);
  Instruction *CreateCast(Value *val, Type *destType);
  Instruction *CreateBitCast(Value *val, Type *destType);
  Instruction *CreateLoad(Value *ptr);
  Instruction *CreateStore(Value *val, Value *ptr);
  AllocaInst *CreateAlloca(Type *type);
  Instruction *CreateReturn(Value *val);
  BranchInst *CreateBranch(BasicBlockIR *target);
  BranchInst *CreateCondBranch(Value *cond, BasicBlockIR *thenBB,
                               BasicBlockIR *elseBB);
  CallInst *CreateCall(Function *callee, std::vector<Value *> args);
  CallInst *CreateCallExternal(std::string externalName,
                               std::vector<Value *> args, Type *retType);
  CallInst *CreateGoCall(Function *callee, std::vector<Value *> args);
  Constant *CreateConstant(Type *type, std::string literal);
  Constant *CreateConstantSizeOf(Type *sizeOfTarget);
  GlobalVariable *CreateGlobal(Type *elemType, Constant *init);
};
} // namespace custom_ir
