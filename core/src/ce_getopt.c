#include "core/ce_getopt.h"
#include "core/strutils.h"
#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_OPTS 62
#define FORMAT_SPACES 20

typedef struct {
  Opt opts[MAX_OPTS];
  int argc;
  int curr;
  char** argv;
  bstr desc;
  bstr name;
  bstr usage;
} GetoptData;

static GetoptData ce_data = {
    .curr = 1,
    .argc = 0,
    .argv = NULL,
    .desc = NULL,
    .name = NULL,
    .usage = NULL,
    .opts = {{0}},
};

static int ce_translate(char ch) {
  if (ch >= 'a' && ch <= 'z')
    return ch - 'a';
  if (ch >= 'A' && ch <= 'Z')
    return 26 + (ch - 'A');
  if (ch >= '0' && ch <= '9')
    return 52 + (ch - '0');
  return -1;
}

static bool is_opt_empty(const Opt* opt) { return opt->shorthand == 0 && opt->longhand == NULL; }

[[noreturn]] void throw_cli_diag(DiagLevel lvl, const char* msg, ...) {
  va_list l;
  va_start(l, msg);
  fputs(ce_data.name, stderr);
  fputs(": ", stderr);
  print_diag_intro(lvl);
  vfprintf(stderr, msg, l);
  fputc('\n', stderr);
  va_end(l);
  exit(-1);
}

void print_cli_diag(DiagLevel lvl, const char* msg, ...) {
  va_list l;
  va_start(l, msg);
  fputs(ce_data.name, stderr);
  fputs(": ", stderr);
  print_diag_intro(lvl);
  vfprintf(stderr, msg, l);
  fputc('\n', stderr);
  va_end(l);
}

static Opt* get_opt(char ch) {
  int idx = ce_translate(ch);
  if (idx < 0)
    return NULL;
  return &ce_data.opts[idx];
}

void ce_add_meta(bstr name, bstr desc, bstr usage) {
  ce_data.desc = desc;
  ce_data.name = name;
  ce_data.usage = usage;
}

void ce_initopt(int argc, char** argv) {
  ce_data.argv = argv;
  ce_data.argc = argc;
  ce_data.curr = 1;
}

void ce_addopt(bstr longhand, char shorthand, char val_format, bstr desc) {
  Opt* opt = get_opt(shorthand);
  if (!opt)
    throw_cli_diag(ERROR, "shorthand isn't an alphanumeric character");
  if (!is_opt_empty(opt))
    throw_cli_diag(ERROR, "shorthand '%c' already exists", shorthand);
  *opt = (Opt){longhand, shorthand, val_format, desc};
}

void ce_printhelp(void) {
  puts("");
  if (ce_data.name && ce_data.desc)
    printf("%s: %s\n", ce_data.name, ce_data.desc);
  if (ce_data.usage)
    printf("Usage: %s\n", ce_data.usage);

  for (size_t i = 0; i < MAX_OPTS; i++) {
    Opt* opt = &ce_data.opts[i];
    if (!is_opt_empty(opt)) {
      int printed = printf("-%c, --%s", opt->shorthand, opt->longhand);
      int spaces = FORMAT_SPACES - printed;
      while (spaces-- > 0) {
        putchar(' ');
      }
      printf(": %s\n", opt->desc);
    }
  }
}

static void parse_opt(const Opt* opt, ParsedOpt* popt) {
  if (opt->val_format == 0) {
    popt->flag = true;
    return;
  }

  if (ce_data.curr == ce_data.argc) {
    throw_cli_diag(
        ERROR,
        "expected value of type %c, found nothing in option --%s",
        opt->val_format,
        opt->longhand);
    exit(-1);
  }

  switch (opt->val_format) {
  case 's': {
    popt->s = ce_data.argv[ce_data.curr++];
    break;
  }
  case 'd': {
    int res = parse_int(&popt->d, ce_data.argv[ce_data.curr++]);
    if (res < 0) {
      throw_cli_diag(
          ERROR,
          "invalid input `%s` for argument `--%s`, expected an integer",
          ce_data.argv[ce_data.curr - 1],
          opt->longhand);
    }
    break;
  }
  case 'f': {
    int res = parse_float(&popt->f, ce_data.argv[ce_data.curr++]);
    if (res < 0) {
      throw_cli_diag(
          ERROR,
          "invalid input `%s` for argument `--%s`, expected a float",
          ce_data.argv[ce_data.curr - 1],
          opt->longhand);
    }
    break;
  }
  default: {
    throw_cli_diag(ERROR, "invalid value specifier: %c", opt->val_format);
    abort();
  }
  }
}

bool ce_getopt(char* ch, ParsedOpt* popt) {
  assert(ce_data.name && "ce_add_meta() not called");

  *popt = (ParsedOpt){0};
  if (!ce_data.argv || !ce_data.argc) {
    throw_cli_diag(ERROR, "use ce_initopt before ce_getopt");
    abort();
  }
  if (ce_data.curr == ce_data.argc)
    return false;

  bstr str = ce_data.argv[ce_data.curr++];

  // arg doesn't start with '-' or is a lone '-'
  if (str[0] != '-' || strcmp(str, "-") == 0) {
    *ch = CE_PLAIN_VALUE;
    popt->s = str;
    return true;
  }

  size_t len = strlen(str);
  // arg starts with '-' and len == 2 (shorthand)
  if (len == 2) {
    char shorthand = str[1];
    Opt* opt = get_opt(shorthand);
    if (!opt || is_opt_empty(opt))
      throw_cli_diag(ERROR, "invalid argument: -%c", shorthand);
    *ch = shorthand;
    parse_opt(opt, popt);
    return true;
  }

  if (str[1] != '-')
    throw_cli_diag(ERROR, "unexpected option `%s`", str);

  for (size_t i = 0; i < MAX_OPTS; i++) {
    Opt* opt = &ce_data.opts[i];
    if (opt->longhand && strcmp(opt->longhand, str + 2) == 0) {
      *ch = opt->shorthand;
      parse_opt(opt, popt);
      return true;
    }
  }

  throw_cli_diag(ERROR, "unknown argument: `%s`", str);
  exit(-1);
}
