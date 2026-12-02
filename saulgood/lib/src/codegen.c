#include "core/ce_getopt.h"
#include "core/srcman.h"
#include "core/stringbuilder.h"
#include "core/stringdef.h"
#include "core/vec.h"
#include "saulgen/codegen.h"
#include "saulgen/parser.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>

static void appendf(StringBuilder* b, bstr fstr, ...) {
  va_list args;
  va_start(args, fstr);
  while (*fstr != '\0') {
    if (*fstr != '%')
      vec_push(*b, *(fstr++));
    else {
      switch (*++fstr) {
      case 's': {
        append_sv(b, va_arg(args, StringView));
        break;
      }
      case 'd': {
        char buf[32];
        snprintf(buf, sizeof(buf), "%d", va_arg(args, int));
        append_str(b, buf);
        break;
      }
      default:
        throw_cli_diag(ERROR, "unreachable: invalid specifier: %c\n", *fstr);
      }
      fstr++;
    }
  }
  va_end(args);
}

static void gen_from_test(SGCodegen* c, Test* test) {
  SMSpanInfo info = sman_info(c->sman, test->name.span);
  appendf(&c->output, "\n// %s : %s\nEXTERN_C void %s(void);\n", test->desc.sv, test->group.sv,
          test->name.sv);
  if (c->add_line_num)
    appendf(&c->output, "#line %d\n", info.row);
  appendf(&c->output, "EXPORT_API void %s(void) {%s}\n", test->name.sv, test->body.sv);
  c->test_len++;
}

static void gen_from_node(SGCodegen* c, SGCodegenNode* node) {
  switch (node->type) {
  case CG_CBLOCK:
    SMSpanInfo info = sman_info(c->sman, node->c_code.span);
    // $c { 's line no = info.row, actual code line no = info.row + 1
    if (c->add_line_num)
      appendf(&c->output, "\n#line %d", info.row + 1);
    append_sv(&c->output, node->c_code.sv);
    break;
  case CG_TEST:
    gen_from_test(c, &node->test);
    break;
  }
}

static void gen_from_file(SGCodegen* c, TestFile* file) {
  for (size_t i = 0; i < file->nodes.n; i++)
    gen_from_node(c, &file->nodes.get[i]);
}

static void declare_test_list(SGCodegen* c, ParserState* state) {
  append_str(&c->output, "\nEXPORT_API struct SGTest saulgood_tests[] = {\n");
  for (size_t i = 0; i < state->files.n; i++) {
    TestFile file = state->files.get[i];
    for (size_t j = 0; j < file.nodes.n; j++) {
      SGCodegenNode node = file.nodes.get[j];
      if (node.type == CG_CBLOCK)
        continue;
      appendf(&c->output, "  {\"%s\", \"%s\", %s, &%s},\n", node.test.name.sv, node.test.group.sv,
              node.test.desc.sv, node.test.name.sv);
    }
  }
  append_str(&c->output, "};\n");
}

// #embed doesnt null terminate
char runner_api_code[] = {
#include "sg_api_data.inc"
    , '\0'};

void generate_code(SGCodegen* c, ParserState* state, bool add_line_num) {
  c->sman = state->sman;
  c->test_len = 0;
  c->add_line_num = add_line_num;

  append_str(&c->output, runner_api_code);

  for (size_t i = 0; i < state->files.n; i++)
    gen_from_file(c, &state->files.get[i]);

  append_str(&c->output, "\n#ifdef __cplusplus\nextern \"C\" {\n#endif\n");
  declare_test_list(c, state);
  appendf(&c->output, "\nEXPORT_API uint32_t sg_test_len = %d;\n", c->test_len);
  append_str(&c->output, "\n#ifdef __cplusplus\n}\n#endif\n");

  append_ch(&c->output, '\0');
}

void codegen_destroy(SGCodegen* c) {
  if (c->output.get)
    vec_destroy(c->output);
}
