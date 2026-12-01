#ifndef AMALGAMATE_H
#define AMALGAMATE_H

#include "core/stringbuilder.h"
#include "core/vmem_arena.h"
#include "core/srcman.h"

typedef vec(bstr) IncludeDirVec;
typedef vec(bstr) InputFIleVec;

typedef struct {
  StringBuilder output;
  IncludeDirVec idirs;
  InputFIleVec files;
  SourceManager* sman;
  VMEMArena* arena;
} Amalgamator;

StringBuilder amalgamate(Amalgamator* a);
void amalgamator_free(Amalgamator* a);

#endif
