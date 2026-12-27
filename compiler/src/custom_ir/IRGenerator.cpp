#include <CustomIRGenerator.hpp>
#include <DominanceAnalysis.hpp>

namespace custom_ir {

IRGenerator::IRGenerator(SemanticAnalyser &semanticAnalyser,
                         IRBuilder &irBuilder, IRPrinter &IRPrinter)
    : semanticAnalyser(semanticAnalyser), builder(irBuilder),
      printer(IRPrinter) {
  module = std::make_unique<ModuleIR>();
  builder.setModule(module.get());
  namedValues.emplace_back();
  semanticAnalyser.ast.get()->codegen(*this);
  // printer.print(module);
}

Value *IRGenerator::toBool(Value *val) {
  if (!val || !val->dataType)
    throw std::runtime_error("Invalid value or type for toBool conversion");

  switch (val->dataType->base) {
  case DATA_TYPE::DATATYPE_BOOL:
    return val;
  case DATA_TYPE::DATATYPE_INT: {
    return builder.CreateBinary(Opcode::ICmpNE, val,
                                builder.CreateConstant(val->dataType, "0"),
                                new Type{DATA_TYPE::DATATYPE_BOOL, nullptr});
  }
  case DATA_TYPE::DATATYPE_FLOAT: {
    return builder.CreateBinary(Opcode::FCmpNE, val,
                                builder.CreateConstant(val->dataType, "0.0"),
                                new Type{DATA_TYPE::DATATYPE_BOOL, nullptr});
  }
  default:
    throw std::runtime_error("Unsupported type for toBool conversion");
  }
}

Value *IRGenerator::generateProgram(Program *prog) {
  for (auto &stmt : prog->statements) {
    if (auto *funcStmt = dynamic_cast<FunctionStmt *>(stmt.get())) {
      Function *func = module->createFunction("__user_" + funcStmt->identifier,
                                              funcStmt->dataType);
      for (size_t i = 0; i < funcStmt->arguments.size(); ++i) {
        const auto &[argName, argType] = funcStmt->arguments[i];
        func->addArg(module->allocateId(), argName, argType);
      }
    } else if (auto *declStmt = dynamic_cast<DeclarationStmt *>(stmt.get())) {
      declStmt->codegen(*this);
    }
  }

  for (auto &stmt : prog->statements) {
    if (dynamic_cast<DeclarationStmt *>(stmt.get())) {
      continue;
    }
    stmt->codegen(*this);
  }

  return nullptr;
}

Value *IRGenerator::generateExpressionStmt(ExpressionStmt *stmt) {
  if (namedValues.size() == 1)
    throw std::runtime_error("Unable to have expression as global");

  return stmt->expression->codegen(*this);
}

Value *IRGenerator::generateLiteral(LiteralExpr *expr) {
  DATA_TYPE dataType = expr->dataType->base;
  Type *type = new Type{dataType, nullptr};
  switch (dataType) {
  case DATA_TYPE::DATATYPE_INT:
  case DATA_TYPE::DATATYPE_FLOAT:
  case DATA_TYPE::DATATYPE_STRING:
    return builder.CreateConstant(type, expr->value);
  }

  throw std::runtime_error("Unknown literal type");
}

Value *IRGenerator::generateCast(CastExpr *expr) {
  Value *val = expr->expr->codegen(*this);
  if (!val)
    return nullptr;

  DATA_TYPE targetType = expr->dataType->base;
  DATA_TYPE oldType = val->dataType->base;
  if (oldType == targetType)
    return val;

  if (oldType == DATA_TYPE::DATATYPE_INT &&
      targetType == DATA_TYPE::DATATYPE_FLOAT) {

    return builder.CreateCast(val, new Type{targetType, nullptr});
  }
  if (oldType == DATA_TYPE::DATATYPE_FLOAT &&
      targetType == DATA_TYPE::DATATYPE_INT) {

    return builder.CreateCast(val, new Type{targetType, nullptr});
  }

  throw std::runtime_error("Unsupported cast");
}

Value *IRGenerator::generateBinary(BinaryExpr *expr) {

  if (expr->op == TOKEN_TYPE::ASSIGN) {
    if (!expr->left->isLValue())
      throw std::runtime_error("Left side of assignment is not assignable");

    Value *ptr = expr->left->codegenLValue(*this);
    Value *value = expr->right->codegen(*this);
    if (!value)
      return nullptr;

    if (ptr->dataType->base != DATA_TYPE::DATATYPE_POINTER)
      throw std::runtime_error(
          "error as the lvalue of assign is not a pointer");

    Type *ptrElemTy = ptr->dataType->pointee;

    if (!areTypesEqual(value->dataType, ptrElemTy)) {

      if (value->dataType->pointee != nullptr &&
          ptrElemTy->pointee != nullptr) {
        value = builder.CreateBitCast(value, ptrElemTy);
      } else if (value->dataType->base == DATA_TYPE::DATATYPE_BOOL &&
                 ptrElemTy->base == DATA_TYPE::DATATYPE_INT) {
        value = builder.CreateCast(value, intType);
      } else {
        throw std::runtime_error("Invalid type mismatch in assignment\n");
      }
    }

    builder.CreateStore(value, ptr);
    return value;
  }

  Value *L = expr->left->codegen(*this);
  Value *R = expr->right->codegen(*this);

  if (!L || !R)
    return nullptr;

  if (expr->op == TOKEN_TYPE::AND || expr->op == TOKEN_TYPE::OR) {
    L = toBool(L);
    R = toBool(R);
    Opcode op = (expr->op == TOKEN_TYPE::AND) ? Opcode::And : Opcode::Or;
    return builder.CreateBinary(op, L, R,
                                new Type{DATA_TYPE::DATATYPE_BOOL, nullptr});
  }

  bool isComparisionOp =
      (expr->op == TOKEN_TYPE::EQUAL || expr->op == TOKEN_TYPE::NOT_EQUAL ||
       expr->op == TOKEN_TYPE::LESS || expr->op == TOKEN_TYPE::GREATER);

  if (L->dataType->base == DATA_TYPE::DATATYPE_FLOAT) {
    Opcode op = floatOpcodeMap.at(expr->op);
    Type *resultType = isComparisionOp
                           ? new Type{DATA_TYPE::DATATYPE_BOOL, nullptr}
                           : L->dataType;
    return builder.CreateBinary(op, L, R, resultType);
  }

  Opcode op = intOpcodeMap.at(expr->op);
  Type *resultType = isComparisionOp
                         ? new Type{DATA_TYPE::DATATYPE_BOOL, nullptr}
                         : L->dataType;
  return builder.CreateBinary(op, L, R, resultType);
}

Value *IRGenerator::generateUnaryExpr(UnaryExpr *expr) {
  switch (expr->op) {

  case TOKEN_TYPE::ASTERISK: {
    Value *ptr = generateUnaryExprLValue(expr);
    if (!ptr)
      return nullptr;
    return builder.CreateLoad(ptr);
  }
  case TOKEN_TYPE::AMPERSAND: {
    return expr->operand->codegenLValue(*this);
  }
  case TOKEN_TYPE::MINUS: {
    Value *val = expr->operand->codegen(*this);
    if (!val)
      return nullptr;

    if (val->dataType->base == DATA_TYPE::DATATYPE_INT) {
      return builder.CreateBinary(Opcode::Sub,
                                  builder.CreateConstant(val->dataType, "0"),
                                  val, intType);
    } else if (val->dataType->base == DATA_TYPE::DATATYPE_FLOAT) {
      return builder.CreateBinary(Opcode::FSub,
                                  builder.CreateConstant(val->dataType, "0.0"),
                                  val, floatType);
    } else {
      throw std::runtime_error("Unsupported type for unary minus");
    }
  }
  default:
    throw std::runtime_error("Unsupported unary operator\n");
  }
}

Value *IRGenerator::generateUnaryExprLValue(UnaryExpr *expr) {
  switch (expr->op) {

  case TOKEN_TYPE::ASTERISK: {
    Value *ptr = expr->operand->codegen(*this);
    if (!ptr)
      return nullptr;

    if (ptr->dataType->pointee == nullptr) {
      throw std::runtime_error("Cannot dereference non-pointer\n");
    }

    return ptr;
  }

  default:
    throw std::runtime_error("Unsupported unary operator for lvalue\n");
  }
}

Value *IRGenerator::generateVariable(VariableExpr *expr) {
  Value *ptr = generateVariableLValue(expr);
  return builder.CreateLoad(ptr);
}

Value *IRGenerator::generateVariableLValue(VariableExpr *expr) {
  Value *ptr = nullptr;
  for (auto it = namedValues.rbegin(); it != namedValues.rend(); ++it) {
    auto found = it->find(expr->name);
    if (found != it->end()) {
      ptr = found->second;
      break;
    }
  }

  if (!ptr) {
    throw std::runtime_error("Unknown variable: " + expr->name + "\n");
  }
  return ptr;
}

Value *IRGenerator::generateDeclaration(DeclarationStmt *stmt) {
  Type *varType = stmt->dataType;
  Value *initValue = nullptr;

  if (stmt->expr) {
    initValue = stmt->expr->codegen(*this);
  } else {
    if (varType->pointee != nullptr) {
      initValue = builder.CreateConstant(varType, "null");
    } else if (varType->base == DATA_TYPE::DATATYPE_INT) {
      initValue = builder.CreateConstant(varType, "0");
    } else if (varType->base == DATA_TYPE::DATATYPE_FLOAT) {
      initValue = builder.CreateConstant(varType, "0.0");
    } else {
      throw std::runtime_error("Unsupported type for default initialization");
    }
  }

  if (builder.isInsertPointNull()) {

    auto *constant = dynamic_cast<Constant *>(initValue);

    if (!constant) {
      throw std::runtime_error("Global initializer must be constant");
    }
    GlobalVariable *global = module->createGlobal(varType, constant);
    namedValues.back()[stmt->identifier] = global;
    return global;
  }
  if (!areTypesEqual(initValue->dataType, varType)) {
    if (isPointer(initValue->dataType) && isPointer(varType)) {
      initValue = builder.CreateBitCast(initValue, varType);
    } else if (initValue->dataType->base == DATA_TYPE::DATATYPE_BOOL &&
               varType->base == DATA_TYPE::DATATYPE_INT) {
      initValue = builder.CreateCast(initValue, varType);
    } else {
      throw std::runtime_error("Type mismatch in variable declaration");
    }
  }
  AllocaInst *alloca = builder.CreateAlloca(varType);
  builder.CreateStore(initValue, alloca);
  namedValues.back()[stmt->identifier] = alloca;
  return alloca;
}

} // namespace custom_ir