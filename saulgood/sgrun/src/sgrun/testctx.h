#ifndef TESTCTX_H_
#define TESTCTX_H_

#include "core/stringbuilder.h"
#include "reproc/reproc.h"
#include "sgrun/loader.h"
#include <stdbool.h>
#include <stddef.h>

#define IS_RUNNING(status) ((status) == REPROC_ETIMEDOUT)
#define IS_FINISHED(status) ((status) == 0)
#define HAS_ERROR(status) ((status) < 0)

typedef enum { SGP_RUNNING, SGP_FINISHED, SGP_COULDNT_START, SGP_ERROR, SGP_TIMEOUT } SGProcStatus;

/// Context for each job
typedef struct SGTestCtx {
  struct SGTest* test;
  SGRunnerOptions* rs;

  StringBuilder out;
  StringBuilder err;

  int raw_status;
  SGProcStatus status;
  reproc_t* proc;
  double time;
  size_t id;
} SGTestCtx;

SGTestCtx new_test_ctx(size_t id, struct SGTest* test, SGRunnerOptions* rs);
bool start_new_test_ctx(void* ctx);
bool poll_test_ctx(void* ctx);

#endif
