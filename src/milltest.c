#define main lumenwild_entry
#include "main.c"
#undef main

static void point(V p) {
  Player *me=self();
  V d=add(p,mul(eyes(me),-1));
  me->yaw=atan2f(d.x,-d.z);
  me->pitch=atan2f(d.y,hypotf(d.x,d.z));
}
static void photo(const char *name) {
  D terrain=digest(world,SZ);
  State initial=s;
  paint();grab(basepath,name);
  assert(!done && !memcmp(&initial,&s,sizeof s) && terrain==digest(world,SZ));
}
static void countryside(int town,int number,bool night) {
  char name[42];snprintf(name,sizeof name,"%d-stage-%d%s",town,number,night ? "-dark" : "");
  int x=village_x(6+2*town);
  self()->pos=v(x+.5f,19.04f,72.5f);
  point(v(x+.5f,20.36f,62.3f));
  s.tick=night ? 9800 : 2100;
  self()->ttl=0;
  photo(name);
}
static void rank_up(int t,int i) {
  assert(s.trust[t]==i);
  const Project *job=projects+i;
  Player *p=self();
  int id=6+2*t+(job->role==BAKER);
  Mob *m=s.crit+id;
  m->pos=v(lane_x(id)+.5f,18,64.5f);
  m->a=PI;
  p->pos=add(m->pos,v(0,0,2.1f));
  p->inv[job->deal.pay]=job->deal.cost;
  point(add(m->pos,v(0,1.22f,0)));
  D sum=digest(world,SZ);
  milestone=false;
  button(3);
  assert(page==TALK && speaker==id && deals[0]==deal_id(id,job->deal));
  int stale=deals[0],prior=p->inv[job->deal.product];
  button(0);
  assert(s.trust[t]==i+1 && milestone && dirty && !p->inv[job->deal.pay]);
  assert(p->inv[job->deal.product]==prior+job->deal.count);
  button(1);
  command(p,BARTER,stale);
  assert(p->inv[job->deal.product]==prior+job->deal.count && s.trust[t]==i+1);
  assert(digest(world,SZ)==sum);
}
static void service_test(int t) {
  int x=lane_x(6+2*t),b=x+8;
  int crop=idx(x-1,18,66),stove=idx(b-1,18,66),inside=idx(b,18,58);
  int other=idx(x+1,18,66);
  assert(!fast_crop(crop) && pie_yield(stove)==2);
  countryside(t,0,false);
  for(int i=0;i<4;i++) {
    rank_up(t,i);
    assert(has_bunting(t)==(i+1>=FRIENDS));
    assert(mill_turns(t) && fast_crop(crop) && fast_crop(idx(b+1,18,68)));
    assert(pie_yield(stove)==(i ? 3 : 2) && pie_yield(inside)==pie_yield(stove));
    assert(pie_yield(other)==2);
    countryside(t,i+1,false);
  }
  countryside(t,4,true);
  int tie=idx(x+1,21,62),tileAtTie=world[tie],space=idx(x+4,21,62);
  assert(has_bunting(t) && change(tie,AIR) && !has_bunting(t));
  assert(change(tie,tileAtTie) && has_bunting(t));
  assert(change(space,GLASS) && !has_bunting(t));
  assert(change(space,AIR) && has_bunting(t));
  // Nothing grows through a roof extension, a missing wind hub
  // or a filled canal. A repaired window or pump works immediately.
  assert(change(idx(x+1,22,63),GLASS));
  assert(!mill_turns(t) && !fast_crop(crop) && watered(crop));
  countryside(t,5,false);
  assert(change(idx(x+1,22,63),AIR));
  assert(mill_turns(t));
  int roof=idx(x,22,62),tile=world[roof];
  assert(change(roof,AIR) && !fast_crop(crop) && !mill_mount(t));
  assert(change(roof,tile) && fast_crop(crop));
  int canal=idx(x-2,17,66);
  assert(change(canal,BLOCK) && !fast_crop(crop) && !watered(crop));
  assert(change(canal,SEA) && fast_crop(crop));
  int pane=idx(b-1,19,61);
  assert(change(pane,OPEN_TOP) && pie_yield(stove)==2 && !bakery_windows(t));
  assert(change(pane,GLASS) && pie_yield(stove)==3);
}
static void village_projects(const char *out,int slot,bool wide) {
  assert(!openworld(out,slot,1,1701));
  if (wide) assert(expand_world(1,0));
  openpage(PLAY);
  service_test(0);
  assert(!s.trust[1] && !mill_turns(1) && !bakery_windows(1));
  service_test(1);
  self()->pos=v(43.5f,18,64.5f);
  int oven=idx(46,18,66),crop=idx(38,18,66);
  assert(change(crop,SPROUT));
  self()->inv[BOARD]=1;self()->inv[FRUIT]=1;
  bake(self(),oven);
  assert(!self()->inv[BOARD] && !self()->inv[FRUIT] && world[oven]==BAKING);
  D terrain=digest(world,SZ);
  assert(savegame() && openworld(out,slot,1,0)==1 && !badmain);
  assert(terrain==digest(world,SZ) && s.trust[0]==4 && s.trust[1]==4);
  assert(fast_crop(crop) && pie_yield(oven)==3 && world[oven]==BAKING);
  tend_night(360);
  assert(world[oven]==READY && world[crop]==FRUIT);
  self()->inv[FOOD]=997;
  bake(self(),oven);
  assert(world[oven]==READY && self()->inv[FOOD]==997 && strstr(self()->note,"THREE"));
  self()->inv[FOOD]=996;
  bake(self(),oven);
  assert(world[oven]==OVEN && self()->inv[FOOD]==999);
  assert(savegame() && openworld(out,slot,1,0)==1);
  assert(world[oven]==OVEN && world[crop]==FRUIT && self()->inv[FOOD]==999);
  printf("PASS %d wide, both towns, all 8 requests, protected edits, ready oven and sleep through two restarts\n",W);
  closeworld();
}
static void farm(int shape,int turns) {
  generate(1701,1);
  openpage(PLAY);
  s.trust[0]=2;
  for(int z=61;z<76;z++) for(int x=58;x<=70;x++)
    for(int y=29;y<H;y++) put(x,y,z,y==29 ? ROCK : AIR);
  refresh_sky();
  Player *p=self();
  p->pos=v(64.5f,30,73.5f);p->yaw=0;p->pitch=-atan2f(1.57f,5.f);p->ground=1;
  Hit h=aim(p);
  p->slot=0;p->belt[0]=required_material(shape);
  Blueprint b=blueprint(shape);
  for(int j=1;j<ITEMS;j++) p->inv[j]=b.cost[j];
  Plan plan=facing_plan(p,h,shape,turns);
  assert(!plan.error && plan.n==b.n);
  nc=0;
  build_or_use(p,h,shape,turns);
  assert(nc==plan.n);
  int stove=-1,beds=0;
  for(int i=0;i<plan.n;i++) {
    int k=plan.cells[i];
    assert(world[k]==plan.blocks[i]);
    if(world[k]==OVEN) stove=k;
    if(world[k]!=DIRT) continue;
    int f=k+W*W;
    beds++;
    assert(change(f,SPROUT));
    assert(fast_crop(f) && watered(f));
    s.trust[0]=0;assert(!fast_crop(f));s.trust[0]=2;
    int band=(SZ+179)/180;
    s.tick=180+f/band;
    tend_world();assert(world[f]==BLOOM);
    s.tick+=180;
    tend_world();assert(world[f]==FRUIT);
  }
  if(shape==GARDEN) { assert(beds==4);return; }
  assert(stove>0 && pie_yield(stove)==3);
  s.trust[0]=1;assert(pie_yield(stove)==2);s.trust[0]=2;
  int glass=stove+2*W*W;
  assert(change(glass,AIR) && pie_yield(stove)==2);
  assert(change(glass,GLASS) && pie_yield(stove)==3);
  p->belt[0]=BEAN;p->inv[BOARD]=2;p->inv[FOOD]=997;
  keep_fish(0,SUNFIN,1);
  assert(fish_action(p,(Hit){.k=stove}));
  assert(p->inv[BOARD]==2 && p->inv[FOOD]==997 && s.anglers[0].fish==1);
  p->inv[FOOD]=996;
  assert(fish_action(p,(Hit){.k=stove}));
  assert(p->inv[BOARD]==1 && p->inv[FOOD]==999 && !s.anglers[0].fish);
}
static Cmd use_tap(Player *p) {
  Cmd tap={.bits=USE,.slot=-1};
  quote_use(p,&tap);
  assert((tap.bits&QUOTED_USE) && tap.surface);
  return tap;
}
static void use_delays(void) {
  generate(1701,1);openpage(PLAY);
  Player *p=self();
  int stock=p->inv[BEAN];
  pier_walk();
  Cmd cast=use_tap(p);
  act_tick(cast);
  Angler *a=s.anglers;
  assert(a->timer>REEL_TICKS && p->inv[BEAN]==stock-1);
  int time=a->timer;
  act_tick(cast);
  assert(a->timer==time-1 && p->inv[BEAN]==stock-1);
  while (a->timer>1) act_tick((Cmd){.slot=-1});
  Cmd reel=use_tap(p);
  act_tick((Cmd){.slot=-1});
  assert(!a->timer && !a->fish);
  act_tick(reel);
  assert(!a->timer && !a->fish && p->inv[BEAN]==stock-1);
  act_tick(cast);
  while (a->timer>1) act_tick((Cmd){.slot=-1});
  act_tick(use_tap(p));
  assert(!a->timer && a->fish==1 && p->inv[BEAN]==stock-2);
  // Two identical-looking animals cross in front of the player.
  generate(1701,1);
  p=self();
  p->pos=v(43.5f,18,66.5f);
  for(int i=0;i<2;i++) {
    Mob *m=s.crit+i;
    assert(grazer_id(i));
    m->pos=v(43.5f+2*i,18,64.5f);m->wait=0;
  }
  point(v(43.5f,18.69f,64.5f));p->slot=0;p->belt[0]=BUSH;
  p->inv[BUSH]=1;p->inv[WOOL]=0;
  assert(aimed_mob(p,aim(p))==0);
  Cmd feed=use_tap(p);
  s.crit[0].pos.x+=2;s.crit[1].pos.x-=2;
  assert(aimed_mob(p,aim(p))==1);
  act_tick(feed);
  assert(p->inv[BUSH]==1 && !p->inv[WOOL] && strstr(p->note,"TARGET CHANGED"));
  act_tick(use_tap(p));
  assert(!p->inv[BUSH] && p->inv[WOOL]==1 && !s.crit[0].wait && s.crit[1].wait);
  puts("PASS duplicate cast, expired reel, last-tick catch and two grazers swapping places");
}
static void simultaneous(void) {
  generate(1701,1);
  openpage(PLAY);
  for(int i=0;i<N;i++) in[i]=(Cmd){.slot=-1};
  s.trust[0]=2;
  int k=idx(46,18,66);
  put(46,18,66,READY);
  Player *q=s.p+1;
  for(int i=0;i<2;i++){
    Player *p=s.p+i;
    if (i) *p=*self();
    p->active=1;
    p->pos=v(i ? 46.5f : 44.5f,18,i ? 64.5f : 66.5f);
    p->yaw=i ? PI : PI*.5f;
    p->pitch=-.38f;
    p->slot=0;p->belt[0]=BUSH;
    p->inv[FRUIT]=p->inv[BOARD]=1;p->inv[FOOD]=0;
    assert(aim(p).k==k);
  }
  in[0]=use_tap(self());
  Cmd tap=use_tap(q),up={.slot=-1};
  Peer peer={.id=1};
  assert(!handle(&peer,2,(U*)&tap,BASIC_CMD) && !handle(&peer,2,(U*)&tap,sizeof tap));
  assert(!handle(&peer,2,(U*)&up,QUOTED_CMD));
  Cmd bad=tap;bad.bits&=~USE;
  assert(!handle(&peer,2,(U*)&bad,QUOTED_CMD));
  bad=tap;bad.bits|=PERSONAL_PLAN;
  assert(!handle(&peer,2,(U*)&bad,QUOTED_CMD));
  assert(handle(&peer,2,(U*)&tap,QUOTED_CMD));
  assert(handle(&peer,2,(U*)&up,BASIC_CMD));
  assert(in[1].bits==tap.bits && in[1].surface==tap.surface);
  step();
  assert(world[k]==OVEN && self()->inv[FOOD]==3 && !q->inv[FOOD]);
  assert(q->inv[BOARD]==1 && q->inv[FRUIT]==1 && strstr(q->note,"TARGET CHANGED"));
  assert(!(in[1].bits&(USE|BUILD_MASK)));
  // No bait-and-switch when a window breaks, a different species becomes
  // most plentiful, or another player steps between the cook and the tray.
  in[1]=use_tap(q);
  int pane=idx(46,19,61);
  assert(change(pane,AIR) && pie_yield(k)==2);
  step();
  assert(world[k]==OVEN && q->inv[BOARD] && q->inv[FRUIT]);
  assert(change(pane,GLASS));
  q->belt[0]=BEAN;
  keep_fish(1,SUNFIN,1);
  in[1]=use_tap(q);
  keep_fish(1,1,2);
  step();
  assert(world[k]==OVEN && s.anglers[1].fish==3 && q->inv[BOARD]);
  in[1]=use_tap(q);
  self()->pos=v(46.5f,18,65.5f);
  step();
  assert(strstr(q->note,"IN THE WAY") && s.anglers[1].fish==3);
  self()->pos=v(44.5f,18,66.5f);
  in[1]=use_tap(q);
  step();
  assert(s.anglers[1].fish==2 && !q->inv[BOARD] && q->inv[FOOD]==3 && world[k]==OVEN);
  // Opening a friendship benefit invalidates an old quick trade too.
  Mob *m=s.crit+6;
  m->pos=v(39.5f,18,64.5f);m->wait=60;
  q->pos=v(39.5f,18,66.5f);q->yaw=0;q->pitch=-.16f;
  q->belt[0]=BUSH;q->inv[BUSH]=1;q->inv[BEAN]=0;
  assert(aimed_mob(q,aim(q))==6);
  in[1]=use_tap(q);
  s.trust[0]=FRIENDS;
  step();
  assert(q->inv[BUSH]==1 && !q->inv[BEAN] && strstr(q->note,"TARGET CHANGED"));
  in[1]=use_tap(q);
  step();
  assert(!q->inv[BUSH] && q->inv[BEAN]==9);
  puts("PASS simultaneous tray collection, delayed release, glazing, fish species, blocked reach, stale quick trade and retry");
}
static void kitchen_visibility(void) {
  generate_world(1701,1,true);
  assert(expand_world(1,0));
  openpage(PLAY);
  Player *p=self();
  p->pos=v(44.5f,18,66.5f);p->yaw=.5f*PI;p->pitch=-.39f;
  int k=idx(46,18,66),step=W*W;
  V tray=v(46.5f,19,66.5f);
  Lens eye=lens(p);
  find_yards(eye.eye);
  assert(!yards.stoves);
  s.trust[0]=2;
  find_yards(eye.eye);
  assert(yards.stoves && yards.ovens[0]==k);
  int count=yards.stoves;
  assert(change(k,READY) && change(k+step,BLOCK));
  find_yards(eye.eye);
  assert(yards.stoves==count-1);
  assert(change(k+step,AIR));
  find_yards(eye.eye);
  assert(yards.stoves==count && yards.ovens[0]==k);
  hd=0;
  assert(fitting_lens(eye,tray).slice->step==2);
  assert(!eye.slice && !fitting_lens(eye,add(tray,v(5,0,0))).slice);
  for(hd=0;hd<2;hd++) {
    if(hd) assert(!fitting_lens(eye,tray).slice);
    for(int i=0;i<SH;i++) for(int j=0;j<SW;j++) depth[i][j]=100;
    memset(pixels,0,sizeof pixels);
    s.p[1].pos=tray;
    s.p[1].active=1;
    D blank=digest((U*)pixels,sizeof pixels);
    oven_tray(eye,k,0);
    assert(blank==digest((U*)pixels,sizeof pixels));
    s.p[1].active=0;
    oven_tray(eye,k,0);
    assert(blank!=digest((U*)pixels,sizeof pixels) && !actorStep);
    if(!hd) for(int y=0;y<SH;y+=2) for(int x=0;x<SW;x+=2)
      for(int n=1;n<4;n++) {
        assert(pixels[y][x]==pixels[y+n/2][x+n%2]);
        assert(depth[y][x]==depth[y+n/2][x+n%2]);
      }
  }
  hd=0;
  puts("PASS oven cache reacts to rank and roof edits, occupied trays hidden, near samples match terrain");
}
#include "giftcases.h"
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();front();
  neighbors_walk();
  gift_plans();
  kitchen_visibility();
  simultaneous();
  use_delays();
  village_projects(basepath,1,false);
  village_projects(basepath,2,true);
  for(int i=0;i<4;i++){farm(GARDEN,i);farm(BAKEHOUSE,i);}
  puts("PASS 16 garden beds, 4 glass roofs, growth cadence, partial roofs, fish supper and full packs");
}
