#ifndef CODEGEN_H
#define CODEGEN_H

#include "core/srcman.h"
#include "saulgen/parser.h"
#include "core/stringbuilder.h"

typedef struct {
  StringBuilder output;
  SourceManager* sman;
  size_t test_len;
  bool add_line_num;
} SGCodegen;

void generate_code(SGCodegen* c, ParserState* state, bool add_line_num);
void codegen_destroy(SGCodegen* c);

#endif
