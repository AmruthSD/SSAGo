#include <CustomIRGenerator.hpp>

#include <CommonExternalFunctions.hpp>

namespace custom_ir {

Value *IRGenerator::generateFunction(FunctionStmt *func) {

  if (namedValues.size() != 1)
    throw std::runtime_error("Unable to have function as non global");

  Type *functionType = func->dataType;

  Function *function = module->getFunction("__user_" + func->identifier);
  if (!function)
    throw std::runtime_error("Function not found in module: " +
                             func->identifier);

  BasicBlockIR *entry = function->createBlock("entry");

  builder.setInsertPoint(entry);
  namedValues.emplace_back();

  int idx = 0;
  for (auto &arg : function->args) {
    Argument *argValue = arg.get();
    AllocaInst *alloca = builder.CreateAlloca(argValue->dataType);
    builder.CreateStore(argValue, alloca);
    namedValues.back()[func->arguments[idx].first] = alloca;
    idx++;
  }

  func->body.get()->codegen(*this);

  for (auto &blockPtr : function->blocks) {
    BasicBlockIR *block = blockPtr.get();
    if (!block->hasTerminator()) {
      builder.setInsertPoint(block);
      Type *returnType = function->functionType;
      if (returnType->base == DATA_TYPE::DATATYPE_VOID) {
        builder.CreateReturn(nullptr);
      } else if (isPointer(returnType) ||
                 returnType->base == DATA_TYPE::DATATYPE_WAITGROUP) {
        builder.CreateReturn(builder.CreateConstant(returnType, "null"));
      } else if (returnType->base == DATA_TYPE::DATATYPE_INT) {
        builder.CreateReturn(builder.CreateConstant(returnType, "0"));
      } else if (returnType->base == DATA_TYPE::DATATYPE_FLOAT) {
        builder.CreateReturn(builder.CreateConstant(returnType, "0.0"));
      } else {
        throw std::runtime_error("Unsupported return type for function: " +
                                 func->identifier);
      }
    }
  }

  namedValues.pop_back();

  builder.ClearInsertionPoint();
  return nullptr;
}

Value *IRGenerator::generateBlock(BlockStmt *block) {
  if (namedValues.size() == 1)
    throw std::runtime_error("Unable to have block as global");
  namedValues.emplace_back();

  for (auto &stmt : block->body) {
    if (builder.GetInsertBlock()->hasTerminator()) {
      break;
    }
    stmt->codegen(*this);
  }

  namedValues.pop_back();
  return nullptr;
}

Value *IRGenerator::generateReturn(ReturnStmt *stmt) {
  Function *function = builder.GetInsertBlock()->parent;
  Type *returnType = function->functionType;

  if (returnType->base == DATA_TYPE::DATATYPE_VOID) {
    if (stmt->expr != nullptr) {
      throw std::runtime_error("Cannot return a value from void function\n");
    }
    return builder.CreateReturn(nullptr);
  }

  if (stmt->expr == nullptr) {
    throw std::runtime_error("Non-void function must return a value\n");
  }

  Value *retValue = stmt->expr->codegen(*this);
  if (!retValue)
    return nullptr;

  if (!areTypesEqual(retValue->dataType, returnType)) {
    if ((returnType->base == DATA_TYPE::DATATYPE_FLOAT &&
         retValue->dataType->base == DATA_TYPE::DATATYPE_INT) ||
        (returnType->base == DATA_TYPE::DATATYPE_INT &&
         retValue->dataType->base == DATA_TYPE::DATATYPE_FLOAT) ||
        (returnType->base == DATA_TYPE::DATATYPE_INT &&
         retValue->dataType->base == DATA_TYPE::DATATYPE_BOOL)) {

      retValue = builder.CreateCast(retValue, returnType);
    } else if (isPointer(retValue->dataType) && isPointer(returnType)) {
      retValue = builder.CreateBitCast(retValue, returnType);
    } else {
      throw std::runtime_error("Return type mismatch\n");
    }
  }
  return builder.CreateReturn(retValue);
}

Value *IRGenerator::generateFunctionCall(CallExpr *expr) {

  auto *var = dynamic_cast<VariableExpr *>(expr->callee.get());
  if (!var)
    throw std::runtime_error("Invalid function call target in codegen");

  std::string functionName = var->name;
  std::vector<Value *> args;
  args.reserve(expr->arguments.size());

  for (auto &arg : expr->arguments) {
    Value *argVal = arg->codegen(*this);
    if (!argVal)
      throw std::runtime_error("Failed to generate argument in call to " +
                               functionName);
    args.push_back(argVal);
  }

  if (external_functions.find(functionName) == external_functions.end())
    functionName = "__user_" + functionName;
  else {
    return builder.CreateCallExternal(functionName, args, expr->dataType);
  }

  Function *function = module->getFunction(functionName);
  if (!function)
    throw std::runtime_error("LLVM function not found: " + functionName);

  return builder.CreateCall(function, args);
}

Value *IRGenerator::generateSizeofExpr(SizeofExpr *expr) {
  return builder.CreateConstantSizeOf(expr->targetType);
}

} // namespace custom_ir