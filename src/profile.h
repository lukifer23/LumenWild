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
  int detail = hd, range = farclip;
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
  V positions[] = {camp, shore, mountain, cave, camp};
  const char *names[] = {"camp", "water", "mountain", "cave", "night"};
  char path[1024];
  snprintf(path, sizeof path, "%s/route.csv", dir);
  FILE *file = fopen(path, "w");
  if (!file)
    return 2;
  fprintf(file, "scene,x,y,z,range,threads,frames,median_ms,p95_ms,peak_ms,mean_paint_ms,peak_rss_kib,generation_ms\n");
  hd = 0;
  openpage(PLAY);
  for (int i = 0; i < LEN(positions) && !done; i++) {
    self()->pos = positions[i];
    self()->pitch = i == 2 ? -.45f : -.15f;
    s.tick = i == 4 ? 7800 : tick;
    for (farclip = 24; farclip <= 36 && !done; farclip += 12) {
      double times[60], paint_ms = 0;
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
          paint_ms += elapsed_ms(start, painted);
        }
        last = end;
      }
      if (done)
        break;
      qsort(times, LEN(times), sizeof *times, compare_ms);
      struct rusage usage;
      long peak = -1;
      if (!getrusage(RUSAGE_SELF, &usage)) {
        peak = usage.ru_maxrss;
#ifdef __APPLE__
        peak /= 1024;
#endif
      }
      fprintf(file, "%s,%.2f,%.2f,%.2f,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%ld,%.3f\n",
              names[i], self()->pos.x, self()->pos.y, self()->pos.z, farclip,
              1 + !!worker, LEN(times), (times[29] + times[30]) / 2,
              times[56], times[59], paint_ms / LEN(times), peak, generation_ms);
    }
  }
  *self() = initial;
  s.tick = tick;
  hd = detail;
  farclip = range;
  int failed = ferror(file);
  return fclose(file) || failed || done ? 2 : 0;
}
