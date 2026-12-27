#include <CustomIRBuilder.hpp>
#include <vector>

namespace custom_ir {
void IRBuilder::setInsertPoint(BasicBlockIR *bb) { insertPoint = bb; }
void IRBuilder::ClearInsertionPoint() { insertPoint = nullptr; }
BasicBlockIR *IRBuilder::GetInsertBlock() { return insertPoint; }
Instruction *IRBuilder::insert(std::unique_ptr<Instruction> inst) {
  if (!insertPoint) {
    throw std::runtime_error("No insertion point set");
  }

  return insertPoint->addInstruction(std::move(inst));
}

Instruction *IRBuilder::CreateBinary(Opcode op, Value *lhs, Value *rhs,
                                     Type *resType) {
  auto inst = std::make_unique<Instruction>(module->allocateId(), op, resType);
  inst->addOperand(lhs);
  inst->addOperand(rhs);
  return insert(std::move(inst));
}

Instruction *IRBuilder::CreateCast(Value *val, Type *destType) {
  auto inst = std::make_unique<Instruction>(
      module->allocateId(),
      val->dataType->base == DATA_TYPE::DATATYPE_FLOAT ? Opcode::Cast_FLOAT
                                                       : Opcode::Cast_INT,
      destType);
  inst->addOperand(val);
  return insert(std::move(inst));
}

Instruction *IRBuilder::CreateBitCast(Value *val, Type *destType) {
  auto inst = std::make_unique<Instruction>(module->allocateId(),
                                            Opcode::Bit_Cast, destType);
  inst->addOperand(val);
  return insert(std::move(inst));
}

Instruction *IRBuilder::CreateLoad(Value *ptr) {
  if (!ptr || ptr->dataType || !ptr->dataType->pointee) {
    throw std::runtime_error("Invalid pointer type for load");
  }

  auto inst = std::make_unique<Instruction>(module->allocateId(), Opcode::Load,
                                            ptr->dataType->pointee);
  inst->addOperand(ptr);
  return insert(std::move(inst));
}

Instruction *IRBuilder::CreateStore(Value *val, Value *ptr) {
  auto inst = std::make_unique<Instruction>(-1, Opcode::Store, voidType);
  inst->addOperand(val);
  inst->addOperand(ptr);
  return insert(std::move(inst));
}

AllocaInst *IRBuilder::CreateAlloca(Type *type) {

  auto inst =
      std::make_unique<Instruction>(module->allocateId(), Opcode::Alloca, type);
  return static_cast<AllocaInst *>(insert(std::move(inst)));
}

Instruction *IRBuilder::CreateReturn(Value *val) {
  auto inst = std::make_unique<Instruction>(-1, Opcode::Return, voidType);
  if (val) {
    inst->addOperand(val);
  }
  return insert(std::move(inst));
}

BranchInst *IRBuilder::CreateBranch(BasicBlockIR *target) {
  if (!insertPoint) {
    throw std::runtime_error("No insertion point set for create branch");
  }
  insertPoint->successor.push_back(target);
  target->predecessor.push_back(insertPoint);
  auto inst = std::make_unique<BranchInst>(target);
  return static_cast<BranchInst *>(insert(std::move(inst)));
}

BranchInst *IRBuilder::CreateCondBranch(Value *cond, BasicBlockIR *thenBB,
                                        BasicBlockIR *elseBB) {
  if (!insertPoint) {
    throw std::runtime_error(
        "No insertion point set for create conditional branch");
  }
  insertPoint->successor.push_back(thenBB);
  insertPoint->successor.push_back(elseBB);
  thenBB->predecessor.push_back(insertPoint);
  elseBB->predecessor.push_back(insertPoint);
  auto inst = std::make_unique<BranchInst>(cond, thenBB, elseBB);
  return static_cast<BranchInst *>(insert(std::move(inst)));
}

CallInst *IRBuilder::CreateCall(Function *callee, std::vector<Value *> args) {
  int id = (callee->functionType->base == DATA_TYPE::DATATYPE_VOID)
               ? -1
               : module->allocateId();
  auto inst = std::make_unique<CallInst>(id, Opcode::Call, callee,
                                         callee->functionType);
  for (auto *arg : args) {
    inst->addOperand(arg);
  }
  return static_cast<CallInst *>(insert(std::move(inst)));
}

CallInst *IRBuilder::CreateCallExternal(std::string externalName,
                                        std::vector<Value *> args,
                                        Type *retType) {
  int id =
      (retType->base == DATA_TYPE::DATATYPE_VOID) ? -1 : module->allocateId();
  auto inst = std::make_unique<CallInst>(id, externalName, retType);
  for (auto *arg : args) {
    inst->addOperand(arg);
  }
  return static_cast<CallInst *>(insert(std::move(inst)));
}

CallInst *IRBuilder::CreateGoCall(Function *callee, std::vector<Value *> args) {
  auto inst = std::make_unique<CallInst>(-1, Opcode::GoCall, callee,
                                         callee->functionType);
  for (auto *arg : args) {
    inst->addOperand(arg);
  }
  return static_cast<CallInst *>(insert(std::move(inst)));
}

Constant *IRBuilder::CreateConstant(Type *type, std::string literal) {
  return module->createConstant(type, literal);
}
Constant *IRBuilder::CreateConstantSizeOf(Type *sizeOfTarget) {
  return module->createConstant(intType, "", sizeOfTarget);
}
GlobalVariable *IRBuilder::CreateGlobal(Type *elemType, Constant *init) {
  return module->createGlobal(elemType, init);
}

} // namespace custom_ir
