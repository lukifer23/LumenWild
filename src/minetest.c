// Follow the displayed route in normal player commands. Start with a fresh
// pack and find the drill and core without selecting a hard-coded recipe,
// editing a block or moving a character between ticks.
#define main lumenwild_entry
#include "main.c"
#undef main
static void shot(const char *base,const char *name) {
  if (base) { paint(); grab(base,name); assert(!done); }
}
static void follow(D key,const char *base) {
  front();
  generate(key,0);
  openpage(PLAY);
  tracking=3;
  Player *p=self();
  approach_cave();
  walk_to(MOUTH+.5f,59.5f);
  int harvests=0,crafts=0;
  for (int turns=0;turns<100;turns++) {
    await_ground();
    if (p->inv[CORE] && at_mine_exit(p)) break;
    int cell=mine_here(p),wants=mine_needs(p);
    assert(cell>=0 && tracking==3 && !down(me));
    if (!wants) {
      button(12);
      assert(page==BOOK && recipes[cur].out==(crafts ? CORE : PICK));
      shot(base,crafts ? "bench-core" : "bench-drill");
      button(0); button(1);
      assert(p->inv[crafts++ ? CORE : PICK] && page==PLAY);
      continue;
    }
    MinePlan *m=mine_plan(cell,wants);
    assert(m->count && m->path[0]==cell);
    V goal=mine_next(m);
    if (mine_in_reach(m,eyes(p))) {
      int k=m->ore;
      Hit h=look_at(goal);
      assert(ore_visible(eyes(p),k) && h.k==k);
      if (world[k]==STAR && !p->inv[STAR]) shot(base,"star");
      if (!harvests) {
        shot(base,"copper");
        button(4);
        assert(page==MAP && mineMap && selectedPlace==CAVES);
        shot(base,"gallery");
        button(3); assert(!mineMap);
        shot(base,"surface");
        button(3); assert(mineMap);
        button(0); assert(page==PLAY && tracking==TRACK_PLACE+CAVES);
        shot(base,"return-path");
        button(4); button(2); button(1);
        assert(tracking==3 && page==PLAY);
      }
      harvest(k%W,k/(W*W),k/W%W,.5f);
      assert(++harvests<=9);
      continue;
    }
    look_at(add(goal,v(0,1,0)));
    if (base && turns==1) shot(base,"steps");
    if (base && abs(mine_z(cell)-FORK_Z)<=1 && !harvests) {
      shot(base,"tunnel");
      button(4); shot(base,"map"); button(1);
    }
    if (base && p->inv[CORE] && abs(mine_x(cell)-MOUTH)>3) {
      button(4); shot(base,"exit"); button(1);
    }
    walk_to(goal.x,goal.z);
  }
  assert(harvests==9 && crafts==2 && at_mine_exit(p) && !p->deaths);
  assert(p->inv[PICK] && p->inv[CORE] && !p->inv[COPPER] && !p->inv[STAR]);
}
static void obstacles(void) {
  front();
  generate(1701,0);
  Player *p=self();
  int fork=mine_cell(MOUTH,FORK_Z);
  p->pos=mine_pos(fork);
  openpage(PLAY); tracking=3;
  MinePlan *m=mine_plan(fork,WANT_COPPER);
  assert(m->ore>=0 && m->ore%W<MOUTH-1);
  int old=m->ore;
  nc=0;
  assert(change(old,AIR));
  m=mine_plan(fork,WANT_COPPER);
  assert(m->ore>=0 && m->ore!=old);
  for (int z=42;z<=44;z++) {
    assert(change(idx(64,7,z),GLASS));
    assert(change(idx(64,8,z),GLASS));
  }
  m=mine_plan(fork,WANT_COPPER);
  assert(m->ore>=0 && m->ore%W>MOUTH);
  // The stair at z50 has its support at y9.
  for (int x=67;x<=69;x++) assert(change(idx(x,9,50),AIR));
  assert(!mine_plan(fork,WANT_EXIT)->count);
  for (int x=67;x<=69;x++) assert(change(idx(x,9,50),TILES));
  assert(mine_plan(fork,WANT_EXIT)->count);
  p->inv[COPPER]=3;
  pinnedRecipe=9; button(12); assert(cur==9);
  button(2); button(1); button(12); assert(cur==MAKE_DRILL);
  button(1);
  p->inv[BOARD]=0; p->inv[LOG]=2;
  assert(beacon_recipe(p)==MAKE_BOARD);
  p->inv[LOG]=0; assert(mine_needs(p)==WANT_EXIT);
  s.crit[WEST_MOTH].kind=1; assert(!glowdeep() && mine_here(p)<0);
  button(4); assert(!mineMap && page==MAP);
  paint(); button(1); paint();
  puts("PASS excavated ore, glass barrier, missing stairs, recipe pin, planks and classic fallback");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for (int i=0;i<N;i++) peers[i].fd=-1;
  textures();
  for (int i=0;i<12;i++) follow(1701+i,i ? NULL : argv[1]);
  puts("PASS twelve guided descents, nine mined deposits, two crafts, chart, exit and no deaths");
  // These islands have just two exposed roost sunstones or a grazer
  // straddling an exit stair. Use the same input and inventory rules.
  static const D sparse[]={1009,1094,1194,1231,1309,1456,1628,3322};
  for(int i=0;i<LEN(sparse);i++) follow(sparse[i],NULL);
  assert(mine_cell(MOUTH,FORK_Z-2)>=0 && mine_cell(MOUTH-1,FORK_Z-2)>=0);
  assert(mine_cell(MOUTH+1,FORK_Z-2)<0 && mine_cell(MOUTH,FORK_Z-3)<0);
  puts("PASS sparse roosts, exposed fork deposits, eight full climbs past wild grazers");
  obstacles();
}
