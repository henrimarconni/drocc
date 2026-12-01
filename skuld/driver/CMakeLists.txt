add_executable(
  skuldc
  src/main.cpp
)

target_include_directories(skuldc PUBLIC src)
target_link_libraries(skuldc skuld)
