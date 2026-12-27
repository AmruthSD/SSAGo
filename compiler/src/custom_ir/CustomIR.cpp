#include <CustomIR.hpp>
#include <algorithm>

namespace custom_ir {

void Value::replaceAllUsesWithValue(Value *newVal) {
  auto usersCopy = users;
  for (Instruction *user : usersCopy) {
    for (int i = 0; i < user->operands.size(); i++) {
      if (user->operands[i] == this) {
        user->setOperand(i, newVal);
      }
    }
  }
}

void Instruction::addOperand(Value *val) {
  if (val == nullptr) {
    return;
  }
  operands.push_back(val);
  val->users.push_back(this);
}

void Instruction::setOperand(int i, Value *val) {
  Value *oldVal = operands[i];
  if (oldVal == val) {
    return;
  }
  if (val == nullptr) {
    operands[i] = val;
    auto &oldUsers = oldVal->users;
    oldUsers.erase(std::find(oldUsers.begin(), oldUsers.end(), this));
    return;
  }
  if (oldVal == nullptr) {
    operands[i] = val;
    val->users.push_back(this);
    return;
  }
  operands[i] = val;
  auto &oldUsers = oldVal->users;
  oldUsers.erase(std::find(oldUsers.begin(), oldUsers.end(), this));
  val->users.push_back(this);
}

void Instruction::clearOperands() {
  for (Value *val : operands) {
    auto &users = val->users;
    users.erase(std::remove(users.begin(), users.end(), this), users.end());
  }
  operands.clear();
}

bool Instruction::isTerminator() {
  return opcode == Opcode::Return || opcode == Opcode::CondBranch ||
         opcode == Opcode::Branch;
}

bool Instruction::hasSideEffect() {
  switch (opcode) {
  case Opcode::Store:
  case Opcode::Call:
  case Opcode::CallExternal:
  case Opcode::Return:
  case Opcode::CondBranch:
  case Opcode::GoCall:
  case Opcode::Branch:
    return true;
  }
  return false;
}

void PhiInst::addIncoming(Value *val, BasicBlockIR *bb) {
  incomingBlocks.push_back(bb);
  addOperand(val);
}

Instruction *BasicBlockIR::addInstruction(std::unique_ptr<Instruction> inst) {
  instructions.push_back(std::move(inst));
  instructions.back()->parent = this;
  return instructions.back().get();
}

Instruction *BasicBlockIR::insertFront(std::unique_ptr<Instruction> inst) {
  instructions.insert(instructions.begin(), std::move(inst));
  instructions.front()->parent = this;
  return instructions.front().get();
}

void BasicBlockIR::eraseInstruction(Instruction *inst) {
  inst->clearOperands();
  instructions.erase(
      std::remove_if(instructions.begin(), instructions.end(),
                     [inst](const std::unique_ptr<Instruction> &i) {
                       return i.get() == inst;
                     }),
      instructions.end());
}

Argument *Function::addArg(int id, std::string argName, Type *type) {
  auto arg = std::make_unique<Argument>(id, type, args.size());
  Argument *argPtr = arg.get();
  args.push_back(std::move(arg));
  return argPtr;
}

BasicBlockIR *Function::createBlock(std::string blockName) {
  auto block = std::make_unique<BasicBlockIR>(blockName, this);
  BasicBlockIR *blockPtr = block.get();
  blocks.push_back(std::move(block));
  return blockPtr;
}

Constant *ModuleIR::createConstant(Type *type, std::string value,
                                   Type *sizeofTarget) {
  auto constant = std::make_unique<Constant>(type, value, sizeofTarget);
  Constant *constantPtr = constant.get();
  constants.push_back(std::move(constant));
  return constantPtr;
}

GlobalVariable *ModuleIR::createGlobal(Type *type, Constant *initializer) {
  auto globalVar =
      std::make_unique<GlobalVariable>(allocateId(), type, initializer);
  GlobalVariable *globalVarPtr = globalVar.get();
  globalVariables.push_back(std::move(globalVar));
  return globalVarPtr;
}

Function *ModuleIR::createFunction(std::string name, Type *functionType) {
  auto func = std::make_unique<Function>(name, functionType);
  Function *funcPtr = func.get();
  functions.push_back(std::move(func));
  functionMap[name] = funcPtr;
  return funcPtr;
}

Function *ModuleIR::getFunction(std::string name) {
  auto it = functionMap.find(name);
  if (it != functionMap.end()) {
    return it->second;
  }
  return nullptr;
}

// namespace custom_ir
} // namespace custom_ir