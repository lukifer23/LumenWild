#pragma once
#include <sys/resource.h>

static double elapsed_ms(Uint64 start, Uint64 end) {
  return 1000.0 * (end - start) / SDL_GetPerformanceFrequency();
}
static int compare_ms(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return (x > y) - (x < y);
}

// Use the generated map without editing it or touching a save.
static int profile_route(SDL_Renderer *renderer, SDL_Texture *texture,
                         const char *dir, double generation_ms) {
  Player initial = *self();
  D tick = s.tick;
  int detail = hd, range = farclip, viewMode=third;
  V camp = initial.pos, shore = {0}, mountain = {0}, cave = {0};
  for (int z = 6; z < W - 6; z++)
    for (int x = 6; x < W - 6; x++) {
      int h = top(x, z);
      if (!shore.y && at(x, 14, z) == SEA && h < 13)
        shore = v(x + .5f, 15.1f, z + .5f);
      if (h > mountain.y && at(x, h - 1, z) == SNOW)
        mountain = v(x + .5f, h + .05f, z + .5f);
      for (int y = 3; !cave.y && y < 11; y++)
        if (solid(at(x, y - 1, z)) && !at(x, y, z) && !at(x, y + 1, z) &&
            !at(x, y + 1, z + 1) && !at(x, y + 1, z - 1) &&
            solid(at(x, y + 4, z)))
          cave = v(x + .5f, y + .05f, z + .5f);
    }
  if (!shore.y || !mountain.y || !cave.y)
    return 2;
  // Retain the original five views and include the jointed explorer,
  // underwater shader and a storm near the busiest village. Seed 1701.
  struct {
    const char *name;
    V pos;
    float pitch;
    D time;
    int shoulder;
  } scenes[]={
    {"camp",camp,-.15f,tick,0}, {"water",shore,-.15f,tick,0},
    {"mountain",mountain,-.45f,tick,0}, {"cave",cave,-.15f,tick,0},
    {"night",camp,-.15f,7800,0},
    {"village",{85.5f,18.05f,64.5f},-.12f,2400,1},
    {"dive",{64.5f,13.f,87.5f},-.24f,2400,0},
    {"storm",{85.5f,18.05f,70.5f},-.1f,rain_start()+350,1}
  };
  char path[1024];
  snprintf(path, sizeof path, "%s/route.csv", dir);
  FILE *file = fopen(path, "w");
  if (!file)
    return 2;
  fprintf(file, "scene,x,y,z,range,threads,frames,median_ms,p95_ms,peak_ms,mean_paint_ms,peak_rss_kib,generation_ms,camera,p95_paint_ms,peak_paint_ms\n");
  hd = 0;
  openpage(PLAY);
  for (int i = 0; i < LEN(scenes) && !done; i++) {
    self()->pos = scenes[i].pos;
    self()->pitch = scenes[i].pitch;
    s.tick = scenes[i].time;
    third = scenes[i].shoulder;
    for (farclip = 24; farclip <= 36 && !done; farclip += 12) {
      double times[60], work[LEN(times)], paint_ms = 0;
      Uint64 last = 0;
      for (int j = -3; j < LEN(times); j++) {
        SDL_Event event;
        while (SDL_PollEvent(&event))
          if (event.type == SDL_QUIT)
            done = 1;
        if (done)
          break;
        self()->yaw = j * (2 * PI / LEN(times));
        Uint64 start = SDL_GetPerformanceCounter();
        paint();
        Uint64 painted = SDL_GetPerformanceCounter();
        display(renderer, texture);
        Uint64 end = SDL_GetPerformanceCounter();
        if (j >= 0) {
          times[j] = elapsed_ms(last, end);
          work[j] = elapsed_ms(start, painted);
          paint_ms += work[j];
        }
        last = end;
      }
      if (done)
        break;
      qsort(times, LEN(times), sizeof *times, compare_ms);
      qsort(work, LEN(work), sizeof *work, compare_ms);
      struct rusage usage;
      long peak = -1;
      if (!getrusage(RUSAGE_SELF, &usage)) {
        peak = usage.ru_maxrss;
#ifdef __APPLE__
        peak /= 1024;
#endif
      }
      fprintf(file, "%s,%.2f,%.2f,%.2f,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%ld,%.3f,%s,%.3f,%.3f\n",
              scenes[i].name, self()->pos.x, self()->pos.y, self()->pos.z, farclip,
              1 + !!worker, LEN(times), (times[29] + times[30]) / 2,
              times[56], times[59], paint_ms / LEN(times), peak, generation_ms,
              third ? "shoulder" : "first",work[56],work[59]);
    }
  }
  *self() = initial;
  s.tick = tick;
  hd = detail;
  farclip = range;
  third = viewMode;
  int failed = ferror(file);
  return fclose(file) || failed || done ? 2 : 0;
}
