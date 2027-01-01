// Exercise the actual input latch, collision, recovery and damage paths.
// Use a private island for the format upgrade, then the practice arena
// for timing sweeps. No live saves, audio device or controller required.
#define LW_BEFORE_UNDERWAY true
#define main lumenwild_entry
#include "main.c"
#undef main

static void fit_and_reopen(void) {
  assert(!open_snapshot(basepath,1,0,1701,0,0,true));
  Player *p=self();
  const int item=LEN(gear)-1;
  assert(gear[item].flag==SUNBRACE);
  p->inv[COPPER]=2;
  command(p,FIT,item);
  assert(!wearing(p,item) && p->inv[COPPER]==2);
  p->inv[GLASS]=1;
  assert(savegame() && committedHeader.magic==LIGHT_MAGIC && !style_visible(DAYBREAK));
  Head old=committedHeader;
  openpage(PLAY);button(2);button(2);assert(page==GEAR);
  button(11);assert(cur==item);
  paint();grab(basepath,"craft");
  button(0);
  assert(wearing(p,item) && !p->inv[COPPER] && !p->inv[GLASS]);
  assert(style_visible(DAYBREAK) && !outfit_ready(DAYBREAK));
  p->inv[COPPER]=2;p->inv[GLASS]=1;
  button(0);
  assert(p->inv[COPPER]==2 && p->inv[GLASS]==1);
  assert(begin_autosave() && finish_write(true)==1 && committedHeader.magic==BRACE_MAGIC);
  char archive[700];
  snprintf(archive,sizeof archive,"%s.pre45-%08x",savefile,old.sum);
  State prior;
  assert(loadfile(archive,&prior)==1 && !has_brace(&prior) && prior.p[0].inv[GLASS]==1);
  assert(!memcmp(&old,packet,sizeof old));
  assert(openworld(basepath,1,0,0)==1 && wearing(self(),item) && !badmain);
  s.brace[0]=(Sunbrace){.worn=1,.catches=2,.perfect=1,.window=8,.cool=BRACE_WAIT-7};
  s.brace[2]=(Sunbrace){.worn=1,.catches=4,.perfect=3,.flash=13,.cool=13,.grade=2,.target=12};
  assert(valid(&s) && outfit_ready(DAYBREAK));
  command(self(),DRESS,DAYBREAK);
  assert(s.outfit[0]==DAYBREAK && savegame());
  assert(openworld(basepath,1,0,0)==1 && s.brace[0].window==8 && s.brace[2].flash==13);
  assert(outfit_ready(DAYBREAK) && s.outfit[0]==DAYBREAK);
  State copy=s;
  switch_owner(&copy,2);
  assert(copy.brace[0].perfect==3 && copy.brace[2].window==8 && copy.outfit[2]==DAYBREAK);
  int n=snapshot(0);
  assert(decode(packet+16,n-16,&copy,MAGIC) && !memcmp(&copy.brace,&s.brace,sizeof copy.brace));
  assert(!decode(packet+16,n-16,&copy,LIGHT_MAGIC));
  for(int j=0;j<12;j++) {
    Sunbrace bad=s.brace[0];
    switch(j) {
      case 0: bad.worn=0;break;
      case 1: bad.worn=2;break;
      case 2: bad.perfect=3;break;
      case 3: bad.cool=255;break;
      case 4: bad.window=BRACE_OPEN+1;break;
      case 5: bad.window=1;break;
      case 6: bad.flash=BRACE_SPARK+1;break;
      case 7: bad.flash=1;break;
      case 8: bad.grade=3;break;
      case 9: bad.target=M+1;break;
      case 10: bad.reserved=1;break;
      default: bad.catches=1;break;
    }
    n=snapshot(0);
    memcpy(packet+16+offsetof(State,brace),&bad,sizeof bad);
    assert(!decode(packet+16,n-16,&copy,MAGIC));
  }
  assert(loadfile(archive,&prior)==1 && !memcmp(&old,packet,sizeof old));
  closeworld();
  puts("PASS Sunbrace material check, Pack fitting, duplicate guard, v19 archive, v20 worker save, two owners, reopen, outfit and 12 bad updates");
}
static State arenaStart;
static Mob *place_wisp(int left,float yaw) {
  s=arenaStart;
  assert(training);
  Player *p=self();
  p->hp=7;p->food=6; // Isolate the catch from passive regeneration.
  p->yaw=yaw;p->pitch=-.58f;
  Mob *m=s.crit+FIRST_WISP;
  m->pos=add(p->pos,v(0,.12f,-1.02f));
  s.tick+=((54-wisp_beat(FIRST_WISP))+54-left)%54;
  assert(!blocked(p->pos) && !mob_blocked(m,m->pos) && visible_mob(m));
  assert((wisp_beat(FIRST_WISP)+left)%54==0);
  memset(in,0,sizeof in);for(int i=0;i<N;i++) in[i].slot=-1;
  next=(Cmd){.slot=-1};
  return m;
}
static void timing_sweep(void) {
  front();begin_ring();arena.ticks=1;
  s.brace[0].worn=1;
  arenaStart=s;
  int count=0;
  for(int turn=-17;turn<=17;turn++) for(int left=1;left<=35;left++) {
    Mob *m=place_wisp(left,.11f*turn);
    Player *p=self();
    Sunbrace *b=s.brace;
    button(1);assert(next.bits==(DOWN|BRACE_TAP));
    // Simulate a complete press and release between two host ticks.
    merge(in,next);merge(in,(Cmd){.slot=-1});
    assert(in[0].bits==BRACE_TAP);
    memset(s.impact,0,sizeof s.impact);
    for(int i=0;i<left;i++) {
      step();
      assert(!(in[0].bits&BRACE_TAP) && valid_brace(b));
    }
    bool caught=abs(turn)<=9 && left<=BRACE_OPEN;
    bool perfect=caught && left<=BRACE_GOLD;
    assert(b->catches==caught && b->perfect==perfect);
    assert(p->hp==(perfect ? 8 : caught ? 7 : 5));
    assert(m->hp==(perfect ? 0 : caught ? 2 : 3));
    assert(s.impact[0].cause==(caught ? UNHURT : WISP));
    assert(b->grade==caught+perfect);
    count++;
  }
  place_wisp(3,0);self()->food=10;self()->hp=9;in[0].bits=BRACE_TAP;
  for(int k=0;k<3;k++) step();
  assert(self()->hp==10 && s.brace[0].perfect==1); // Regen and the bonus share a cap.
  printf("PASS %d live strikes, 35 lead times, 35 angles, one edge, exact guard and perfect windows, damage, healing and knockback\n",count);
}
static void boundaries(void) {
  Mob *m=place_wisp(3,0);
  Player *p=self();
  Sunbrace *b=s.brace;
  assert(wisp_threat(p,true)==FIRST_WISP);
  s.p[1]=*p;s.p[1].pos.z-=1;s.p[1].pos.x+=.8f;
  assert(wisp_threat(p,true)==-1 && wisp_threat(s.p+1,true)==FIRST_WISP);
  s.p[1].active=0;
  put(RING_X+1,RING_Y,RING_Z,LAMP);
  assert(wisp_threat(p,true)==-1);
  in[0].bits=BRACE_TAP;
  for(int i=0;i<3;i++) step();
  assert(!b->cool && !b->catches && p->hp==7 && m->hp==3);
  put(RING_X+1,RING_Y,RING_Z,AIR);
  m=place_wisp(4,0);m->pos.z-=1;
  put(RING_X,RING_Y,RING_Z-1,GLASS);
  assert(wisp_threat(p,true)==-1 && !can_reach(m,p));
  put(RING_X,RING_Y,RING_Z-1,AIR);
  assert(wisp_threat(p,true)==FIRST_WISP);
  // A resident just fits between this explorer and a charging wisp.
  // Both the warning and the actual contact must respect that body.
  m->pos.z=p->pos.z-1.255f;
  s.crit[0]=(Mob){.kind=TRADER,.hp=3,.pos=add(p->pos,v(0,0,-.608f))};
  assert(!blocked(p->pos) && !mob_blocked(m,m->pos));
  assert(wisp_threat(p,true)==-1 && !wisp_lane(FIRST_WISP,p));
  s.tick+=4;haunt(m,FIRST_WISP,p,dist(m->pos,p->pos));assert(p->hp==7);
  m=place_wisp(4,0);
  p->fly=1;brace_tick(p,BRACE_TAP);assert(!b->window);
  p->fly=0;s.anglers[0].timer=17;brace_tick(p,BRACE_TAP);assert(!b->window);
  s.anglers[0].timer=0;
  put(RING_X,RING_Y,RING_Z,SEA);brace_tick(p,BRACE_TAP);assert(!b->window);
  put(RING_X,RING_Y,RING_Z,AIR);
  m=place_wisp(17,0);
  in[0].bits=BRACE_TAP|DOWN;
  for(int i=0;i<47;i++) {
    step();
    if(i==BRACE_OPEN) assert(unfolding(*b)>.99f);
    if(i==BRACE_OPEN+3) assert(unfolding(*b)>.45f && unfolding(*b)<.55f);
    if(i>=BRACE_OPEN+6) assert(!unfolding(*b));
  }
  assert(!b->cool && !b->window && !b->catches && !b->perfect && p->hp==5 && in[0].bits==DOWN);
  m=place_wisp(3,0);
  s.journey.charm[0]=(Charm){.equipped=TIDE_WARD,.known=4};
  key(SDL_SCANCODE_LCTRL);in[0]=next;
  int sounds=returnCues;
  for(int i=0;i<3;i++) { step(); combat_feedback(true); }
  assert(b->perfect==1 && !s.journey.charm[0].guard && s.p[0].inv[STAR]==2);
  for(int j=0;j<5;j++) combat_feedback(true);
  assert(returnCues==sounds+1);
  m=place_wisp(4,PI);
  s.journey.charm[0]=(Charm){.equipped=TIDE_WARD,.known=4};
  in[0].bits=BRACE_TAP;
  for(int i=0;i<4;i++) step();
  assert(!b->perfect && s.journey.charm[0].guard && p->hp==7);
  // If a recovery ends on the attacking beat, the warning has to
  // arrive *before* it. The arm may rise while that protection fades.
  place_wisp(6,0);p->hurt=7;assert(wisp_threat(p,true)==-1);
  p->hurt=6;assert(wisp_threat(p,true)==FIRST_WISP);
  in[0].bits=BRACE_TAP;
  for(int i=0;i<6;i++) step();
  assert(s.brace[0].perfect && p->hp==8);
  // The second wisp flashes sooner but is out of reach. Keep focus on
  // the one that can connect at the end of its windup.
  place_wisp(8,0);
  s.crit[5]=(Mob){.kind=2,.hp=3,.pos=add(p->pos,v(2.3f,.12f,0))};
  assert(wisp_flare(5) && wisp_beat(5)>wisp_beat(FIRST_WISP));
  assert(wisp_threat(p,true)==FIRST_WISP);
  puts("PASS warning across last hurt tick, catch on recovery, incoming contact before distant flash");
  puts("PASS real prey only, lamp, resident and glass cover, no flight, fishing or dive conflict, held B, Ctrl, chimes, single loot and Tide Ward priority");
}
static void held_buttons(void) {
  bool held[2]={0},blocked[2]={0};
  for(int i=0;i<=32767;i++) {
    float q=i/32768.f;
    held[0]=blocked[0]=false;
    assert(!gated_trigger(held,blocked,q,true) && !held[0]);
    assert(blocked[0]==(q>=.24f));
    assert(!gated_trigger(held,blocked,q,false));
    if(q>=.24f) {
      assert(!gated_trigger(held,blocked,.93f,false) && !held[0]);
      assert(!gated_trigger(held,blocked,.241f,false));
    }
    assert(gated_trigger(held+1,blocked+1,.8f,false));
    assert(!gated_trigger(held+1,blocked+1,.18f,false));
    assert(!gated_trigger(held,blocked,.239f,false) && !blocked[0]);
    assert(gated_trigger(held,blocked,.45f,false) && held[0]);
    assert(!gated_trigger(held,blocked,1,false) && held[0]);
  }
  puts("PASS 32768 resting values on a page change, independent second trigger, rearm and one edge");
}
static void drill_round(int speed,int reaction,bool aid,int wait) {
  start_practice(true);button(0);
  Player *p=self();
  int before=0;
  for(int t=0;t<900 && !ring_over();t++) {
    int i=arena.cleared;
    if(i && s.brace[0].flash==BRACE_SPARK) before=t;
    if(aid && t-before==reaction) button(0);
    float goal=gate_heading(i);
    int j=FIRST_WISP+i;
    if(!arena.delay) {
      V d=add(s.crit[j].pos,mul(p->pos,-1));
      goal=atan2f(d.x,-d.z);
      if(54-wisp_beat(j)==wait && wisp_threat(p,true)==j) button(1);
    }
    Cmd c=next;next=(Cmd){.slot=-1};
    float yaw=remainderf(goal-p->yaw,2*PI);
    float rate=.015f*speed*.8f;
    if(!aid && t-before>=reaction) c.yaw=limit(.4f*yaw,-rate,rate);
    c.bits|=DIG|USE|DOWN;c.dx=.75f;c.dz=-.55f;
    assert(practice_input(&c) && !c.dx && !c.dz && !(c.bits&~BRACE_TAP));
    in[0]=c;
    step();ring_progress();
    assert(!p->mine && !p->cool && !blocked(p->pos));
  }
  if(arena.cleared!=6 || arena.mistakes)
    fprintf(stderr,"Look %d reaction %d aid %d caught %d missed %d\n",speed,reaction,aid,arena.cleared,arena.mistakes);
  assert(ring_over() && arena.cleared==6 && !arena.mistakes && !down(0));
  assert(s.brace[0].perfect==(wait<=BRACE_GOLD ? 6 : 0));
}
static void guard_records(void) {
  for(int speed=1;speed<=10;speed++) {
    drill_round(speed,11,speed<=2,10);
    drill_round(speed,16,speed<=2,5);
  }
  TrialBook check;
  assert(read_trials(&check) && check.perfect==6 && !check.misses && check.ticks==507);
  assert(!better_bout((TrialBook){.perfect=6,.ticks=500,.misses=1},check));
  assert(!better_bout((TrialBook){.perfect=5,.ticks=490},check));
  assert(better_bout((TrialBook){.perfect=6,.ticks=506},check));
  start_practice(true);button(0);button(0);assert(arena.turning);
  Cmd c={.slot=-1,.yaw=.015f};
  assert(practice_input(&c) && !arena.turning && c.yaw==.015f);
  for(int i=0;i<600 && !ring_over();i++) { step();ring_progress(); }
  assert(down(0) && ring_over() && !arena.cleared && arena.mistakes==5);
  button(0);assert(mirror_trial() && !arena.ready && !down(0) && !arena.ticks);
  button(2);assert(!mirror_trial() && !arena.ready && !s.brace[0].worn);
  for(int i=0;i<FOCUS_COUNT;i++) {
    ringLoadout=i;
    begin_ring();
    arena.ticks=513+2*i;
    finish_ring_record();
    assert(arena.newBest && bestRing==arena.ticks && !arena.recordError);
  }
  assert(read_trials(&check) && check.perfect==6 && check.ticks==507);
  for(int i=0;i<FOCUS_COUNT;i++) assert(check.best[i]==(D)(513+2*i));
  char path[680];snprintf(path,sizeof path,"%s/ring-records.lock",basepath);
  int lock=open(path,O_RDWR);assert(lock>=0 && !flock(lock,LOCK_EX|LOCK_NB));
  begin_ring();arena.ticks=402;finish_ring_record();
  assert(arena.recordError && bestRing==402 && read_trials(&check) && check.best[ringLoadout]>402);
  close(lock);begin_ring();assert(arena.recordError && bestRing==402);
  arena.ticks=455;finish_ring_record();
  assert(!arena.recordError && read_trials(&check) && check.best[ringLoadout]==402);
  TrialBook damaged=check;damaged.sum++;
  assert(profile_write("ring-records",&damaged,sizeof damaged));
  assert(!read_trials(&damaged));begin_ring();assert(arena.recordError && !bestRing);
  arena.ticks=400;finish_ring_record();assert(arena.recordError && !read_trials(&damaged));
  assert(profile_write("ring-records",&check,sizeof check));
  begin_ring();arena.ticks=420;finish_ring_record();assert(!arena.recordError && bestRing==400);
  assert(read_trials(&check) && check.perfect==6 && check.best[ringLoadout]==400);
  puts("PASS 20 Sunbrace runs, all look speeds, delayed turning, manual override, defeat, retry, four ring records, lock, retry and damaged records");
}
static void first_night(D seed,int file) {
  front();slot=file;
  assert(!open_snapshot(basepath,file,0,seed,0,0,true));
  openpage(PLAY);
  Player *p=self();
  walk_to(65.5f,66.5f);walk_to(65.5f,63.5f);
  deliver(10,BUSH);
  assert(p->inv[SAND]==3 && !p->inv[GLASS]);
  walk_to(65.5f,65.5f);
  approach_cave();
  walk_to(68.5f,50.5f);walk_to(68.5f,43.5f);
  await_ground();
  walk_to(66.5f,43.5f);
  assert(at(65,6,44)==ROCK);
  harvest(65,6,44,.5f);
  walk_to(58.5f,43.5f);
  walk_to(58.5f,44.8f);
  for(int x=57;x<=58;x++) harvest(x,7,46,.5f);
  assert(p->inv[COPPER]==2 && p->inv[ROCK]==1);
  make_recipe(5);
  assert(p->inv[GLASS]==6 && !p->inv[ROCK]);
  button(2);button(2);button(11);button(0);button(1);
  assert(page==PLAY && !p->inv[COPPER] && p->inv[GLASS]==5 && s.brace[0].worn);
  walk_to(58.5f,43.5f);
  walk_to(68.5f,43.5f);
  walk_to(68.5f,53.5f);
  walk_to(68.5f,64.5f);
  walk_to(74.5f,64.5f);
  await_ground();
  assert(!nearby(p,LAMP) && sun()>=.36f && s.tick<4000);
  D arrival=s.tick;
  assert(savegame() && openworld(basepath,file,0,0)==1 && s.brace[0].worn);
  Sunbrace *b=s.brace;
  while(s.tick<DAY && !down(0) && b->catches<SUN_GOAL) {
    int target=wisp_threat(p,true);
    int near=target>=0 ? target : wisp_threat(p,false);
    Cmd c={.slot=-1};
    if(near>=0) {
      Mob *m=s.crit+near;
      V d=add(m->pos,mul(p->pos,-1));
      c.yaw=limit(remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI),-.095f,.095f);
      c.pit=limit(-.49f-p->pitch,-.05f,.05f);
      if(target>=0 && wisp_beat(target)>=48 && face_wisp(p,m) && dist(m->pos,p->pos)<1.29f && !b->cool)
        c.bits=BRACE_TAP|DOWN;
    }
    if(p->hp<=4 && p->inv[BUSH] && !c.bits) c.bits=ACT;
    act_tick(c);
  }
  printf("Seed %u at road by tick %u, catches %d, gold %d, hp %d, stars %d at tick %u\n",
        s.seed,arrival,b->catches,b->perfect,p->hp,p->inv[STAR],s.tick);
  assert(!down(0) && b->catches==SUN_GOAL && outfit_ready(DAYBREAK));
  button(2);button(2);button(3);assert(page==STYLE);
  choose_row(style_row(DAYBREAK));
  assert(s.outfit[0]==DAYBREAK);
  assert(savegame() && openworld(basepath,file,0,0)==1 && s.outfit[0]==DAYBREAK && b->catches==SUN_GOAL);
  closeworld();
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<sizeof basepath && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();front();
  fit_and_reopen();timing_sweep();boundaries();held_buttons();guard_records();
  if(getenv("LW_BRACE_STRESS")) {
    for(int i=0;i<24;i++) first_night(1701+i,6+i);
    first_night(1750,31);
  } else {
    first_night(1701,6);first_night(1705,7);first_night(1750,8);
  }
  puts("PASS Pip for sand, west mine, glass, fitting, return, reload, six first-night catches, equip Daybreak and reopen");
  return 0;
}
