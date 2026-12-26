#pragma once

#include <CustomIR.hpp>
#include <fstream>
#include <iostream>

namespace custom_ir {
class IRPrinter {
public:
  static void print(ModuleIR *module, std::ostream &outStream = std::cout);
  static void printToFile(ModuleIR *module, const std::string &filename);

private:
  static void printFunction(Function *func, std::ostream &outStream);
  static void printBasicBlock(BasicBlockIR *bb, std::ostream &outStream);
  static void printInstruction(Instruction *inst, std::ostream &outStream);
  static std::string formatValue(Value *val);
  static std::string opcodeToString(Opcode op);
};
} // namespace custom_ir
