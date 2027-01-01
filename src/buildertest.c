#define main lumenwild_entry
#include "main.c"
#undef main
static void show(const char *shot) { paint(); grab(basepath,shot); assert(!done); }
static Cmd empty(void) { return (Cmd){.slot=-1}; }
static void tap_place(void) {
  Cmd c=empty();
  c.bits=USE|plan_bits(pattern,buildTurns);
  act_tick(c);
}
static void undo(void) { button(13); act_tick(empty()); }
static void redo(void) { button(14); act_tick(empty()); }
static void build_walk(void) {
  // Start on the unmodified Haven island. Costs, placing and reloading
  // use the usual menu and command path, without granting materials.
  new_mode(1);
  Player *p=self();
  assert(!builder.on && p->inv[BOARD]==16);
  button(6); button(8); assert(page==PALETTE && !cur);
  show("blocks");
  button(12); assert(paletteTiles[cur]==ROCK);
  button(0); assert(page==PALETTE && notice[0]);
  for(int i=0;i<4;i++) button(14);
  assert(paletteTiles[cur]==GLASS);
  show("glass");
  button(3); assert(page==BOOK && recipes[cur].out==GLASS);
  button(1); assert(page==PALETTE && paletteTiles[cur]==GLASS);
  button(11); button(14); button(14); assert(!cur);
  button(2); assert(page==PLANS);
  button(12); button(12); button(0);
  assert(page==PLAY && builder.on && pattern==WALL);
  button(3); assert(buildTurns==1);
  for(int j=0;j<3;j++) button(3);
  assert(!buildTurns);
  look_at(v(64.5f,17.99f,69.5f));
  show("wall-aim");
  D before=digest(world,SZ);
  tap_place();
  assert(nc==6 && p->inv[BOARD]==10 && builder.at==1 && builder.used==1);
  D built=digest(world,SZ);
  assert(before!=built);
  show("wall");
  undo();
  assert(nc==6 && p->inv[BOARD]==16 && digest(world,SZ)==before && !builder.at);
  show("undo");
  redo(); assert(nc==6 && p->inv[BOARD]==10 && digest(world,SZ)==built);
  show("redo");
  assert(begin_autosave());
  undo(); assert(finish_write(true)==1 && dirty);
  State saved;
  assert(loadfile(savefile,&saved)==1 && digest(work,SZ)==built && saved.p[0].inv[BOARD]==10);
  redo(); assert(nc==6 && p->inv[BOARD]==10);
  assert(savegame());
  button(4); assert(!builder.on && page==PLAY);
  int id=slot;
  front();
  assert(!builder.used && openworld(basepath,id,0,0)==1);
  assert(!badmain && p->inv[BOARD]==10 && digest(world,SZ)==built);
  closeworld(); front();
  puts("PASS normal Haven controls, 24-tile palette, return from recipe, wall, undo redo, in-flight save and independent reopen");
}
static Hit site(int shape,int turns) {
  close_builder(); generate(1701,1);
  for (int x=54;x<=74;x++) for (int z=54;z<=76;z++)
    for(int y=29;y<H;y++) put(x,y,z,y==29 ? ROCK : AIR);
  refresh_sky();
  Player *p=self();
  p->pos=v(64.5f,30,73.5f); p->yaw=0; p->pitch=-atan2f(1.57f,5.f); p->ground=1;
  s.trust[0]=4;s.raid.ready=s.raid.held=1;
  s.cook[0]=(Cook){.served=4,.best={1,1,1,1}};
  s.favors=(1u<<DISHES)-1;
  for(int i=0;i<LODGERS;i++) s.guests[i]=(Lodger){.orders=3,.revision=5};
  s.deeds[0]=goals[0]; s.deeds[4]=1;
  s.tides.best[0]=shoal[0].small; s.tides.landed[0]=1;
  s.herd[0].finds=1;
  s.crit[WEST_MOTH].hp=s.crit[EAST_MOTH].hp=4;
  memset(s.book.best,80,sizeof s.book.best);
  assert(stamp_count()>=6);
  for(int i=1;i<ITEMS;i++) p->inv[i]=50;
  p->belt[0]=required_material(shape) ? required_material(shape) : BOARD;
  Hit h=aim(p);
  assert(h.prev==idx(64,30,68));
  nc=0;
  pattern=shape; buildTurns=turns;
  build_active();
  return h;
}
static void every_plan(void) {
  Player *p=self();
  for (int j=0;j<PLAN_COUNT;j++) for(int r=0;r<4;r++) {
    Hit h=site(j,r);
    // The tallest course uses 53 planks. Keep the smaller stack for
    // the separate drag and overfill tests.
    p->inv[BOARD]=PLAN_CELLS;
    int stock[ITEMS]; memcpy(stock,p->inv,sizeof stock);
    Plan b=facing_plan(p,h,j,r);
    assert(!b.error && b.n);
    build_or_use(p,h,j,r);
    assert(builder.at==1 && builder.used==1 && nc==b.n);
    int paid[ITEMS]; memcpy(paid,p->inv,sizeof paid);
    for(int i=0;i<b.n;i++) assert(world[b.cells[i]]==b.blocks[i]);
    for(int k=0;k<2;k++) {
      nc=0; rewind_build(p,false);
      assert(!builder.at && nc==b.n && !memcmp(stock,p->inv,sizeof stock));
      for(int i=0;i<b.n;i++) assert(world[b.cells[i]]==AIR);
      nc=0; rewind_build(p,true);
      assert(builder.at==1 && nc==b.n && !memcmp(paid,p->inv,sizeof paid));
      for(int i=0;i<b.n;i++) assert(world[b.cells[i]]==b.blocks[i]);
    }
  }
  printf("PASS all %d plans, four orientations, two undo cycles apiece, exact refund and charge\n",PLAN_COUNT);
}
static void guards(void) {
  Hit h=site(WALL,0);
  Player *p=self();
  build_or_use(p,h,WALL,0);
  int k=h.prev;
  V save=p->pos;
  p->pos=v(64.5f,32,68.5f);
  nc=0; rewind_build(p,false);
  assert(builder.at==1 && !nc && strstr(p->note,"STEP OFF"));
  p->pos=save; p->inv[BOARD]=999;
  rewind_build(p,false); assert(builder.at && !nc && world[k]==BOARD);
  p->inv[BOARD]=44;
  rewind_build(p,false); assert(!builder.at && world[k]==AIR);
  p->inv[BOARD]=5; nc=0;
  rewind_build(p,true); assert(!builder.at && !nc);
  p->inv[BOARD]=50;
  s.crit[0].pos=v(63.5f,30,68.5f); s.crit[0].kind=1; s.crit[0].hp=3;
  rewind_build(p,true);
  assert(!builder.at && !nc && strstr(p->note,"GRAZER"));
  s.crit[0].hp=0;
  rewind_build(p,true); assert(nc==6 && builder.at==1);
  change(k,AIR);
  assert(!builder.used);
  change(k,BOARD);
  rewind_build(p,false);
  assert(!builder.used && p->inv[BOARD]==44 && world[k]==BOARD);
  h=site(ENTRY,0);
  build_or_use(p,h,ENTRY,0);
  assert(builder.at==1 && world[h.prev]==DOOR);
  use(p,aim(p)); assert(!builder.used && world[h.prev]==OPEN_DOOR);
  h=site(0,0);
  p->belt[0]=BEAN; put(64,29,68,DIRT);
  use(p,h); assert(builder.at==1 && world[h.prev]==SPROUT);
  change(h.prev,BLOOM); assert(!builder.used);
  h=site(0,0);
  put(64,30,68,SEA);
  use(p,h); assert(builder.at==1 && world[h.prev]==BOARD);
  rewind_build(p,false); assert(world[h.prev]==SEA);
  puts("PASS no standing-floor removal, stack overflow, missing supplies, NPC overlap, mined-and-replaced block, opened door, grown seed and water recovery");
}
static void line(void) {
  Hit h=site(SINGLE,0);
  Player *p=self();
  builder.held=true;
  tap_place(); assert(nc==1 && world[h.prev]==BOARD);
  for (int i=0;i<15;i++) act_tick(empty());
  assert(builder.at==1);
  for(int i=0;i<33;i++) act_tick((Cmd){.slot=-1,.dx=1});
  assert(builder.at>=5 && builder.at<=6);
  int n=builder.at;
  for(int j=0;j<n;j++) assert(at(64+j,30,68)==BOARD && at(64+j,31,68)==AIR);
  builder.held=false;
  for(int i=0;i<14;i++) act_tick((Cmd){.slot=-1,.dx=1});
  assert(builder.at==n && p->inv[BOARD]==50-n);
  builder.held=true;
  act_tick(empty()); assert(builder.at==n);
  look_at(v(67.5f,30.5f,68.5f));
  show("line");
  undo(); assert(builder.at==n-1);
  builder.held=false;
  Hit q=look_at(v(p->pos.x,29.99f,70.5f));
  assert(q.prev>=0 && world[q.prev]==AIR);
  tap_place();
  assert(nc==1 && builder.used==builder.at);
  int count=builder.at;
  redo(); assert(builder.at==count);
  puts("PASS L2 hold along floor while strafing, no accidental stacks, release cancels, new work clears redo");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  strcpy(basepath,argv[1]); textures(); front();
  build_walk(); every_plan(); guards(); line();
  close_builder(); generate(4321,1); openpage(PLAY);
  int seedCount=self()->inv[BEAN];
  self()->inv[DIRT]=4;
  open_palette();
  button(14); button(14); button(14);
  assert(paletteTiles[cur]==GRASS && !self()->inv[GRASS]);
  button(3); assert(page==BOOK && cur==MAKE_MEADOW && !needs_oven(cur));
  button(0); button(1); button(0);
  assert(builder.on && self()->inv[GRASS]==4 && !self()->inv[DIRT] &&
         self()->inv[BEAN]==seedCount-1 && self()->belt[self()->slot]==GRASS);
  puts("PASS meadow recipe from palette and return to building");
}
