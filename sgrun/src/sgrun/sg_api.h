#ifndef SG_RUNNER_API_H
#define SG_RUNNER_API_H

#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
#define EXTERN_C extern "C"
#else
#define EXTERN_C
#endif

#if defined(_WIN32)
#define EXPORT_API __declspec(dllexport)
#else
#define EXPORT_API __attribute__((visibility("default")))
#endif

struct SGTest {
  const char* name;
  const char* group;
  const char* desc;
  void (*fn)(void);
};

typedef struct {
  FILE* stream;
  FILE* tmp;
  int saved_fd;
} SGCapture;

typedef struct {
  void (*capture_begin)(SGCapture* cap, FILE* stream);
  char* (*capture_end)(SGCapture* cap);
  void (*capture_discard)(SGCapture* cap);
} SGRuntime;

#ifndef SG_RUNNER_DEV
EXPORT_API SGRuntime saulg = {0, 0, 0};
#endif

#endif
