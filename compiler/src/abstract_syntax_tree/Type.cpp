#include <Type.hpp>

Type *intType = new Type{DATA_TYPE::DATATYPE_INT, nullptr};
Type *floatType = new Type{DATA_TYPE::DATATYPE_FLOAT, nullptr};
Type *voidType = new Type{DATA_TYPE::DATATYPE_VOID, nullptr};
Type *stringType = new Type{DATA_TYPE::DATATYPE_STRING, nullptr};
Type *waitGroupType = new Type{DATA_TYPE::DATATYPE_WAITGROUP, nullptr};
Type *voidPtrType = new Type{DATA_TYPE::DATATYPE_POINTER,
                             new Type{DATA_TYPE::DATATYPE_VOID, nullptr}};

Type *makePointerType(Type *base) {
  return new Type{DATA_TYPE::DATATYPE_POINTER, base};
}

bool areTypesEqual(Type *a, Type *b) {
  if (!a || !b)
    return false;

  if (a->base != b->base)
    return false;

  if (a->base == DATA_TYPE::DATATYPE_POINTER) {
    return areTypesEqual(a->pointee, b->pointee);
  }

  return true;
}

bool isNumeric(Type *t) {
  return t->base == DATA_TYPE::DATATYPE_INT ||
         t->base == DATA_TYPE::DATATYPE_FLOAT;
}

bool isVoidPointer(Type *t) {
  if (t->base != DATA_TYPE::DATATYPE_POINTER)
    return false;
  if (t->pointee == nullptr)
    return false;
  return t->pointee->base == DATA_TYPE::DATATYPE_VOID;
}

bool isPointer(Type *t) { return t->base == DATA_TYPE::DATATYPE_POINTER; }
