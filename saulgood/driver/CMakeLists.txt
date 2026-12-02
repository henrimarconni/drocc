add_executable(
  saulgood
  main.c
)

target_link_libraries(
  saulgood
  PRIVATE
  saulgen
)
