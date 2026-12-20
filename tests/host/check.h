#pragma once
#include <stdio.h>
#include <stdlib.h>
static int check_fail;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #c); check_fail++; } } while (0)
#define CHECK_DONE(name) do { if (check_fail) { fprintf(stderr, "%s: %d failure(s)\n", name, check_fail); return 1; } \
                              printf("%s: ok\n", name); return 0; } while (0)
