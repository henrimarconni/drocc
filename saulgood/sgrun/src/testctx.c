#include "core/stringbuilder.h"
#include "core/vec.h"
#include "platf_time.h"
#include "reproc/reproc.h"
#include "sgrun/loader.h"
#include "sgrun/runner.h"
#include "sgrun/sg_api.h"
#include "sgrun/sg_sleep.h"
#include "sgrun/sgprinter.h"
#include "sgrun/testctx.h"
#include <assert.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

SGTestCtx new_test_ctx(size_t id, struct SGTest* test, SGRunnerOptions* rs) {
  SGTestCtx ctx = {0};
  ctx.test = test;
  ctx.id = id;
  ctx.rs = rs;
  return ctx;
}

bool start_new_test_ctx(void* ctx) {
  SGTestCtx* testctx = ctx;
  char buf[1024];
  snprintf(buf, sizeof(buf), "%s:%zu", testctx->rs->lib.name, testctx->id);

  testctx->proc = reproc_new();

  int rc;
  if (testctx->rs->show_output) {
    reproc_options options = {
        .redirect.in.type = REPROC_REDIRECT_PARENT,
        .redirect.out.type = REPROC_REDIRECT_PARENT,
        .redirect.err.type = REPROC_REDIRECT_PARENT,
        .nonblocking = true,
    };

    rc = reproc_start(testctx->proc,
                      (const char*[]){testctx->rs->runner_exe, "-o", "-g", buf, NULL}, options);
  } else {
    reproc_options options = {
        .redirect.in.type = REPROC_REDIRECT_PARENT,
        .redirect.out.type = REPROC_REDIRECT_PIPE,
        .redirect.err.type = REPROC_REDIRECT_PIPE,
        .nonblocking = true,
    };

    rc = reproc_start(testctx->proc, (const char*[]){testctx->rs->runner_exe, "-g", buf, NULL},
                      options);
  }

  if (rc < 0)
    testctx->status = SGP_COULDNT_START;

  testctx->time = sgtime();
  return testctx->proc != NULL;
}

static void pump_pipe(SGTestCtx* ctx, REPROC_STREAM str, StringBuilder* b) {
  uint8_t buf[4096];
  int n = reproc_read(ctx->proc, str, buf, sizeof(buf));
  if (n < 0) {
    ctx->status = SGP_ERROR;
    return;
  }

  printf("%d\n", n);
  vec_resize(*b, b->n + n);
  memcpy(b->get + b->n, buf, n);
}

static void kill_proc_timeout(SGTestCtx* ctx) {
  int rc = reproc_kill(ctx->proc);
  if (rc < 0) {
    ctx->raw_status = rc;
    ctx->status = SGP_ERROR;
  } else {
    int status = reproc_wait(ctx->proc, REPROC_INFINITE);

    if (status < 0) {
      ctx->raw_status = status;
      ctx->status = SGP_ERROR;
    } else {
      ctx->proc = reproc_destroy(ctx->proc);
      ctx->status = SGP_TIMEOUT;
    }
  }
}

bool poll_test_ctx(void* ctx) {
  SGTestCtx* testctx = ctx;
  // Pump the pipes
  if (!testctx->rs->show_output) {
    reproc_event_source source = {
        .process = testctx->proc,
        .interests = REPROC_EVENT_OUT | REPROC_EVENT_ERR,
    };

    int ready = reproc_poll(&source, 1, 0);
    if (ready > 0) {
      if (source.events & REPROC_EVENT_OUT)
        pump_pipe(testctx, REPROC_STREAM_OUT, &testctx->out);
      if (source.events & REPROC_EVENT_ERR)
        pump_pipe(testctx, REPROC_STREAM_ERR, &testctx->err);
    }
  }

  // Timeout: Kill the process and mark it as failed
  if (sgtime() - testctx->time > testctx->rs->timeout) {
    kill_proc_timeout(testctx);
    sleep_ms(500);

    sgprint_test(&testctx->rs->printer, testctx);
    vec_destroy(testctx->err);
    vec_destroy(testctx->out);
    return false;
  }

  reproc_event_source source = {
      .process = testctx->proc,
      .interests = REPROC_EVENT_EXIT,
  };

  int ready = reproc_poll(&source, 1, 0);

  // Process stopped
  bool finished = ready > 0 && (source.events & REPROC_EVENT_EXIT) != 0;
  if (finished) {
    testctx->raw_status = reproc_wait(testctx->proc, 0);
    testctx->status = testctx->raw_status == 0 ? SGP_FINISHED : SGP_ERROR;
    sgprint_test(&testctx->rs->printer, testctx);
    reproc_destroy(testctx->proc);
    vec_destroy(testctx->err);
    vec_destroy(testctx->out);
    return false;
  }

  // continue
  return true;
}
