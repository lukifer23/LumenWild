#pragma once
// Use the same cell list in the renderer and the authoritative simulation.
enum { SINGLE, ROW, WALL, DECK };
enum { SHAPE_SHIFT = 8, SHAPE_MASK = 3 << SHAPE_SHIFT };
typedef struct {
  int cells[9], n, item, shape;
  const char *error;
} Plan;
static bool construction(int item) {
  switch (item) {
  case DIRT: case GRASS: case ROCK: case LOG: case LEAF: case SAND:
  case SNOW: case ICE: case BOARD: case BLOCK: case GLASS: case BRICK:
  case JADE: case CHAR: case TILES:
    return true;
  default:
    return false;
  }
}
static bool intersects_player(V pos, int x, int y, int z) {
  return pos.x + .28f >= x && pos.x - .28f < x + 1 &&
         pos.z + .28f >= z && pos.z - .28f < z + 1 &&
         pos.y + 1.74f >= y && pos.y < y + 1;
}
static Plan plan_build(Player *p, Hit h, int pattern) {
  int a = p->belt[p->slot];
  Plan plan = {.item = a == BEAN ? SPROUT : a,
               .shape = construction(a) ? pattern : SINGLE};
  if (h.prev < 0 || h.k < 0 || a == BUSH || !(placeable(a) || a == BEAN))
    return plan;
  int face = world[h.k];
  if (face == BED || face == HEART || face == RELIC || face == FRUIT)
    return plan;
  int cx = h.prev % W, cy = h.prev / (W*W), cz = h.prev / W % W;
  // On a vertical surface, follow the wall. On a floor, span across the view.
  bool alongX = h.side == 2 || (h.side == 1 && fabsf(cosf(p->yaw)) >= fabsf(sinf(p->yaw)));
  int half = plan.shape != SINGLE;
  int depth = plan.shape == DECK;
  for (int up = 0; up <= (plan.shape == WALL); up++)
    for (int across = -half; across <= half; across++)
      for (int forward = -depth; forward <= depth; forward++) {
        int x = cx + (alongX ? across : forward), y = cy + up,
            z = cz + (alongX ? forward : across);
        if (!inside(x,y,z) || y < 1 || y >= H - 2) {
          plan.error = "OUTSIDE BUILD AREA";
          continue;
        }
        int k = idx(x,y,z);
        plan.cells[plan.n++] = k;
        if (world[k] != AIR && world[k] != SEA)
          plan.error = "SPACE OCCUPIED";
        if (!solid(plan.item))
          continue;
        for (int j = 0; j < N; j++)
          if (s.p[j].active && intersects_player(s.p[j].pos,x,y,z))
            plan.error = "PLAYER IN THE WAY";
        for (int j = 0; j < M; j++) {
          Mob *m = &s.crit[j];
          if (m->kind == 1 && m->hp > 0 && get(m->pos) != SEA &&
              fl(m->pos.x) == x && fl(m->pos.y) == y && fl(m->pos.z) == z)
            plan.error = "GRAZER IN THE WAY";
        }
      }
  if (a == BEAN && ((face != GRASS && face != DIRT) || h.prev != h.k + W * W))
    plan.error = "PLANT ON EARTH OR MEADOW";
  if (s.mode != 2 && p->inv[a] < plan.n)
    plan.error = "NOT ENOUGH IN PACK";
  return plan;
}
