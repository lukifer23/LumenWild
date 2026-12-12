#pragma once
// Use the same cell list in the renderer and the authoritative simulation.
enum { SINGLE, ROW, WALL, DECK, STAIRS, GABLE, ENTRY, LIBRARY, KILN, ARCH, BRIDGE, CLOCKWORK, CHIMES };
enum { SHAPE_SHIFT = 8, SHAPE_MASK = 15 << SHAPE_SHIFT };
typedef struct {
  int cells[25], n, item, shape;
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
static const char *occupied_by(int x,int y,int z) {
  for (int j=0;j<N;j++)
    if (s.p[j].active && intersects_player(s.p[j].pos,x,y,z))
      return "PLAYER IN THE WAY";
  for (int j=0;j<M;j++) {
    Mob *m=&s.crit[j];
    if (m->kind>=TRADER && m->hp>0 && intersects_player(m->pos,x,y,z))
      return "TRADER IN THE WAY";
    if (m->kind==1 && m->hp>0 && get(m->pos)!=SEA &&
        fl(m->pos.x)==x && fl(m->pos.y)==y && fl(m->pos.z)==z)
      return "GRAZER IN THE WAY";
  }
  return NULL;
}
static Plan plan_build(Player *p, Hit h, int pattern) {
  int a = p->belt[p->slot];
  Plan plan = {.item = a == BEAN ? SPROUT : a,
               .shape = construction(a) ? pattern : SINGLE};
  if (h.prev < 0 || h.k < 0 || a == BUSH || !(placeable(a) || a == BEAN))
    return plan;
  int face = world[h.k];
  if (face>=CLOCK_BLOCK || oven(face) || door(face) || face == SHELF || face == BED || face == HEART || face == RELIC || face == FRUIT)
    return plan;
  int cx = h.prev % W, cy = h.prev / (W*W), cz = h.prev / W % W;
  // On a vertical surface, follow the wall. On a floor, span across the view.
  bool alongX = h.side == 2 || (h.side == 1 && fabsf(cosf(p->yaw)) >= fabsf(sinf(p->yaw)));
  int shape=plan.shape;
  if (shape>CHIMES) { plan.error="UNKNOWN PATTERN"; return plan; }
  if (shape==KILN && a!=BRICK) plan.error="SELECT BRICK";
  if (shape==ENTRY || shape==LIBRARY || shape==CLOCKWORK || shape==CHIMES) {
    if (a!=BOARD) plan.error="SELECT PLANKS";
    if (shape==ENTRY && (cy<1 || !solid(at(cx,cy-1,cz)) || door(at(cx,cy-1,cz))))
      plan.error="DOOR NEEDS SOLID GROUND";
  }
  int half=shape==GABLE || shape==ARCH ? 2 : shape==BRIDGE ? 1 : (shape==ROW || shape==WALL || shape==DECK);
  int height=shape==ARCH ? 3 : shape==BRIDGE ? 1 : shape==STAIRS ? 2 : (shape==WALL || shape==ENTRY);
  int length=shape==GABLE || shape==BRIDGE ? 4 : shape==STAIRS ? 2 : shape==DECK;
  if (shape==GABLE || shape==STAIRS || shape==BRIDGE)
    alongX=fabsf(cosf(p->yaw))>=fabsf(sinf(p->yaw));
  int sign=(alongX ? -cosf(p->yaw) : sinf(p->yaw))<0 ? -1 : 1;
  for (int up=0;up<=height;up++)
    for (int across=-half;across<=half;across++)
      for (int step=shape==DECK ? -1 : shape==STAIRS ? up : 0;step<=length;step++) {
        if (shape==ARCH && up<3 && abs(across)<2 && !(up==2 && abs(across)==1)) continue;
        if (shape==BRIDGE && up && !across) continue;
        int forward=step*sign;
        int x=cx+(alongX ? across : forward), z=cz+(alongX ? forward : across);
        int y=cy+up+(shape==GABLE ? 2-abs(2-step) : 0);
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
        const char *reason=occupied_by(x,y,z);
        if (reason) plan.error=reason;
      }
  if (a == BEAN && ((face != GRASS && face != DIRT) || h.prev != h.k + W * W))
    plan.error = "PLANT ON EARTH OR MEADOW";
  if (!plan.error && s.mode != 2 && p->inv[a] < plan.n)
    plan.error = "NOT ENOUGH IN PACK";
  return plan;
}
