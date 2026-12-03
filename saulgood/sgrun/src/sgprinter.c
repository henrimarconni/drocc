#include "core/stringdef.h"
#include "reproc/reproc.h"
#include "sgrun/runner.h"
#include "sgrun/sgprinter.h"
#include "sgrun/testctx.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define HEADING_WIDTH 80U

PRINT_ATTR(2, 3)
static void print_heading(char ch, bstr fmt, ...) {
  char title[512];

  va_list args;
  va_start(args, fmt);
  int len = vsnprintf(title, sizeof(title), fmt, args);
  va_end(args);

  uint32_t used = (uint32_t)len + 4; // two spaces on each side
  if (used >= HEADING_WIDTH) {
    size_t max_title = HEADING_WIDTH - 4;

    if (max_title > 3) {
      memcpy(title + max_title - 3, "...", 3);
      title[max_title] = '\0';
    }

    printf("  %s  \n", title);
    return;
  }
  size_t dash_total = (used >= HEADING_WIDTH) ? 0 : HEADING_WIDTH - used;

  size_t left = dash_total / 2;
  size_t right = dash_total - left;

  for (size_t i = 0; i < left; i++)
    putchar(ch);

  printf("  %s  ", title);

  for (size_t i = 0; i < right; i++)
    putchar(ch);

  putchar('\n');
}

SGPrinter sgprinter_init(bstr lib_name, SGRunnerOptions* rs, size_t total) {
  SGPrinter sgp = {0};
  sgp.lib_name = lib_name;
  sgp.total = total;
  sgp.rs = rs;
  return sgp;
}

void sgprint_lib_intro(SGPrinter* sgp) {
  print_heading('=', "Test Library: %s", sgp->rs->lib.name);
  printf("| Tests    |%6d |\n", sgp->rs->lib.tests_len);
  printf("| Max Jobs |%6d |\n", sgp->rs->max_jobs);
  printf("| Verbose  |%6s |\n\n", sgp->rs->show_output ? "true" : "false");
  sgp->fmt_width = snprintf(NULL, 0, "%d", sgp->rs->lib.tests_len);
}

void sgprint_failed(SGPrinter* sgp, SGTestCtx* ctx) {
  // print captured output only when --show-output isnt set and theres a failure
  // else it prints everything automatically
  if (!sgp->rs->show_output) {
    ostr err = ctx->err.get;
    ostr out = ctx->out.get;

    if (err && strlen(err) > 0)
      printf("stderr:\n%s\n", err);
    if (out && strlen(out) > 0)
      printf("stdout:\n%s\n", out);
  }
}

void sgprint_test(SGPrinter* sgp, SGTestCtx* ctx) {
  printf("[%*zu/%*d] %-40s", sgp->fmt_width, ctx->id + 1, sgp->fmt_width, sgp->rs->lib.tests_len,
         ctx->test->name);

  if (ctx->status == SGP_TIMEOUT) {
    sgp->failed++;
    printf("KILLED (timeout)\n");
    sgprint_failed(sgp, ctx);
  } else if (ctx->status == SGP_FINISHED) {
    printf("PASS\n");
    sgp->passed++;
  } else {
    sgp->failed++;
    printf("FAILED: ");
    reproc_strerror(ctx->raw_status);
    sgprint_failed(sgp, ctx);
  }
}

void sgprint_lib_result(SGPrinter* sgp) {
  putchar('\n');
  print_heading('-', "Summary");
  printf("Library : %s\n", sgp->lib_name);
  printf("Total   : %zu\n", sgp->total);
  printf("Passed  : %zu\n", sgp->passed);
  printf("Failed  : %zu\n", sgp->failed);

  if (sgp->failed == 0)
    printf("\nResult  : PASS\n");
  else
    printf("\nResult  : FAIL\n");

  putchar('\n');
}
