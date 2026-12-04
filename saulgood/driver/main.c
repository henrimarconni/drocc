#include "core/ce_getopt.h"
#include "core/diag_core.h"
#include "core/fs.h"
#include "core/srcman.h"
#include "core/stringdef.h"
#include "core/vmem_arena.h"
#include "saulgen/codegen.h"
#include "saulgen/parser.h"
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>

typedef enum { SGCLI_INVALID_ARG = -1, SGCLI_FILE_DOESNT_EXIST = -2 } SGCLIError;

static void parse_args(bstr* outfile, bstr* input, bool* add_line_no) {
  char ch;
  ParsedOpt popt;
  while (ce_getopt(&ch, &popt)) {
    switch (ch) {
    case 'o': {
      *outfile = popt.s;
      break;
    }
    case 'h': {
      ce_printhelp();
      break;
    }
    case 't': {
      *add_line_no = true;
      break;
    }
    case CE_PLAIN_VALUE: {
      if (*input)
        throw_cli_diag(
            ERROR, "input file `%s` already specified. note: you also added another input file: %s",
            *input, popt.s);
      *input = popt.s;
      break;
    }
    default:
      throw_cli_diag(ERROR, "invalid argument: %c", ch);
    }
  }
  if (!*input)
    throw_cli_diag(ERROR, "no input file specified");
}

static int emit_output(SGCodegen* c, bstr outfile) {
  if (!outfile) {
    printf("%s\n", c->output.get);
    return 0;
  }
  int res = write_out(outfile, c->output.get);
  if (res < 0)
    throw_cli_diag(ERROR, "cannot open file for writing: %s", outfile);
  return 0;
}

int main(int argc, char** argv) {
  ce_initopt(argc, argv);
  ce_add_meta("saulgood", "A clever C/C++ unit testing dsl", "./saulgood unittest.test -o out.c");
  ce_addopt("output", 'o', 's', "Specify output file");
  ce_addopt("directory", 'd', 's', "Walks a directory and amalgamates all tests together");
  ce_addopt("track-line", 't', 0, "Add line tracking to the output code. (using #line)");
  ce_addopt("help", 'h', 0, "Print help message");

  jmp_buf onerror;
  if (setjmp(onerror) != 0) {
    ce_printhelp();
    return -1;
  }

  bstr input = NULL;
  bstr outfile = NULL;
  bool add_line_no = false;

  parse_args(&outfile, &input, &add_line_no);

  SourceManager* sman = sman_new();
  VMEMArena* arena = vmarena_new(128 * 1024);
  Parser p = {0};
  p.arena = arena;

  SGCodegen c = {0};
  if (setjmp(onerror) == 0) {
    parse(&p, sman, input, &onerror);
    generate_code(&c, &p, add_line_no);
    emit_output(&c, outfile);
  }
  codegen_destroy(&c);
  parser_free(&p);
  vmarena_free(arena);
  sman_free(sman);
}
