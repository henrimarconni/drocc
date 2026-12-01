add_library(
  skuld
  STATIC
  src/main.cpp
  src/Support/Arena.cpp
)

target_include_directories(skuld PUBLIC src)
