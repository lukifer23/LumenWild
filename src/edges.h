#pragma once
// Draw only visible parts of the proposed shape. Interpolate inverse depth
// along screen-space edges, using the same projection as terrain and sprites.
typedef struct { float x, y, z; } Corner;
static void preview_edge(Corner a, Corner b, D color) {
  if (a.z < .25f || b.z < .25f || (a.x<=-1 && b.x<=-1) ||
      (a.x>=SW && b.x>=SW) || (a.y<=-1 && b.y<=-1) || (a.y>=SH && b.y>=SH))
    return;
  int n = 1 + (int)fmaxf(fabsf(a.x-b.x),fabsf(a.y-b.y));
  for (int i = 0; i <= n; i++) {
    float t = i / (float)n;
    int x = a.x + (b.x-a.x)*t, y = a.y + (b.y-a.y)*t;
    if ((unsigned)x >= SW || (unsigned)y >= SH)
      continue;
    float z = 1 / ((1-t)/a.z + t/b.z);
    if (z <= depth[y][x] + .045f)
      pixels[y][x] = mix(pixels[y][x],color,196);
  }
}
