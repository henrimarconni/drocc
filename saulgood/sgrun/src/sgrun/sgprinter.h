#ifndef SGPRINTER_H_
#define SGPRINTER_H_

#include "core/stringdef.h"
#include "sgrun/loader.h"
#include <stddef.h>

typedef struct {
  bstr lib_name;
  size_t total;
  size_t passed;
  size_t failed;
  int fmt_width;
  SGRunnerOptions* rs;
} SGPrinter;

typedef struct SGTestCtx SGTestCtx;

SGPrinter sgprinter_init(bstr lib_name, SGRunnerOptions* rs, size_t total);
void sgprint_lib_intro(SGPrinter* sgp);
void sgprint_lib_result(SGPrinter* sgp);
void sgprint_failed(SGPrinter* sgp, SGTestCtx* ctx);
void sgprint_test(SGPrinter* sgp, SGTestCtx* ctx);

#endif
