#pragma once
// Older islands can have wild grazers in all six original seats.
// Fern and the two glowmoths always retain their own stories.
static bool grazer_id(int id) {
  return (unsigned)id<HERD && s.crit[id].kind==1 && s.crit[id].hp>0 && !fern(id);
}
static bool companion(int id) {
  return (unsigned)id<HERD && s.herd[id].order!=WILD;
}
static int grazer_rank(const Bond *b) { return 1+(b->finds>=1)+(b->finds>=3); }
// A location is the tile the animal stands in, one above the surface.
// Coordinates stay valid when a 128-wide home is copied and expanded.
static D paw_id(int x,int y,int z) {
  return y>0 && y<=H-2 ? (D)x | ((D)z<<8) | ((D)y<<16) : 0;
}
static D paw_tile(int x,int y,int z) {
  return (unsigned)x<(unsigned)W && (unsigned)z<(unsigned)W ? paw_id(x,y,z) : 0;
}
static V paw_center(D tile) { return v((tile&255)+.5f,(int)(tile>>16),((tile>>8)&255)+.5f); }
static bool paw_inside(D tile,int width) {
  return (tile&255)<(D)width && ((tile>>8)&255)<(D)width && tile>>16 && tile>>16<=H-2;
}
static int paw_floor(D tile) {
  return tile ? at(tile&255,(int)(tile>>16)-1,(tile>>8)&255) : AIR;
}
static bool valid_herd(const State *t) {
  static const Bond empty;
  int side=side_of(t);
  unsigned led=0;
  for(int i=0;i<HERD;i++) {
    const Bond *b=t->herd+i;
    if (!b->order) {
      if (memcmp(b,&empty,sizeof empty)) return false;
      continue;
    }
    const Mob *m=t->crit+i;
    if (m->kind!=1 || m->hp<1 || m->hp>3 || !b->name[0] || !name_ok(b->name) ||
        b->order>POINTING || b->keeper>N || b->collar>=COLLARS || b->gifts>3 ||
        b->walked>TRAIL_FULL || b->retry>30 || b->stride>5 || b->joy>60 ||
        ((b->order==LEADING || b->order>=SEARCHING)!=!!b->keeper) ||
        (b->order==AT_HOME && !b->home) || (b->order>=SEARCHING)!=!!b->scent ||
        (b->scent && (!paw_inside(b->scent,side) || b->walked<TRAIL_FULL)) ||
        (b->home && !paw_inside(b->home,side))) return false;
    if (b->leg) {
      V q=paw_center(b->leg);
      if (!paw_inside(b->leg,side) || fabsf(q.x-m->pos.x)>1.501f ||
          fabsf(q.y-m->pos.y)>1.12f || fabsf(q.z-m->pos.z)>1.501f) return false;
    }
    if (b->keeper) {
      if (led&(1u<<b->keeper)) return false;
      led|=1u<<b->keeper;
    }
    if (b->home) for(int j=0;j<i;j++) if (t->herd[j].home==b->home) return false;
  }
  return true;
}
static const char *grazer_name(int id) {
  static const char *names[]={"CLOVER","PEPPER","PIPKIN","BISCUIT","BRIAR","MAPLE",
                             "TANSY","ACORN","MALLOW","CLOUD","LENTIL","MISO"};
  return companion(id) ? s.herd[id].name : names[(hash(s.seed)%LEN(names)+5*id)%LEN(names)];
}
static const char *grazer_order(const Bond *b) {
  switch(b->order) {
    case STAYING: return "STAY";
    case LEADING: return "FOLLOW";
    case AT_HOME: return "HOME";
    case SEARCHING: return "SEARCH";
    case POINTING: return "FOUND";
    default: return "WILD";
  }
}
static bool natural_floor(int a) {
  return a==GRASS || a==DIRT || a==SAND || a==ROCK || a==SNOW || a==CHAR;
}
static int bed_owner(D tile) {
  if (tile) for(int i=0;i<HERD;i++) if(s.herd[i].home==tile) return i;
  return -1;
}
static bool roofed(D tile) {
  if(paw_floor(tile)!=WOOL) return false;
  int x=tile&255,z=(tile>>8)&255,y=tile>>16;
  for(int j=y+2;j<=min(y+5,H-1);j++) if (solid(at(x,j,z))) return true;
  return false;
}
static bool sheltered_grazer(int i) {
  const Bond *b=s.herd+i;
  return b->order==AT_HOME && roofed(b->home) && dist(s.crit[i].pos,paw_center(b->home))<.85f;
}
static void herd_morning(void) {
  for(int i=0;i<HERD;i++) if (sheltered_grazer(i) && s.herd[i].gifts<3) s.herd[i].gifts++;
}
