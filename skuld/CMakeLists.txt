set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SILC_GNU_CLANG_FLAGS
  -Wall
  -Wextra
  -Wpedantic
  $<$<BOOL:${SILC_ENABLE_WERROR}>:-Werror>
  $<$<NOT:$<BOOL:${SILC_ENABLE_RTTI}>>:-fno-rtti>
  $<$<NOT:$<BOOL:${SILC_ENABLE_EH}>>:-fno-exceptions>
)

set(SILC_CLANG_ONLY_FLAGS
  -Wglobal-constructors
  -Wexit-time-destructors
)

set(SILC_MSVC_FLAGS
  /W4
  $<$<BOOL:${SILC_ENABLE_WERROR}>:/WX>
  $<$<NOT:$<BOOL:${SILC_ENABLE_RTTI}>>:/GR->
  $<$<NOT:$<BOOL:${SILC_ENABLE_EH}>>:/EHs-c->
)

add_compile_options(
  "$<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:SHELL:$<JOIN:${SILC_GNU_CLANG_FLAGS}, >>"
  "$<$<CXX_COMPILER_ID:Clang,AppleClang>:SHELL:$<JOIN:${SILC_CLANG_ONLY_FLAGS}, >>"
  "$<$<CXX_COMPILER_ID:MSVC>:SHELL:$<JOIN:${SILC_MSVC_FLAGS}, >>"
)

option(LLVM_ENABLE_RTTI "Build with C++ RTTI" OFF)
option(LLVM_ENABLE_EH "Build with C++ exception handling" OFF)

add_subdirectory(lib)
add_subdirectory(driver)
add_subdirectory(tests)
