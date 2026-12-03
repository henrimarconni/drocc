add_executable(
  sgrun
  src/main.c
  src/capture.c
  src/loader.c
  src/runner.c
  src/arg.c
  src/sg_scheduler.c
  src/testctx.c
  src/sgprinter.c
)

if(WIN32)
  target_sources(sgrun PRIVATE src/windl.c src/wintime.c)
  macromancer_generate(
    TARGET sgrun
    INPUT "src/platf_loader.mm"
    FLAGS -e "SGDll=WinDll"
  )
  macromancer_generate(
    TARGET sgrun
    INPUT "src/platf_time.mm"
    FLAGS -e "SGTime=WinTime"
  )
else()
  target_sources(sgrun PRIVATE src/posixdl.c src/posixtime.c)
  macromancer_generate(
    TARGET sgrun
    INPUT "src/platf_loader.mm"
    FLAGS -e "SGDll=PosixDll"
  )
  macromancer_generate(
    TARGET sgrun
    INPUT "src/platf_time.mm"
    FLAGS -e "SGTime=PosixTime"
  )
endif()

target_include_directories(
  sgrun
  PRIVATE
  src
)

target_link_libraries(
  sgrun
  PRIVATE
  core
  drocc_warn
  reproc
)

# Example test
saulgood_add_tests(
  TARGET saulgood
  LANGUAGE C
  FILES 
    tests/test1.test
)
