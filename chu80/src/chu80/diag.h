#ifndef DIAG_H_
#define DIAG_H_

#include "core/diag_core.h"

#define C80_ERRORS(X)                                                                              \
  X(C80_ERR_INVALID_CHAR, "invalid character: %c", ERROR)                                          \
  X(C80_ERR_INVALID_LABEL, "invaid label: %sv", ERROR)                                             \
  X(C80_ERR_INVALID_MOV, "invaid mov with 110B", ERROR)                                            \
  X(C80_ERR_LARGER_THAN_1_BYTE, "invalid immediate value: %d, which is larger than 1 byte", ERROR) \
  X(C80_ERR_INVALID_INT, "invalid integer", ERROR)                                                 \
  X(C80_ERR_UNDEFINED_SYMBOL, "undefined symbol", ERROR)                                           \
  X(C80_ERR_UNEXPECTED_EXPR, "unexpected expression", ERROR)                                       \
  X(C80_ERR_INVALID_REG, "invalid register", ERROR)

typedef enum {
#define X(a, _, __) a,
  C80_ERRORS(X)
#undef X
      __c80_diaginfos_len
} C80ErrorType;

extern const DiagInfo c80_diaginfos[__c80_diaginfos_len];

#endif
