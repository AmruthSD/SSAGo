#include <CustomIR.hpp>
#include <CustomIRPrinter.hpp>
#include <fstream>

namespace custom_ir {

void IRPrinter::printToFile(ModuleIR *module, const std::string &filename) {

  std::ofstream file(filename);

  if (!file.is_open()) {
    std::cerr << "Error: Could not open file " << filename << " for writing."
              << std::endl;
    return;
  }
  print(module, file);
}

void IRPrinter::print(ModuleIR *module, std::ostream &outStream) {
  for (auto &g : module->globalVariables) {
    outStream << "global @" << g->id << "  = " << formatValue(g->initializer)
              << "\n";
  }

  for (auto &func : module->functions) {
    printFunction(func.get(), outStream);
    outStream << "\n";
  }
}

void IRPrinter::printFunction(Function *func, std::ostream &outStream) {
  outStream << "function " << func->name << " (";
  for (auto &arg : func->args) {
    outStream << "  arg @" << arg->id << " : " << formatValue(arg.get())
              << ", ";
  }

  outStream << ")\n";

  for (auto &block : func->blocks) {
    printBasicBlock(block.get(), outStream);
  }

  std::cout << "}\n";
}

void IRPrinter::printBasicBlock(BasicBlockIR *bb, std::ostream &outStream) {

  outStream << bb->name << ":\n";

  if (!bb->predecessor.empty()) {
    outStream << "    preds: ";
    for (auto *pred : bb->predecessor)
      outStream << pred->name << " ";
    outStream << "\n";
  }

  if (!bb->successor.empty()) {
    outStream << "    succs: ";
    for (auto *succ : bb->successor)
      outStream << succ->name << " ";
    outStream << "\n";
  }

  for (auto &inst : bb->instructions) {
    outStream << "    ";
    printInstruction(inst.get(), outStream);
    outStream << "\n";
  }

  outStream << "\n";
}

void IRPrinter::printInstruction(Instruction *inst, std::ostream &outStream) {

  bool producesValue = inst->id >= 0 && inst->dataType != nullptr &&
                       inst->dataType->base != DATA_TYPE::DATATYPE_VOID;

  if (producesValue) {
    outStream << formatValue(inst) << " = ";
  }

  outStream << opcodeToString(inst->opcode);

  if (inst->opcode == Opcode::Branch) {
    auto *br = static_cast<BranchInst *>(inst);
    outStream << " " << br->thenBB->name;
    return;
  }
  if (inst->opcode == Opcode::CondBranch) {
    auto *cbr = static_cast<BranchInst *>(inst);
    outStream << " " << formatValue(cbr->operands[0]) << " "
              << cbr->thenBB->name << " " << cbr->elseBB->name;
    return;
  }
  if (inst->opcode == Opcode::Phi) {
    auto *phi = static_cast<PhiInst *>(inst);
    outStream << " ";
    for (size_t i = 0; i < phi->incomingBlocks.size(); ++i) {
      outStream << "[" << formatValue(phi->operands[i]) << ", "
                << phi->incomingBlocks[i]->name << "]";
      if (i != phi->incomingBlocks.size() - 1) {
        outStream << ", ";
      }
    }
    return;
  }
  if (inst->opcode == Opcode::Call || inst->opcode == Opcode::CallExternal ||
      inst->opcode == Opcode::GoCall) {
    auto *callInst = static_cast<CallInst *>(inst);
    if (callInst->callee) {
      outStream << " @" << callInst->callee->name;
    } else {
      outStream << " " << callInst->externalName;
    }

    for (auto *arg : callInst->operands) {
      outStream << " " << formatValue(arg);
    }
    return;
  }

  for (auto *operand : inst->operands) {
    outStream << " " << formatValue(operand);
  }
  return;
}

std::string IRPrinter::formatValue(Value *val) {
  if (val == nullptr) {
    return "null";
  }

  if (auto *inst = dynamic_cast<Instruction *>(val)) {
    return "%" + std::to_string(inst->id);
  } else if (auto *arg = dynamic_cast<Argument *>(val)) {
    return "%" + std::to_string(arg->id);
  } else if (auto *constant = dynamic_cast<Constant *>(val)) {
    if (constant->sizeOfTarget != nullptr) {
      return "sizeof";
    }
    return constant->literal;
  } else if (auto *globalVar = dynamic_cast<GlobalVariable *>(val)) {
    return "@" + globalVar->id;
  }

  return "unknown";
}

std::string IRPrinter::opcodeToString(Opcode op) {
  switch (op) {
  case Opcode::Add:
    return "add";
  case Opcode::Sub:
    return "sub";
  case Opcode::Mul:
    return "mul";
  case Opcode::Div:
    return "div";

  case Opcode::FAdd:
    return "fadd";
  case Opcode::FSub:
    return "fsub";
  case Opcode::FMul:
    return "fmul";
  case Opcode::FDiv:
    return "fdiv";

  case Opcode::ICmpEQ:
    return "icmp_eq";
  case Opcode::ICmpNE:
    return "icmp_ne";
  case Opcode::ICmpLT:
    return "icmp_lt";
  case Opcode::ICmpGT:
    return "icmp_gt";

  case Opcode::FCmpEQ:
    return "fcmp_eq";
  case Opcode::FCmpNE:
    return "fcmp_ne";
  case Opcode::FCmpLT:
    return "fcmp_lt";
  case Opcode::FCmpGT:
    return "fcmp_gt";

  case Opcode::And:
    return "and";
  case Opcode::Or:
    return "or";

  case Opcode::Load:
    return "load";
  case Opcode::Store:
    return "store";

  case Opcode::CondBranch:
    return "condbr";
  case Opcode::Branch:
    return "branch";

  case Opcode::Call:
    return "call";
  case Opcode::CallExternal:
    return "call_external";
  case Opcode::GoCall:
    return "gocall";
  case Opcode::Return:
    return "ret";

  case Opcode::Cast_INT:
    return "cast_int";
  case Opcode::Cast_FLOAT:
    return "cast_float";
  case Opcode::Bit_Cast:
    return "bitcast";

  case Opcode::Global_Dec:
    return "global";
  case Opcode::Alloca:
    return "alloca";

  case Opcode::Phi:
    return "phi";
  }

  return "unknown";
}
} // namespace custom_ir