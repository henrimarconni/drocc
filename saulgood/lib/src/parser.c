#include "core/clexer_utils.h"
#include "core/diagnostics.h"
#include "core/scanner.h"
#include "core/span.h"
#include "core/srcman.h"
#include "core/stringdef.h"
#include "core/vec.h"
#include "saulgen/parser.h"
#include "saulgen/sg_diag.h"
#include <ctype.h>
#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

bstr toktype_to_str[] = {"Block", "String", "Identifier", "`(`", "`)`", "`:`"};

static void skip_comment(SrcScanner* file) {
  if (peekch(file) == '#') {
    while (peekch(file) != '\n' && peekch(file) != EOF) {
      nextch(file);
    }
  }
}

static void skip_unwanted(SrcScanner* file) {
  while (true) {
    skip_space(file);
    if (peekch(file) != '#')
      break;
    skip_comment(file);
  }
}

static SGToken tok_block(Parser* p) {
  nextch(&p->scanner); // skip {
  Span span = span_begin(&p->scanner);
  skip_space_except_newlines(&p->scanner);

  // To simplify line tracking
  if (peekch(&p->scanner) != '\n') {
    span_end(&span, &p->scanner);
    throw_diag(&p->engine, span, SG_ERR_NEWLINE_AFTER_BLOCK);
  }

  int depth = 1;
  while (depth > 0) {
    if (skip_c_comments(&p->scanner) < 0)
      throw_diag(&p->engine, span, SG_ERR_UNEXPECTED_EOF);
    else if (peekch(&p->scanner) == '"') {
      if (lex_cstr(&p->scanner) < 0)
        throw_diag(&p->engine, span, SG_ERR_UNEXPECTED_EOF);
    }

    int ch = nextch(&p->scanner);

    if (ch == EOF)
      throw_diag(&p->engine, span, SG_ERR_UNEXPECTED_EOF);
    else if (ch == '{')
      depth++;
    else if (ch == '}')
      depth--;
  }
  span_end(&span, &p->scanner);
  span.len--; // skip last }
  StringView sv = span_sv(p->scanner.sman, span);
  return (SGToken){TOK_BLOCK, sv, span};
}

#define is_id_start(ch) (isalpha((ch)) || (ch) == '_' || (ch) == '$')
#define is_id_body(ch) (isalnum((ch)) || (ch) == '_')

static SGToken tok_id(Parser* p) {
  Span span = span_begin(&p->scanner);
  nextch(&p->scanner); // first character
  int ch = peekch(&p->scanner);
  while (is_id_body(ch)) {
    nextch(&p->scanner);
    ch = peekch(&p->scanner);
  }
  span_end(&span, &p->scanner);
  StringView sv = span_sv(p->scanner.sman, span);
  return (SGToken){TOK_ID, sv, span};
}

static SGToken tok_str(Parser* p) {
  Span span = span_begin(&p->scanner);
  if (lex_cstr(&p->scanner) < 0)
    throw_diag(&p->engine, span, SG_ERR_UNEXPECTED_EOF);
  span_end(&span, &p->scanner);
  StringView sv = span_sv(p->scanner.sman, span);
  return (SGToken){TOK_STR, sv, span};
}

static SGToken tok_simple(Parser* p, SGTokenType type, int ch, Span span) {
  (void)ch;
  span.len = 1;
  StringView sv = span_sv(p->scanner.sman, span);
  return (SGToken){type, sv, span};
}

// \t\t\t$
//       ^ (after skip_unwanted)
//        ^ (after nextch)
static SGToken get_tok(Parser* p) {
  skip_unwanted(&p->scanner);
  Span span = span_begin(&p->scanner);
  int ch = peekch(&p->scanner);

  switch (ch) {
  case '{':
    return tok_block(p);
  case '"':
    return tok_str(p);
  case ':':
    return tok_simple(p, TOK_COLON, nextch(&p->scanner), span);
  case '(':
    return tok_simple(p, TOK_LPAREN, nextch(&p->scanner), span);
  case ')':
    return tok_simple(p, TOK_RPAREN, nextch(&p->scanner), span);
  default:
    if (is_id_start(ch))
      return tok_id(p);
    span_end(&span, &p->scanner);
    throw_diag(&p->engine, span, SG_ERR_UNEXPECTED_CHAR, ch);
  }
}

static SGToken expect_tok(Parser* p, SGTokenType type) {
  SGToken tok = get_tok(p);
  if (tok.type != type)
    throw_diag(&p->engine, tok.span, SG_ERR_UNEXPECTED_TOK, toktype_to_str[type], tok.sv);
  return tok;
}

static void parse_cblock(Parser* p) {
  SGCodegenNode node = {0};
  SGToken block = expect_tok(p, TOK_BLOCK);
  node.span = block.span;
  node.c_block = block.sv;
  node.type = CG_CBLOCK;
  vec_push(p->nodes, node);
}

// Syntax: $test "description" : TestGroup(test_name) {...}
static void parse_test(Parser* p) {
  SGCodegenNode node = {0};
  node.type = CG_TEST;

  node.test.desc = expect_tok(p, TOK_STR);
  expect_tok(p, TOK_COLON);
  node.test.group = expect_tok(p, TOK_ID);
  expect_tok(p, TOK_LPAREN);
  node.test.name = expect_tok(p, TOK_ID);
  expect_tok(p, TOK_RPAREN);
  node.test.body = expect_tok(p, TOK_BLOCK);
  node.span = node.test.body.span;

  vec_push(p->nodes, node);
}

static void parse_keyw(Parser* p, SGToken keyw) {
  if (span_str_cmp(p->scanner.sman, keyw.span, "$c"))
    parse_cblock(p);
  else if (span_str_cmp(p->scanner.sman, keyw.span, "$test"))
    parse_test(p);
  else
    throw_diag(&p->engine, keyw.span, SG_ERR_UNEXPECTED_KEYW, keyw.sv);
}

void parse(Parser* p, SourceManager* sman, bstr file, jmp_buf* onerror) {
  p->sman = sman;
  p->engine = new_engine(sg_diaginfos, __sg_diagtype_len, sman, onerror);

  if (!sman_open(&p->scanner, sman, file))
    throw_diag(&p->engine, NULL_SPAN, SG_ERR_CANT_OPEN_FILE, file);

  while (true) {
    skip_unwanted(&p->scanner);
    if (peekch(&p->scanner) == EOF)
      break;
    SGToken token = get_tok(p);
    parse_keyw(p, token);
  }
}

void parser_free(Parser* p) { vec_destroy(p->nodes); }
