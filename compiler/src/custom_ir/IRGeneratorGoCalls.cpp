#include <CustomIRGenerator.hpp>

custom_ir::Value *custom_ir::IRGenerator::generateGoFunc(GoStmt *stmt) {
  std::string funcName = stmt->callee;

  if (external_functions.find(funcName) != external_functions.end()) {
    throw std::runtime_error("Cannot call external function in go statement: " +
                             funcName);
  }

  Function *func = module->getFunction("__user_" + funcName);
  if (!func)
    throw std::runtime_error("Function not found in module: " + funcName);

  std::vector<custom_ir::Value *> args;
  args.reserve(stmt->arguments.size());

  for (auto &arg : stmt->arguments) {
    custom_ir::Value *argVal = arg->codegen(*this);
    if (!argVal)
      throw std::runtime_error("Failed to generate argument in call to " +
                               funcName);
    args.push_back(argVal);
  }

  return builder.CreateGoCall(func, args);
}
