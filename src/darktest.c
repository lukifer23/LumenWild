// The three dark creatures: warnings, counters, rewards, danger nights,
// the save format and the promise that older islands stay as they were.
#define main game_main
#include "main.c"
#undef main
static void idle(void) { memset(in,0,sizeof in);for(int i=0;i<N;i++) in[i].slot=-1; }
// A lit-by-nothing arena. Depth 18 is a field at night, 8 is a mine.
static Mob *stage(int slot,int breed,int y,float away) {
  generate(1701,0);
  s.wild.rules=DARK_READY|DARK_WILDS;
  s.days=9;s.tick=7333;idle();
  for(int j=0;j<M;j++) s.crit[j]=(Mob){.pos=v(5,30,5),.kind=2,.wait=30000};
  for(int x=84;x<109;x++) for(int z=20;z<=46;z++) for(int h=y-1;h<y+6;h++) put(x,h,z,h==y-1 ? ROCK : AIR);
  refresh_sky();
  Player *p=self();
  p->pos=v(96.5f,y+.01f,38.5f);p->yaw=0;p->pitch=-.3f;p->hp=10;p->hurt=0;p->food=6;
  Mob *m=s.crit+slot;
  *m=(Mob){.pos=v(96.5f,y+.01f,38.5f-away),.kind=2,.hp=foeHealth[breed],.a=PI};
  s.wild.breed[slot]=breed;
  assert(valid(&s));
  return m;
}
static void tick(void) { self()->food=6;step();assert(valid(&s)); }
static int until(int i,int phase,int most) {
  for(int n=0;n<most;n++) { if(s.wild.phase[i]==phase) return n; tick(); }
  return -1;
}
static void burrowers(void) {
  Mob *m=stage(11,BURROWER,8,6);
  Player *p=self();
  assert(!visible_mob(m));
  int n=until(11,FOE_WARN,400);
  assert(n>=0 && !visible_mob(m) && p->hp==10);
  n=until(11,FOE_HIT,60);
  assert(n>=BURROW_WARN-1 && p->hp==10);
  tick();assert(visible_mob(m));
  assert(until(11,FOE_OPEN,30)>=0 && p->hp==7 && s.impact[0].cause==WISP);
  // Out of breath: three clean hits with a bare hand.
  for(int i=0;i<3;i++) { assert(s.wild.phase[11]==FOE_OPEN);land_blow(p,11,1,0,0); }
  assert(m->hp<=0 && p->inv[COPPER]==3 && s.wild.trophy[0][0]==1 && valid(&s));
  // Stepping aside after it commits avoids the jump altogether.
  m=stage(11,BURROWER,8,6);p=self();
  assert(until(11,FOE_WARN,400)>=0);
  while(s.wild.timer[11]>6) tick();
  p->pos.x+=2.4f;
  assert(until(11,FOE_OPEN,60)>=0 && p->hp==10);
  // A lantern holds it off. A plank floor stops it.
  m=stage(11,BURROWER,8,6);put(98,8,39,LAMP);
  for(int i=0;i<700;i++) { tick();assert(s.wild.phase[11]==FOE_LURK && dist(m->pos,self()->pos)>3); }
  m=stage(11,BURROWER,8,8);
  for(int x=84;x<109;x++) for(int z=33;z<36;z++) put(x,7,z,BOARD);
  for(int i=0;i<500;i++) { tick();assert(m->pos.z<33.01f); }
  // Above ground there is nothing to fear from it.
  m=stage(11,BURROWER,18,4);
  for(int i=0;i<300;i++) { tick();assert(s.wild.phase[11]==FOE_LURK && self()->hp==10); }
  // It hunts in daylight too, since no sun reaches the mines.
  m=stage(11,BURROWER,8,6);s.tick=1500;
  assert(sun()>.5f && until(11,FOE_WARN,400)>=0);
  puts("PASS burrower mound, full warning, sidestep, recovery, lantern, plank floor, surface and daylight");
}
static void spitters(void) {
  Mob *m=stage(12,SPITTER,18,7);
  Player *p=self();
  assert(visible_mob(m) && until(12,FOE_WARN,200)>=0);
  int n=until(12,FOE_LURK,60);
  assert(n>=SPIT_WARN-1 && s.wild.glob[0].life && p->hp==10);
  for(n=0;n<90 && p->hp==10;n++) tick();
  assert(p->hp==8 && n>12 && !s.wild.glob[0].life);
  // A step to the side is enough, as it aims where you stood.
  m=stage(12,SPITTER,18,7);p=self();
  assert(until(12,FOE_WARN,200)>=0 && until(12,FOE_LURK,60)>=0);
  p->pos.x+=1.7f;
  for(int i=0;i<70;i++) { tick();assert(p->hp==10); }
  // Cover raised during the warning takes the shot.
  m=stage(12,SPITTER,18,7);p=self();
  assert(until(12,FOE_WARN,200)>=0);
  while(s.wild.timer[12]>2) tick();
  tick();tick();
  assert(s.wild.glob[0].life);
  for(int x=94;x<100;x++) for(int y=18;y<22;y++) put(x,y,36,GLASS);
  for(int i=0;i<60;i++) { tick();assert(p->hp==10); }
  // A Sunbrace returns it and finishes the spitter.
  m=stage(12,SPITTER,18,7);p=self();s.brace[0].worn=1;
  assert(until(12,FOE_WARN,200)>=0 && until(12,FOE_LURK,60)>=0);
  for(n=0;n<80 && !s.brace[0].catches;n++) { if(spit_near(p)) in[0].bits|=BRACE_TAP; tick(); }
  assert(s.brace[0].catches==1 && s.wild.glob[0].by==1 && p->hp==10);
  for(n=0;n<60 && m->hp>0;n++) tick();
  assert(m->hp<=0 && s.wild.trophy[0][1]==1 && p->hp==10);
  puts("PASS spitter warning, arc, sidestep, glass cover, returned shot and gland");
}
static void brutes(void) {
  Mob *m=stage(13,BRUTE,18,2.6f);
  Player *p=self();
  tick();
  land_blow(p,13,3,4,0);
  assert(m->hp==6 && s.wild.clang[13] && strstr(p->note,"SHIELD"));
  int n=until(13,FOE_WARN,200);assert(n>=0 && p->hp==10);
  land_blow(p,13,3,4,0);assert(m->hp==6);
  n=until(13,FOE_OPEN,80);
  assert(n>=SLAM_WARN && p->hp==6);
  land_blow(p,13,3,4,0);assert(m->hp==3);
  // Step back out of reach, then walk around to the open back.
  m=stage(13,BRUTE,18,2.4f);p=self();
  assert(until(13,FOE_WARN,200)>=0);
  p->pos.z+=2.2f;
  assert(until(13,FOE_OPEN,80)>=0 && p->hp==10);
  m=stage(13,BRUTE,18,3);p=self();m->a=0;
  assert(!shielded(p,13));
  land_blow(p,13,3,0,0);land_blow(p,13,3,0,0);
  assert(m->hp<=0 && p->inv[STAR]==4 && s.wild.trophy[0][2]==1);
  // The brace turns the blow and leaves the brute wide open.
  m=stage(13,BRUTE,18,2);p=self();s.brace[0].worn=1;
  assert(until(13,FOE_WARN,200)>=0);
  while(strike_left(13)>BRACE_OPEN-2) { assert(!in[0].bits);tick(); }
  assert(wisp_threat(p,true)==13);
  in[0].bits|=BRACE_TAP;
  for(n=0;n<40 && !s.brace[0].catches;n++) tick();
  assert(s.brace[0].catches==1 && p->hp>=10 && m->hp<6 && s.wild.phase[13]==FOE_OPEN);
  // It climbs one block and never floats or sinks.
  m=stage(13,BRUTE,18,9);
  for(int x=84;x<109;x++) put(x,18,34,ROCK);
  for(n=0;n<500 && dist(m->pos,self()->pos)>2.3f;n++) { tick();assert(!terrain_overlap(m->pos,body(m)) && m->pos.y<19.1f); }
  assert(n<500 && m->pos.y<18.3f);
  puts("PASS brute shield, slam warning, step back, back attack, brace, one block climb and plate");
}
static void seasons(void) {
  // Without the flag the same seed plays out tick for tick as before.
  generate(1703,0);s.days=5;s.tick=6900;idle();
  for(int i=0;i<2500;i++) step();
  assert(!memcmp(&s.wild,&(Wilds){0},sizeof s.wild));
  generate(1703,0);s.wild.rules=DARK_READY|DARK_WILDS;idle();
  for(int i=0;i<200;i++) tick();
  for(int i=0;i<M;i++) assert(!s.wild.breed[i]); // A gentle first day.
  int kinds=0;
  for(int day=1;day<8;day++) {
    s.days=day;s.tick=(s.tick/DAY+1)*DAY+900;tick();
    int n=0;
    for(int i=0;i<M;i++) if(s.wild.breed[i]) { n++;kinds|=1<<s.wild.breed[i]; }
    assert(n>=min(6,day) && n<=6);
  }
  assert(kinds==14);
  // Dawn ends it. Danger nights bring all of it back, and can be undone.
  Mob *m=stage(13,BRUTE,18,3);
  s.won=1;assert(!visible_mob(m) && wisp_threat(self(),false)<0);
  for(int i=0;i<200;i++) { tick();assert(self()->hp==10); }
  s.wild.rules|=DARK_NIGHTS;assert(visible_mob(m));
  assert(until(13,FOE_WARN,300)>=0);
  s.wild.rules&=~DARK_NIGHTS;assert(!visible_mob(m));
  // Peaceful worlds never see them, even with the flag set.
  for(int mode=1;mode<3;mode++) {
    m=stage(13,BRUTE,18,2);s.mode=mode;assert(!visible_mob(m));
    m=stage(11,BURROWER,8,3);s.mode=mode;
    for(int i=0;i<200;i++) { tick();assert(!visible_mob(s.crit+11) && s.wild.phase[11]==FOE_LURK); }
  }
  puts("PASS unchanged older island, first week, dawn, danger nights and peaceful worlds");
}
static void upkeep(void) {
  stage(12,SPITTER,18,7);
  Player *p=self();
  p->inv[COAT]=0;
  int before=cost(p,ROCK);
  for(int i=0;i<3;i++) s.wild.trophy[0][i]=TROPHIES;
  assert(cost(p,ROCK)<before && cost(p,GRASS)==cost(s.p+1,GRASS));
  s.wild.glob[1]=(Glob){add(p->pos,v(0,1,-.5f)),v(0,0,.1f),20,13,0,0};
  tick();assert(p->hp==9);
  State copy=s;
  s.wild.glob[2]=(Glob){p->pos,v(0,0,0),9,13,1,0};
  copy=s;switch_owner(&copy,2);
  assert(copy.wild.trophy[2][1]==TROPHIES && !copy.wild.trophy[0][1] && copy.wild.glob[2].by==3);
  int n=snapshot(0);
  for(int j=0;j<10;j++) {
    State bad=s;
    switch(j) {
      case 0: bad.wild.rules=8;break;
      case 1: bad.wild.rules=DARK_WILDS;break;
      case 2: bad.wild.rules=0;break;
      case 3: bad.wild.breed[12]=BREEDS;break;
      case 4: bad.wild.breed[GUARDIAN]=BRUTE;break;
      case 5: bad.wild.phase[12]=4;break;
      case 6: bad.wild.trophy[1][1]=100;break;
      case 7: bad.wild.glob[1]=(Glob){.life=5};break;
      case 8: bad.wild.glob[1]=(Glob){v(NAN,1,1),v(0,0,0),5,3,0,0};break;
      default: bad.wild.glob[0].spare=1;
    }
    assert(!valid(&bad));
  }
  (void)n;
  puts("PASS perks, seat change and ten damaged states");
}
static void copies(const char *base) {
  strcpy(basepath,base);
  assert(!open_snapshot(basepath,1,0,1701,0,0,false));
  Player *p=self();p->inv[STAR]=7;
  assert(savegame() && committedHeader.magic<DARK_MAGIC);
  D sum=committedHeader.sum,land=digest(world,volume_of(&s));
  closeworld();
  slot=1;openpage(CREATE);slotinfo();
  assert(occupied==PRIMARY && dark_choice());
  button(2);assert(page==COPY_SLOT && !copyDark);
  paint();grab(basepath,"copy-off");
  button(6);assert(page==COPY_SLOT && copyDark);
  paint();grab(basepath,"copy-on");
  int dest=destination;
  button(0);assert(page==CREATE && slot==dest);
  assert(openworld(basepath,1,0,0)==1 && committedHeader.sum==sum && !s.wild.rules);
  closeworld();
  assert(openworld(basepath,dest,0,0)==1 && committedHeader.magic==DARK_MAGIC && s.wild.rules==(DARK_READY|DARK_WILDS));
  assert(digest(world,volume_of(&s))==land && self()->inv[STAR]==7);
  s.days=4;s.wild.trophy[0][2]=3;
  assert(savegame());closeworld();
  assert(openworld(basepath,dest,0,0)==1 && s.wild.trophy[0][2]==3);
  // The page a player sees, and both switches.
  openpage(PAUSED);tools_open();cur=LEN(campTools)-1;paint();grab(basepath,"tools");
  button(0);assert(page==NIGHT_BOOK);
  for(int i=0;i<3;i++) { paint();char name[16];snprintf(name,16,"night%d",i);grab(basepath,name);button(14); }
  button(3);assert(!(s.wild.rules&DARK_NIGHTS));
  button(2);assert(!(s.wild.rules&DARK_WILDS));button(2);assert(s.wild.rules&DARK_WILDS);
  s.won=1;button(3);assert(s.wild.rules&DARK_NIGHTS);
  paint();grab(basepath,"danger");
  button(1);assert(page==PAUSED);
  closeworld();
  puts("PASS opt-in copy, original kept, v27 reopen, Night Book and its switches");
}
static void gallery(const char *base) {
  struct { int slot,breed,y;float away;int phase,ticks;const char *name; } shots[]={
    {11,BURROWER,8,2.6f,FOE_LURK,0,"mound"},{11,BURROWER,8,2.4f,FOE_WARN,8,"claws"},{11,BURROWER,8,1.9f,FOE_OPEN,30,"burrower"},
    {12,SPITTER,18,2.6f,FOE_LURK,40,"spitter"},{12,SPITTER,18,2.6f,FOE_WARN,4,"spit-warning"},
    {13,BRUTE,18,2.6f,FOE_LURK,20,"brute"},{13,BRUTE,18,2.4f,FOE_WARN,6,"slam"},{13,BRUTE,18,2.2f,FOE_OPEN,30,"brute-open"}};
  for(int i=0;i<LEN(shots);i++) {
    Mob *m=stage(shots[i].slot,shots[i].breed,shots[i].y,shots[i].away);
    foe_phase(shots[i].slot,shots[i].phase,shots[i].ticks);
    if(i==4) s.wild.glob[0]=(Glob){add(self()->pos,v(.7f,1.3f,-1.8f)),v(0,0,.2f),40,13,0,0};
    self()->pitch=-.22f;m->a=PI-.3f;
    if(i<3) { self()->pitch=-.5f;s.fitted[0]=HEADLAMP; }
    openpage(PLAY);resume_combat();
    paint();grab(base,shots[i].name);
    Mob was=*m;paint();assert(!memcmp(&was,m,sizeof was));
  }
}
int main(int n,char **a) {
  assert(n==2 && !mkdir(a[1],0700));
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();
  burrowers();spitters();brutes();seasons();upkeep();copies(a[1]);gallery(a[1]);
  return 0;
}
