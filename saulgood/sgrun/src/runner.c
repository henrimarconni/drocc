#include "core/vmem_arena.h"
#include "sgrun/loader.h"
#include "sgrun/runner.h"
#include "sgrun/sg_api.h"
#include "sgrun/sg_scheduler.h"
#include "sgrun/sgprinter.h"
#include "sgrun/testctx.h"
#include <assert.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

// Run an individual test using -g option
static void sg_run_test(SGRunnerOptions* rs, uint32_t id) {
  if (id >= rs->lib.tests_len)
    return;

  struct SGTest test = rs->lib.tests[id];
  test.fn();
}

// Run the full test library parallely
// Runs child processes underneath for isolation
static void sg_test_lib(SGRunnerOptions* rs) {
  rs->printer = sgprinter_init(rs->lib.name, rs, rs->lib.tests_len);
  SGJScheduler sched = sgjs_new(rs->max_jobs);
  sgprint_lib_intro(&rs->printer);

  // Submit all tests as tasks
  VMEMArena* arena = vmarena_new(128 * 1024);
  for (uint32_t i = 0; i < rs->lib.tests_len; i++) {
    SGTestCtx* ctx = vmarena_alloc(arena, sizeof(SGTestCtx));
    *ctx = new_test_ctx(i, &rs->lib.tests[i], rs);
    sgjs_submit(&sched, ctx, poll_test_ctx, start_new_test_ctx);
  }

  sgjs_await(&sched);

  sgjs_free(&sched);
  sgprint_lib_result(&rs->printer);
  vmarena_free(arena);

  rs->success = rs->printer.failed > 0 ? false : true;
}

void execute_args(SGRunnerOptions* rs) {
  if (rs->test_ids.n > 0) {
    for (uint32_t i = 0; i < rs->test_ids.n; i++) {
      sg_load(rs, rs->test_ids.get[i].name);
      sg_run_test(rs, rs->test_ids.get[i].id);
      sg_unload(&rs->lib);
    }
    return;
  }

  for (uint32_t i = 0; i < rs->test_libs.n; i++) {
    sg_load(rs, rs->test_libs.get[i]);
    sg_test_lib(rs);
    sg_unload(&rs->lib);
  }
}
