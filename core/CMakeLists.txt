

add_library(
  core STATIC
  src/ce_getopt.c
  src/span.c
  src/scanner.c
  src/srcman.c
  src/vmem_arena.c
  src/fs.c
  src/stringbuilder.c
  src/scanner.c
  src/clexer_utils.c
  src/diagnostics.c
  src/diag_core.c
  src/strutils.c
)

target_link_libraries(
  core
  PRIVATE
  drocc_warn
)

target_include_directories(
  core
  PUBLIC
  src
)
