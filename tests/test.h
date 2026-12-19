/* Tiny test helper. CHECK keeps going after a failure, so you see all of them. */
#ifndef TEST_H
#define TEST_H
#include <stdio.h>
static int t_run, t_bad;
#define CHECK(c) do { t_run++; if (!(c)) { t_bad++; \
  printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
#define RUN(f) do { int b = t_bad; f(); \
  printf("%s %s\n", t_bad == b ? "ok  " : "FAIL", #f); } while (0)
#define REPORT() (printf("%d checks, %d failed\n", t_run, t_bad), t_bad ? 1 : 0)
#endif
