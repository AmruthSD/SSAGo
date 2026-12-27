#pragma once

#include <Type.hpp>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace custom_ir {

class IRGenerator;
class LLVMIRGenerator;

enum class Opcode {
  Add,
  Sub,
  Mul,
  Div,

  FAdd,
  FSub,
  FMul,
  FDiv,

  ICmpEQ,
  ICmpNE,
  ICmpLT,
  ICmpGT,

  FCmpEQ,
  FCmpNE,
  FCmpLT,
  FCmpGT,

  And,
  Or,

  Load,
  Store,

  CondBranch,
  Branch,

  GoCall,
  Call,
  CallExternal,
  Return,

  Cast_INT,
  Cast_FLOAT,
  Bit_Cast,

  Global_Dec,
  Alloca,

  Phi
};

class Function;
class BasicBlockIR;
class Instruction;

class Value {
public:
  int id;
  Type *dataType;
  std::vector<Instruction *> users;
  void replaceAllUsesWithValue(Value *val);
  Value(int id, Type *dataType) : dataType(dataType), id(id) {}
  Value(Value *val) : dataType(val->dataType), id(val->id) {}
  virtual ~Value() = default;
};

class Constant : public Value {
public:
  std::string literal;
  Type *sizeOfTarget = nullptr;
  Constant(Type *dataType, std::string literal, Type *sizeOfTarget = nullptr)
      : Value(-1, dataType), literal(literal), sizeOfTarget(sizeOfTarget) {}
};

class GlobalVariable : public Value {
public:
  Type *elementType = nullptr;
  Constant *initializer = nullptr;

  GlobalVariable(int id, Type *elementType, Constant *constant)
      : Value(id, makePointerType(elementType)), elementType(elementType),
        initializer(constant) {}
};

class Argument : public Value {
public:
  int argIndex = 0;
  Argument(int id, Type *dataType, int argIndex)
      : Value(id, dataType), argIndex(argIndex) {}
};

class Instruction : public Value {
public:
  Opcode opcode;
  BasicBlockIR *parent = nullptr;

  bool isTerminator();
  bool hasSideEffect();

  std::vector<Value *> operands;
  void addOperand(Value *val);
  void setOperand(int i, Value *val);
  void clearOperands();

  Instruction(int id, Opcode op, Type *type) : Value(id, type), opcode(op) {}
};

class AllocaInst : public Instruction {
public:
  Type *allocatedType = nullptr;

  AllocaInst(int id, Type *allocatedType)
      : Instruction(id, Opcode::Alloca, makePointerType(allocatedType)),
        allocatedType(allocatedType) {}
};

class PhiInst : public Instruction {
public:
  std::vector<BasicBlockIR *> incomingBlocks;

  PhiInst(int id, Type *allocatedType)
      : Instruction(id, Opcode::Phi, allocatedType) {}
  void addIncoming(Value *val, BasicBlockIR *pred);
};

class BranchInst : public Instruction {
public:
  BasicBlockIR *thenBB = nullptr;
  BasicBlockIR *elseBB = nullptr;

  explicit BranchInst(BasicBlockIR *target)
      : Instruction(-1, Opcode::CondBranch, voidType), thenBB(target) {}

  BranchInst(Value *cond, BasicBlockIR *thenBB, BasicBlockIR *elseBB)
      : Instruction(-1, Opcode::CondBranch, voidType), thenBB(thenBB),
        elseBB(elseBB) {
    addOperand(cond);
  }
};

class CallInst : public Instruction {
public:
  Function *callee = nullptr;
  std::string externalName;

  CallInst(int id, Opcode op, Function *callee, Type *retType)
      : Instruction(id, op, retType), callee(callee) {}

  CallInst(int id, std::string externalName, Type *retType)
      : Instruction(id, Opcode::CallExternal, retType),
        externalName(externalName) {}
};

class Function {
public:
  std::string name;
  Type *functionType;

  std::vector<std::unique_ptr<Argument>> args;

  std::vector<std::unique_ptr<BasicBlockIR>> blocks;

  Function(std::string name, Type *functionType)
      : name(name), functionType(functionType) {}
  Argument *addArg(int id, std::string argName, Type *type);
  BasicBlockIR *createBlock(std::string blockName);
};

class BasicBlockIR {
public:
  std::string name;
  Function *parent;

  std::vector<BasicBlockIR *> predecessor, successor;

  std::vector<std::unique_ptr<Instruction>> instructions;

  BasicBlockIR(std::string name, Function *func) : parent(func), name(name) {}

  bool hasTerminator() {
    return !instructions.empty() && instructions.back()->isTerminator();
  }

  Instruction *addInstruction(std::unique_ptr<Instruction> inst);
  Instruction *insertFront(std::unique_ptr<Instruction> inst);
  void eraseInstruction(Instruction *inst);
};

class ModuleIR {
public:
  int nextValueid = 0;
  std::vector<std::unique_ptr<GlobalVariable>> globalVariables;
  std::map<std::string, Function *> functionMap;
  std::vector<std::unique_ptr<Constant>> constants;
  std::vector<std::unique_ptr<Function>> functions;

  int allocateId() { return nextValueid++; }

  Constant *createConstant(Type *type, std::string literal,
                           Type *sizeOfTarget = nullptr);
  GlobalVariable *createGlobal(Type *elemType, Constant *init);
  Function *createFunction(std::string name, Type *retType);
  Function *getFunction(std::string name);
};

} // namespace custom_ir