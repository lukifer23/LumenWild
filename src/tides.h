#pragma once
// A chart has four home catches and one for each of its three outer
// shores. The shore theme, never the randomly assigned quadrant, picks
// its fish. The species is fixed at cast time, including across sunset.
enum { DART_FISH, SAIL_FISH, RAY_FISH, EEL_FISH };
typedef struct {
  const char *name;
  D scales,fin,mark;
  U shape,small,large;
} Fish;
static const Fish shoal[FISH_KINDS]={
  {"SUNFIN",       0xffae36,0xf25e42,0xfff4cb,DART_FISH,14,36},
  {"LEAFSKIP",     0x6fc159,0x177b73,0xffdc63,SAIL_FISH,17,42},
  {"GLASS RAY",    0x51d6d5,0x2c91c8,0xff9cae,RAY_FISH,29,78},
  {"MOON EEL",     0x6c68d4,0x3c479f,0x77fff0,EEL_FISH,39,94},
  {"DUNE DART",    0xe57931,0xa04042,0xffde72,DART_FISH,19,48},
  {"MOSS SAIL",    0x4cd8a3,0x269592,0xffbc5f,SAIL_FISH,25,52},
  {"FROST COD",    0x8fbeed,0x4759a9,0xedfffb,DART_FISH,31,79},
  {"JADE KITE",    0x338f79,0x4d634c,0xbbf069,RAY_FISH,42,105},
  {"EMBER EEL",    0x983446,0xff6c34,0xffd462,EEL_FISH,46,124},
  {"ROSE SAIL",    0xef668a,0x973e7c,0x75ffe5,SAIL_FISH,22,65}
};
static int shortest_fish(int kind,bool gold) {
  const Fish *f=shoal+kind;
  return gold ? f->small+2*(f->large-f->small)/3 : f->small;
}
static int water_kind(int x,int z,bool night) {
  int i=shore_id(x,z);
  if (s.far.layout && i>=0) return LOCAL_FISH+coast_kind(s.far.layout,i);
  return night ? MOON_EEL : x<=58 ? LEAFSKIP : x>=70 ? GLASSRAY : SUNFIN;
}
static int tide_count(const State *t) {
  int n=0;
  for(int i=0;i<FISH_KINDS;i++) n+=t->tides.best[i]!=0;
  return n;
}
static bool fish_on_chart(const State *t,int kind) {
  if ((unsigned)kind<LOCAL_FISH) return true;
  if (t->far.layout && t->far.layout<=GEOLOGIES)
    for(int j=0;j<SHORES;j++) if(kind==LOCAL_FISH+coast_kind(t->far.layout,j)) return true;
  return false;
}
static int basket(const State *t,int id,int kind) {
  const Creel *c=t->tides.bag+id;
  if (kind) return c->other[kind-1];
  int left=t->anglers[id].fish;
  for (int i=0;i<FISH_KINDS-1;i++) left-=c->other[i];
  return left;
}
static void keep_fish(int id,int kind,int change) {
  s.anglers[id].fish+=change;
  if(kind) s.tides.bag[id].other[kind-1]+=change;
}
static bool lure(void) { return tide_count(&s)>=3; }
static int gold_width(void) { return tide_count(&s)>=2 ? 8 : 4; }
enum { GOLD_TICK=28 };
static bool great_catch(int timer) { return abs(timer-GOLD_TICK)<=gold_width(); }
static void cut_line(int id) {
  s.tides.bag[id].line=0;
  s.anglers[id].timer=0;
}
// The glass cell is nonzero, with a lantern directly beneath it. The
// structure belongs to terrain and the single occupant belongs to the
// world. Zero is the sole representation of an unused register.
static bool tank_glass(int k) {
  return k>=W*W && k<SZ && world[k]==GLASS && world[k-W*W]==LAMP &&
         !in_halls(k%W,k/(W*W),k/W%W) && !in_under(k%W,k/(W*W),k/W%W);
}
static int tank_index(int k) {
  if (k<W*W || k>=SZ) return -1;
  for(int i=0;i<TANK_LIMIT;i++) if ((s.tides.tank[i]&TANK_CELL)==(D)k) return i;
  return -1;
}
static int tank_fish(int k) {
  int i=tank_index(k);
  return i<0 ? -1 : (int)(s.tides.tank[i]>>TANK_SHIFT)-1;
}
static bool tank_block(int k) {
  if (world[k]==LAMP) k+=W*W;
  return tank_glass(k) && tank_index(k)>=0;
}
// Called on the supplied state only. Never consult the currently open
// world while a different save is being previewed or promoted.
static bool valid_tides(const State *t) {
  const Tides *a=&t->tides;
  if (a->gold>>FISH_KINDS) return false;
  int kept[FISH_KINDS]={0};
  for(int i=0;i<FISH_KINDS;i++) {
    if (!a->best[i]) {
      if(a->landed[i] || (a->gold&(1<<i))) return false;
    } else if (!fish_on_chart(t,i) || !a->landed[i] ||
               a->best[i]<shortest_fish(i,a->gold&(1<<i)) || a->best[i]>shoal[i].large) return false;
  }
  for(int j=0;j<N;j++) {
    const Creel *bag=a->bag+j;
    int recent=(bag->recent&~LAND_GOLD)-1;
    if (bag->recent) {
      if (!fish_on_chart(t,recent) || bag->length<shortest_fish(recent,bag->recent&LAND_GOLD) || bag->length>a->best[recent] ||
          ((bag->recent&LAND_GOLD) && !(a->gold&(1<<recent)))) return false;
    } else if(bag->length) return false;
    if (!fish_on_chart(t,bag->line) || (bag->line && !t->anglers[j].timer) || basket(t,j,SUNFIN)<0)
      return false;
    for (int i=1;i<FISH_KINDS;i++) kept[i]+=bag->other[i-1];
  }
  int area=side_of(t)*side_of(t);
  for (int j=0;j<TANK_LIMIT;j++) if (a->tank[j]) {
    int k=a->tank[j]&TANK_CELL,kind=(int)(a->tank[j]>>TANK_SHIFT)-1;
    if (k<area || k>=area*H || !fish_on_chart(t,kind)) return false;
    kept[kind]++;
    for (int i=0;i<j;i++) if ((a->tank[i]&TANK_CELL)==(D)k) return false;
  }
  // Baskets from older worlds predate catch records and are all
  // Sunfin. Every other fish in storage must have been caught once.
  for (int i=1;i<FISH_KINDS;i++) if (kept[i]>a->landed[i]) return false;
  return true;
}
static bool valid_tanks(const State *t,const U *blocks) {
  int area=side_of(t)*side_of(t);
  for(int i=0;i<TANK_LIMIT;i++) if (t->tides.tank[i]) {
    int k=t->tides.tank[i]&TANK_CELL;
    if(k<area || k>=area*H || blocks[k]!=GLASS || blocks[k-area]!=LAMP) return false;
    int w=side_of(t);
    if(has_halls(t) && hall_site(k%w,k/area,k/w%w)) return false;
  }
  return true;
}
