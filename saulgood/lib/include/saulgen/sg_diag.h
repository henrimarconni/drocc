#ifndef SG_DIAG_H
#define SG_DIAG_H

#include "core/diag_core.h"

#define ERRORS(X)                                                                                  \
  X(SG_ERR_CANT_OPEN_FILE, "Cannot open file: `%s`", ERROR)                                        \
  X(SG_ERR_UNEXPECTED_EOF, "Unexpected End-Of-File", ERROR)                                        \
  X(SG_ERR_UNEXPECTED_TOK, "Expected `%sv`, found `%sv`", ERROR)                                   \
  X(SG_ERR_UNEXPECTED_CHAR, "Unexpected character: `%sv` found", ERROR)                            \
  X(SG_ERR_UNEXPECTED_KEYW, "Unexpected keyword `%sv`, expected one of `$c` or `$test`", ERROR)    \
  X(SG_ERR_NEWLINE_AFTER_BLOCK, "Newline is necessary just after a block `{` start", ERROR)

typedef enum {
#define X(a, _, __) a,
  ERRORS(X)
#undef X
      __sg_diagtype_len
} SGDiagType;

extern const DiagInfo sg_diaginfos[__sg_diagtype_len];

#endif
