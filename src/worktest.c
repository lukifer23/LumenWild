// Build through the controls on two unmodified Haven islands. Then use
// a flat test site to inspect every possible plan and rotation.
#define main lumenwild_entry
#include "main.c"
#undef main
static void shot(const char *name) { paint(); grab(basepath,name); assert(!done); }
static void plan_page(int shape) {
  button(6); button(9);
  assert(page==PLANS);
  for (int i=0;i<PLAN_COUNT && cur!=shape;i++) button(11);
  assert(cur==shape);
}
static void place_plan(int shape) {
  assert(page==PLAY && shape==pattern);
  Player *p=self();
  Hit h=build_hit(p,aim(p),pattern);
  Plan plan=facing_plan(p,h,shape,buildTurns);
  if (plan.error) printf("Plan %d failed: %s at %d,%.2f\n",shape,plan.error,h.prev,h.t);
  assert(!plan.error && plan.n>0);
  button(13);
  assert(next.bits==USE);
  next.bits|=plan_bits(pattern,buildTurns);
  act_tick(next); next=(Cmd){.slot=-1};
  assert(nc==plan.n);
  for (int i=0;i<plan.n;i++) assert(world[plan.cells[i]]==plan.blocks[i]);
}
static void fresh_island(void) {
  seed=11790;
  button(10); button(14); choose_row(entries()-1);
  assert(page==PLAY && s.mode==1 && s.seed==11790);
  walk_to(60.5f,65.5f);
  harvest(59,21,65,.5f);
  for(int y=18;y<22;y++) harvest(58,y,65,.5f);
  assert(self()->inv[LOG]==4);
  walk_to(64.5f,65.5f);
}
static void lookout_walk(void) {
  fresh_island();
  Player *p=self();
  plan_page(LOOKOUT);
  shot("lookout");
  button(2);
  shot("turn");
  button(3); assert(page==BOOK && cur==MAKE_BOARD);
  button(0); button(0); button(1);
  assert(page==PLANS && cur==LOOKOUT && previewTurns==1 && p->inv[BOARD]==26);
  button(3); assert(page==BOOK && recipes[cur].out==STEPS);
  button(0); button(1);
  assert(page==PLANS && cur==LOOKOUT && p->inv[STEPS]==6 && p->inv[BOARD]==24);
  for(int i=0;i<3;i++) button(2);
  shot("ready");
  button(0);
  assert(!buildTurns && pattern==LOOKOUT && p->belt[p->slot]==BOARD);
  Hit h=look_at(v(64.5f,17.99f,68.5f));
  assert(h.prev==idx(64,18,68));
  shot("outline");
  place_plan(LOOKOUT);
  assert(p->inv[BOARD]==4 && p->inv[LAMP]==2 && p->inv[STEPS]==2);
  assert(at(64,18,68)==STEPS && at(64,22,70)==LAMP);
  look_at(v(64.5f,20.75f,68.5f));
  shot("built");
  D before=digest(world,SZ);
  int ladders=p->inv[STEPS];
  button(8);
  assert(!s.pinTime && pattern==SINGLE && p->belt[p->slot]==STEPS && p->inv[STEPS]==ladders);
  assert(before==digest(world,SZ));
  walk_to(69.5f,65.5f);
  walk_to(69.5f,68.9f);
  look_at(v(64.5f,20.12f,69.5f));
  shot("tower");
  walk_to(69.5f,65.5f);
  walk_to(64.5f,65.5f);
  walk_to(64.5f,68.5f);
  for (int i=0;i<42 && p->pos.y<22;i++) act_tick((Cmd){.bits=JUMP,.slot=-1});
  assert(p->pos.y>=22);
  walk_to(64.5f,69.5f);
  await_ground();
  assert(p->pos.y>=21.99f && !blocked(p->pos));
  look_at(v(64.5f,17.99f,62.5f));
  shot("vista");
  leave_island();
  button(6); button(0);
  assert(page==PLAY && digest(world,SZ)==before && p->pos.y>=21.99f && !movedOnLoad);
  leave_island();
  puts("PASS harvest, supplies, plan angle, build, SEL+R1, climb four rungs and resume on the lookout");
}
static void pier_walkthrough(void) {
  fresh_island();
  Player *p=self();
  pier_walk();
  plan_page(WHARF); shot("pier");
  button(0);
  look_at(v(64.5f,18,84.5f));
  Hit h=build_hit(p,aim(p),WHARF);
  assert(h.k==idx(64,17,84) && world[h.k]==SEA);
  shot("pier-outline");
  place_plan(WHARF);
  assert(p->inv[BOARD]==1 && !p->inv[LOG] && p->inv[LAMP]==1);
  for (int z=84;z<=88;z++) for (int x=63;x<=65;x++)
    assert(at(x,17,z)==SEA && at(x,18,z)==BOARD);
  button(8); assert(pattern==SINGLE);
  walk_to(64.5f,84.5f);
  look_at(v(64.5f,19.2f,88));
  shot("pier-built");
  walk_to(64.5f,88.3f);
  assert(p->pos.y>=18.99f);
  act_tick((Cmd){.slot=6});
  look_at(v(64.5f,18,90.5f));
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(s.anglers[0].timer>REEL_TICKS);
  while (s.anglers[0].timer>REEL_TICKS) act_tick((Cmd){.slot=-1});
  shot("pier-bite");
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(s.anglers[0].fish==1);
  leave_island();
  button(6); button(0);
  assert(s.anglers[0].fish==1 && at(64,18,87)==BOARD);
  leave_island();
  puts("PASS harvest, target water, build over 15 water cells, walk deck, catch sunfin and reload");
}
static Hit clear_site(void) {
  generate(1701,1);
  for (int i=0;i<N;i++) in[i]=(Cmd){.slot=-1};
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
  for (int z=58;z<78;z++) for (int x=55;x<75;x++)
    for (int y=29;y<H;y++) put(x,y,z,y==29 ? ROCK : AIR);
  refresh_sky();
  Player *p=self();
  p->pos=v(64.5f,30,73.5f);
  p->yaw=0; p->pitch=-atan2f(1.57f,5.f); p->ground=1;
  Hit h=aim(p);
  assert(h.prev==idx(64,30,68));
  nc=0;
  openpage(PLAY);
  return h;
}
static void plans(void) {
  Player *p=self();
  for (int i=0;i<PLAN_COUNT;i++) for (int t=0;t<4;t++) {
    Hit h=clear_site();
    int item=required_material(i);
    if (!item) item=BOARD;
    p->belt[0]=item;
    Blueprint b=layout(i,item);
    assert(b.n>0 && b.n<=PLAN_CELLS);
    for (int j=1;j<ITEMS;j++) p->inv[j]=b.cost[j];
    Plan a=facing_plan(p,h,i,t);
    assert(a.n==b.n && !a.error);
    for (int j=0;j<a.n;j++) {
      int expected=b.parts[j].block;
      if(expected==SUN_N || expected==BEND_N || expected==DART_N) expected+=t;
      else if(expected==SUN_S) expected=SUN_N+(t+2)%4;
      assert(a.blocks[j]==expected && !world[a.cells[j]]);
      for(int k=0;k<j;k++) assert(a.cells[j]!=a.cells[k]);
    }
    D before=digest(world,SZ);
    for (int j=1;j<ITEMS;j++) if (b.cost[j]) {
      p->inv[j]--;
      build_or_use(p,h,i,t);
      assert(!nc && before==digest(world,SZ) && p->inv[j]+1==b.cost[j]);
      p->inv[j]++;
    }
    int k=a.cells[0];
    s.p[1].active=1;
    s.p[1].pos=v(k%W+.5f,k/(W*W),k/W%W+.5f);
    build_or_use(p,h,i,t);
    assert(!nc && before==digest(world,SZ));
    s.p[1].active=0;
    Mob *m=&s.crit[0];
    V old=m->pos;
    m->pos=s.p[1].pos;
    build_or_use(p,h,i,t);
    assert(!nc && before==digest(world,SZ));
    m->pos=old;
    merge(in,(Cmd){.slot=-1,.bits=USE|plan_bits(i,t)});
    merge(in,(Cmd){.slot=-1});
    assert(in->bits==(USE|plan_bits(i,t)));
    step();
    // The organ starts its own light circuit in the placement tick.
    assert(nc==a.n+2*(i==SUN_ORGAN) && !(in->bits&BUILD_MASK));
    for (int j=0;j<a.n;j++) {
      int expect=a.blocks[j];
      if(i==SUN_ORGAN && expect==SENSOR) expect=SENSOR_ON;
      if(i==SUN_ORGAN && expect==MUSIC_BOX) {
        expect=MUSIC_ON;
        assert(box_song(a.cells[j])==GLASS_SONG && light_control(a.cells[j]));
      }
      assert(world[a.cells[j]]==expect);
    }
    for (int j=1;j<ITEMS;j++) assert(!p->inv[j]);
  }
  printf("PASS %d plans at four rotations, every shortage, player and NPC exclusion, merged input and exact costs\n",PLAN_COUNT);
}
// A hollow plan reserves space for the room as well as its walls.
// Check the box test against per-cell collision at its faces, interior,
// corners and ceiling, including a traveler riding above the water.
static void volume_checks(void) {
  Hit h=clear_site();
  Player *p=self();
  p->inv[BOARD]=40;p->inv[GLASS]=30;p->inv[STEPS]=5;
  for (int t=0;t<4;t++) {
    Plan plan=facing_plan(p,h,GLASS_SPIRE,t);
    assert(plan.n==58 && !plan.error);
    int x0=W,z0=W,x1=0,z1=0;
    for(int i=0;i<plan.n;i++) {
      int k=plan.cells[i],x=k%W,z=k/W%W;
      x0=min(x0,x);x1=max(x1,x);z0=min(z0,z);z1=max(z1,z);
    }
    assert((x1-x0+1)*(z1-z0+1)==12);
    for (int n=0;n<1024;n++) {
      V pos=v(x0-1+(n%8)*.75f,28+(n/64)*.75f,z0-1+((n/8)%8)*.75f);
      if (n%3==0) pos.x=x0-.28f;
      if (n%5==0) pos.z=z1+1.28f;
      if (n%7==0) pos.y=39.f;
      s.p[1].pos=pos;s.p[1].active=1;
      s.far.sailing[1]=n&1;
      bool blocked=false;
      for(int z=z0;z<=z1;z++) for(int x=x0;x<=x1;x++) for(int y=30;y<=38;y++)
        blocked|=in_cell(pos,traveler(1),x,y,z);
      assert(blocked==(site_occupant(x0,30,z0,x1,38,z1)!=NULL));
      s.p[1].active=s.far.sailing[1]=0;
    }
    int empty=idx(x0+1,32,z0+1);
    for (int i=0;i<plan.n;i++) assert(empty!=plan.cells[i]);
    s.p[1].pos=v(x0+1.5f,32,z0+1.5f);
    s.p[1].active=1;
    Plan occupied=facing_plan(p,h,GLASS_SPIRE,t);
    assert(occupied.error && strstr(occupied.error,"PLAYER"));
    s.p[1].active=0;
    put(x0+1,32,z0+1,LEAF);
    Plan tree=facing_plan(p,h,GLASS_SPIRE,t);
    char label[44];
    plan_problem(&tree,label,sizeof label);
    assert(tree.obstacle==empty+1 && strstr(label,"CANOPY") && strstr(label,"Y32"));
    build_or_use(p,h,GLASS_SPIRE,t);
    assert(!strcmp(p->note,label) && p->inv[BOARD]==40 && !nc);
    put(x0+1,32,z0+1,AIR);
    put(x1,29,z1,AIR);
    Plan floor=facing_plan(p,h,GLASS_SPIRE,t);
    assert(floor.obstacle==-idx(x1,29,z1)-1);
    plan_problem(&floor,label,sizeof label);
    assert(strstr(label,"LEVEL GROUND") && strstr(label,"Y29"));
    put(x1,29,z1,ROCK);
  }
  puts("PASS 4096 building bounds, all four hollow tower interiors, overhead foliage, missing foundations and identical preview and refusal");
}
static void picking(void) {
  Hit h=clear_site();
  Player *p=self();
  pattern=BRIDGE; buildTurns=3;
  p->inv[ROCK]=1;
  U belt[8]; memcpy(belt,p->belt,sizeof belt);
  button(8);
  assert(!memcmp(belt,p->belt,sizeof belt) && p->slot==2 && !buildTurns && !pattern);
  put(64,29,68,GLASS);
  button(8);
  assert(page==BOOK && recipes[cur].out==GLASS && !p->inv[GLASS]);
  button(1);
  p->inv[GLASS]=2;
  put(64,29,67,LOG);
  button(8);
  assert(p->belt[p->slot]==GLASS && p->inv[GLASS]==2 && p->belt[2]==ROCK);
  put(64,29,68,DOOR);
  button(8);
  assert(p->slot==0 && pattern==ENTRY);
  put(64,29,68,HEART);
  D before=digest(world,SZ);
  button(8);
  assert(pattern==ENTRY && before==digest(world,SZ));
  s.crit[0].pos=v(64.5f,30,70.5f);
  put(64,29,68,ROCK);
  assert(in_sight(p,h,6)>=0);
  assert(!match_block() && p->slot==0);
  listenfd=123;
  button(8); assert(next.bits==PING);
  act_tick(next);
  assert(s.pinTime==900 && s.pinX==64 && s.pinZ==73);
  act_tick((Cmd){.slot=-1});
  assert(s.pinTime==899);
  listenfd=-1; next=(Cmd){.slot=-1};
  plan_page(WALL);
  button(10); assert(planItem==GLASS);
  button(2); button(0);
  assert(pattern==WALL && buildTurns==1 && p->belt[p->slot]==GLASS);
  puts("PASS SEL+R1 selects existing slots, finds missing recipe, respects front glass, NPC and protected heart, keeps crew rally");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for (int i=0;i<N;i++) peers[i].fd=-1;
  textures(); front();
  lookout_walk();
  pier_walkthrough();
  plans();
  volume_checks();
  picking();
}
