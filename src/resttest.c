#define main lumenwild_entry
#include "main.c"
#undef main
static void capture(const char *name,D now) {
  rest_panel(now); grab(basepath,name); assert(!done);
}
static void rest_setup(void) {
  // Build a cot on the camp platform then set it with the normal use action.
  new_mode(0); Player *p=self();
  p->inv[BOARD]=8; p->inv[WOOL]=2;
  command(p,CRAFT,9); assert(p->inv[BED]==1);
  assert(use_material(BED));
  Hit h=look_at(v(64.5f,17.99f,69.5f));
  assert(h.prev==idx(64,18,69));
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(world[h.prev]==BED && !p->inv[BED]);
  h=look_at(v(64.5f,18.5f,69.5f));
  assert(!own_cot(p,h.k));
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(own_cot(p,h.k));
}
static void no_skip(void) {
  Player *p=self(); Hit h=aim(p); Cmd c={.slot=-1,.bits=USE};
  assert(!rest_use(p,h,&c,-1) && c.bits==USE);
  s.tick=8411;
  listenfd=2; assert(!rest_use(p,h,&c,-1) && c.bits==USE); listenfd=-1;
  client=true; assert(!rest_use(p,h,&c,-1) && c.bits==USE); client=false;
  s.mode=3; assert(!rest_use(p,h,&c,-1) && c.bits==USE); s.mode=0;
  assert(!rest_use(p,h,&c,0));
  p->food=1;
  assert(rest_use(p,h,&c,-1) && !c.bits && page==PLAY && strstr(p->note,"EAT"));
  p->food=3; c.bits=USE;
  int k=h.k+2*W*W;
  assert(change(k,GLASS));
  assert(rest_use(p,h,&c,-1) && page==PLAY && strstr(p->note,"CLEAR"));
  assert(change(k,SEA)); c.bits=USE;
  assert(rest_use(p,h,&c,-1) && page==PLAY && strstr(p->note,"CLEAR"));
  assert(change(k,AIR)); c.bits=USE;
  assert(rest_use(p,h,&c,-1) && page==REST && !c.bits);
  capture("rest",1120);
  State original=s;
  button(1); assert(page==PLAY && !memcmp(&s,&original,sizeof s));
  puts("PASS crafted cot, first set, no day, low food, wet or covered cot, shared or timed skip, cancel preserves island");
}
static void guard_test(void) {
  Player *p=self();
  V old=p->pos;
  p->pos=v(64.5f,18,73.5f);
  look_at(v(64.5f,18.55f,69.5f));
  assert(aim(p).k==restBed);
  Mob save=s.crit[1];
  s.crit[1]=(Mob){.kind=2,.pos=v(64.5f,18,71.5f),.hp=3};
  int lanterns[245],n=0;
  for(int x=61;x<=67;x++) for(int y=16;y<=20;y++) for(int z=70;z<=76;z++)
    if(at(x,y,z)==LAMP) { lanterns[n++]=idx(x,y,z); put(x,y,z,AIR); }
  assert(!nearby(p,LAMP));
  assert(!mob_blocked(s.crit+1,s.crit[1].pos));
  assert(rest_check(p) && strstr(rest_check(p),"WISP"));
  nc=0; int k=idx(64,19,74);
  assert(!world[k] && change(k,LAMP));
  assert(!rest_check(p)); assert(change(k,AIR));
  for(int i=0;i<n;i++) world[lanterns[i]]=LAMP;
  s.crit[1]=save;
  p->pos=old;
  look_at(v(64.5f,18.5f,69.5f));
  puts("PASS nearby wisp blocks rest, a lantern makes rest safe");
}
static int plot(int x,int z,int block) {
  put(x,27,z,DIRT); put(x,27,z+1,SEA); put(x,28,z,block);
  return idx(x,28,z);
}
static void sunrise(void) {
  Player *p=self();
  p->hp=3; p->food=5;
  V before=p->pos;
  int total=176;
  for(int j=0;j<total;j++) plot(40+j%32,51+(j/32)*2,SPROUT);
  int berries=plot(82,52,CANE),oven=plot(82,54,BAKING);
  // A ripening plant cannot become a solid block inside a resident.
  int occupied=plot(83,58,BLOOM);
  Mob original=s.crit[0];
  s.crit[0].pos=v(83.5f,28,58.5f);
  refresh_sky();
  int id=slot;
  assert(savegame());
  Cmd c={.bits=USE,.slot=-1};
  assert(rest_use(p,aim(p),&c,-1) && page==REST);
  D days=s.days,seed0=s.rng;
  button(0);
  // A real A press starts the rest. Pin visual time for reproducible
  // captures of the moving fireflies on slow and fast machines.
  D start=1120;
  sleepStart=start;
  assert(dozing && (D)s.days==days+1 && s.rng==seed0);
  assert(page==REST && s.tick%DAY==MORNING && !dist(p->pos,before));
  assert(harvests>=total+1 && baked>=1 && p->hp==7 && p->food==4 && dirty && milestone);
  for(int j=0;j<total;j++) assert(at(40+j%32,28,51+(j/32)*2)==FRUIT);
  assert(world[berries]==RIPE && world[oven]==READY && world[occupied]==BLOOM);
  capture("sunset",start); capture("light",start+720); capture("morning",start+1370);
  s.crit[0]=original;
  button(0); assert(!dozing && page==PLAY && p->food==4 && (D)s.days==days+1);
  D terrain=digest(world,SZ);
  assert(valid(&s) && begin_autosave() && finish_write(true)==1);
  closeworld(); front();
  assert(openworld(basepath,id,0,0)==1 && !badmain && digest(world,SZ)==terrain);
  assert(!dist(p->pos,before) && p->food==4 && p->hp==7 && s.tick%DAY==MORNING);
  assert(own_cot(p,aim(p).k));
  puts("PASS 176 planted crops, blocked fruit, berries and oven advance, exact food and heal, single use, same position and autosave");
}
static void long_day(void) {
  assert(expand_world(4,FAIR_SKIES|LONG_DAYS));
  s.mode=1;
  s.tick=2*8520;
  V old=self()->pos;
  openpage(PLAY);
  Cmd c={.slot=-1,.bits=USE};
  assert(rest_use(self(),aim(self()),&c,-1) && page==REST);
  int food=self()->food;
  rest_action(1,0,UINT32_MAX-500);
  assert(dozing && solar_tick()%DAY==MORNING && s.tick==2*(DAY+MORNING));
  rest_action(0,0,50); assert(dozing);
  rest_action(0,0,1200); assert(!dozing && page==PLAY && self()->food==food);
  assert(!dist(old,self()->pos));
  closeworld();
  puts("PASS long daylight on a 256 world, Haven rest and millisecond wrap");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  strcpy(basepath,argv[1]); textures(); front();
  rest_setup(); no_skip(); guard_test(); sunrise(); long_day();
}
