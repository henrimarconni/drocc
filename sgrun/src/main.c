#include "core/ce_getopt.h"
#include "sgrun/loader.h"
#include "sgrun/runner.h"
#include <setjmp.h>
#include <signal.h>
#include <stdlib.h>

static void handler(int sig) { throw_cli_diag(ERROR, "sgrun: caught signal %d", sig); }

int main(int argc, char** argv) {
  int std_signals[] = {SIGINT, SIGILL, SIGABRT, SIGFPE, SIGSEGV, SIGTERM};
  for (int i = 0; i < 6; i++)
    signal(std_signals[i], handler);

  ce_initopt(argc, argv);
  ce_add_meta("sgrun", "SaulGood Test Runner", "./sgrun libtest1.so libtest2.so");
  ce_addopt("help", 'h', 0, "Print help");
  ce_addopt("run-fn", 'g', 's', "Runs a test from a specific library and exits");
  ce_addopt("jobs", 'j', 'd', "Specify maximum concurrent jobs");
  ce_addopt("show-output", 'p', 0, "Print the test output without capturing it");
  ce_addopt("timeout-ms", 't', 'd', "Set maximum timeout (in milliseconds)");

  jmp_buf onerror;
  SGRunnerOptions rs;

  if (setjmp(onerror) != 0) {
    free_sgrun_opts(&rs);
    ce_printhelp();
    exit(-1);
  }
  rs = sg_parse_args(argv);
  validate_args(&rs);
  execute_args(&rs);

  free_sgrun_opts(&rs);
}
