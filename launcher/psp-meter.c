#define _GNU_SOURCE
#ifndef PSP_METER_CORE
#define PSP_METER_CORE "/usr/lib/libretro/ppsspp_libretro.so"
#endif
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static uint32_t (*vb)(void), (*flip)(void), (*vc)(void);
#ifdef TEKKO_TRACE
#include <stdatomic.h>
_Atomic uint32_t jit_start, jit_base;
static void (*pixels)(uint32_t *);
static void (*traffic)(uint32_t *);
static void (*trace)(uint32_t *);
#endif
static int ready;
static int (*freq)(void);
static void init(void) {
  void *h =
      dlopen(PSP_METER_CORE, RTLD_LAZY | RTLD_NOLOAD);
  if (!h)
    return;
#ifdef TEKKO_TRACE
  trace = dlsym(h, "tekko_trace");
  pixels = dlsym(h, "tekko_pixels");
  traffic = dlsym(h, "tekko_traffic");
#endif
  freq = dlsym(h, "_ZN10CoreTiming19GetClockFrequencyHzEv");
  vb = dlsym(h, "_Z22__DisplayGetNumVblanksv");
  vc = dlsym(h, "_Z18__DisplayGetVCountv");
  flip = dlsym(h, "_Z21__DisplayGetFlipCountv");
  struct info {
    const char *name, *ver, *extensions;
    _Bool full, block;
  } i = {0};
  void (*info)(struct info *) = dlsym(h, "retro_get_system_info");
  if (info) {
    info(&i);
    fprintf(stderr, "Core identity %s %s\n", i.name, i.ver);
  }
  ready = 1;
  dlclose(h);
}
int drmModePageFlip(int fd, uint32_t c, uint32_t fb, uint32_t flags, void *u) {
  static int (*next)(int, uint32_t, uint32_t, uint32_t, void *);
  static FILE *f;
  if (!next)
    next = dlsym(RTLD_NEXT, "drmModePageFlip");
  int ret = next(fd, c, fb, flags, u);
  if (!f)
    f = fopen("/tmp/kt54/session/flips", "a");
  if (!ready)
    init();
  if (f && !ret) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    fprintf(f, "%ld.%06ld %u %u %u %d\n", (long)t.tv_sec, t.tv_nsec / 1000,
            vb ? vb() : 0, vc ? vc() : 0, flip ? flip() : 0, freq ? freq() : 0);
#ifdef TEKKO_TRACE
    if (pixels) {
      static FILE *bytes;
      if (!bytes)
        bytes = fopen("/tmp/kt54/session/pixels", "w");
      if (bytes) {
        uint32_t values[20];
        pixels(values);
        fprintf(bytes, "%ld.%06ld", (long)t.tv_sec, t.tv_nsec / 1000);
        for (int i = 0; i < 20; i++)
          fprintf(bytes, " %u", values[i]);
        fputc('\n', bytes);
        fflush(bytes);
      }
    }
    if (traffic) {
      static FILE *bytes;
      if (!bytes)
        bytes = fopen("/tmp/kt54/session/traffic", "w");
      if (bytes) {
        uint32_t values[6];
        traffic(values);
        fprintf(bytes, "%ld.%06ld", (long)t.tv_sec, t.tv_nsec / 1000);
        for (int i = 0; i < 6; i++)
          fprintf(bytes, " %u", values[i]);
        fputc('\n', bytes);
        fflush(bytes);
      }
    }
    if (trace) {
      uint32_t counters[18];
      trace(counters);
      jit_start = counters[17];
      jit_base = counters[16];
      static FILE *metrics;
      if (!metrics)
        metrics = fopen("/tmp/kt54/session/render", "w");
      if (metrics) {
        fprintf(metrics, "%ld.%06ld", (long)t.tv_sec, t.tv_nsec / 1000);
        for (int i = 0; i < 16; i++)
          fprintf(metrics, " %u", counters[i]);
        fputc('\n', metrics);
        fflush(metrics);
      }
    }
#endif
    fflush(f);
  }
  return ret;
}
#include <unistd.h>
unsigned eglSwapBuffers(void *d, void *s) {
  static unsigned (*next)(void *, void *);
  if (!next)
    next = dlsym(RTLD_NEXT, "eglSwapBuffers");
  if (!access("/tmp/kt54/session/read", F_OK)) {
    void (*readpix)(int, int, int, int, unsigned, unsigned, void *) =
        dlsym(RTLD_DEFAULT, "glReadPixels");
    if (!readpix) {
      void *l = dlopen("libGLESv2.so.2", RTLD_LAZY);
      readpix = dlsym(l, "glReadPixels");
    }
    if (readpix) {
      static unsigned char rgb[480][640][4], buf[240][320][3];
      readpix(0, 0, 640, 480, 0x1908, 0x1401, rgb);
#ifdef TEKKO_TRACE
      // Separate visual checks only. Synchronous readback distorts pacing.
      if (getenv("TEKKO_FRAME_CHECK") && vc) {
        FILE *raw = fopen("/tmp/kt54/session/frame.rgba", "wb");
        if (raw) {
          fwrite(rgb, 1, sizeof rgb, raw);
          fclose(raw);
        }
        FILE *count = fopen("/tmp/kt54/session/frame.count", "w");
        if (count) {
          fprintf(count, "%u\n", vc());
          fclose(count);
        }
      }
#endif
      for (int y = 0; y < 240; y++)
        for (int x = 0; x < 320; x++)
          for (int i = 0; i < 3; i++)
            buf[y][x][i] = rgb[479 - 2 * y][x * 2][i];
      FILE *fp = fopen("/tmp/kt54/session/view.ppm", "wb");
      if (fp) {
        fprintf(fp, "P6\n320 240\n255\n");
        fwrite(buf, 1, sizeof buf, fp);
        fclose(fp);
      }
    }
    unlink("/tmp/kt54/session/read");
  }
  return next(d, s);
}
