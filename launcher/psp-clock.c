// Test-only libretro entry point forwarding to the stock PPSSPP core.
// Supply a guest CPU clock in MHz without changing the host or firmware.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef bool (*environment)(unsigned, void *);
typedef struct {
  const char *key;
  const char *value;
} variable;
static environment frontend;
static const char *mhz;
static bool options(unsigned cmd, void *data) {
  bool ok = frontend(cmd, data);
  if (cmd == 15 && data && mhz) {
    variable *v = data;
    if (v->key && !strcmp(v->key, "ppsspp_locked_cpu_speed")) {
      v->value = mhz;
      fprintf(stderr, "Guest PSP clock option %s MHz\n", mhz);
      return true;
    }
  }
  return ok;
}
void retro_set_environment(environment cb) {
  void (*set)(environment) = dlsym(RTLD_NEXT, "retro_set_environment");
  mhz = getenv("PSP_TEST_MHZ");
  frontend = cb;
  if (!set)
    abort();
  set(options);
}
