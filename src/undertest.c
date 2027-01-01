// The Underway: sealed rooms, each trap, the Delver, gear, the shortcut,
// saving, opt-in copies, and a full descent played through the controls.
#define main game_main
#include "main.c"
#undef main
static void idle(void) { memset(in,0,sizeof in);for(int i=0;i<N;i++) in[i].slot=-1; }
static void tick(void) { self()->food=6;step();assert(valid(&s) && valid_under_blocks(&s,world)); }
static void quiet(void) { for(int i=0;i<M;i++) if(s.crit[i].kind==2) { s.crit[i].hp=0;s.crit[i].wait=30000; } }
static Player *site(D seed,int m,float x,float y,float z) {
  raise_world(seed,m,true,0);idle();quiet();s.tick=2300;
  Player *p=self();
  p->pos=v(x,y+.001f,z);p->hurt=0;p->vy=0;
  return p;
}
static U reached[HOME_SIDE*HOME_SIDE*H];
// Walk, and jump straight gaps of one tile.
static void flood(int x,int y,int z) {
  static D queue[HOME_SIDE*HOME_SIDE*8];
  int head=0,tail=0;
  memset(reached,0,sizeof reached);
  assert(can_stand(x,y,z));
  queue[tail++]=paw_id(x,y,z);reached[idx(x,y,z)]=1;
  static const int step[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
  while(head<tail) {
    D q=queue[head++];
    int u=q&255,w=q>>8&255,h=q>>16;
    for(int i=0;i<4;i++) {
      int a=step[i][0],b=step[i][1];
      D list[2]={walk_neighbor(q,a,b)};
      if(inside(u+2*a,h,w+2*b) && can_stand(u+2*a,h,w+2*b) && walk_open(at(u,h+2,w)) && walk_open(at(u+a,h+1,w+b)) &&
         walk_open(at(u+a,h+2,w+b)) && walk_open(at(u+2*a,h+2,w+2*b))) list[1]=paw_id(u+2*a,h,w+2*b);
      for(int j=0;j<2;j++) if(list[j]) {
        int k=idx(list[j]&255,list[j]>>16,list[j]>>8&255);
        if(!reached[k]) { reached[k]=1;assert(tail<LEN(queue));queue[tail++]=list[j]; }
      }
    }
  }
}
static int found(int room) {
  const UnderRoom *r=underRooms+room;
  int n=0;
  for(int z=r->z0;z<=r->z1;z++) for(int x=r->x0;x<=r->x1;x++) n+=reached[idx(x,r->level,z)];
  return n;
}
static void geography(void) {
  for(int i=0;i<36;i++) {
    int land=(int[]){0,0,EMBERFALL,MIREFEN}[i%4];
    raise_world(1700+i*17,i%3 ? 0 : 1,true,land);
    assert(s.under.built && valid(&s) && valid_under_blocks(&s,world));
    flood(64,18,67);
    if(i==0) for(int r=0;r<UNDER_ROOMS;r++) printf("%s %d  ",underRooms[r].name,found(r));
    assert(found(GATEHOUSE)>20 && found(DART_HALL)>20 && found(BROKEN_FLOOR)>12 && found(CRUSHERS)>20 && found(BRAZIER_ROOM)>20 && found(DEEP_HALL)>100);
    // The vault and the shortcut stay shut until they are earned.
    assert(!found(DEEP_VAULT) && !reached[idx(95,7,43)]==!reached[idx(97,3,51)]);
    for(int y=1;y<12;y++) for(int z=UNDER_Z0;z<=UNDER_Z1;z++) for(int x=UNDER_X0;x<=UNDER_X1;x++)
      if(in_under(x,y,z)) assert(dig_limit(self(),idx(x,y,z)) && reserved_site(x,y,z));
    // Brick up the door. Nothing outside the plan may be reachable from within.
    for(int y=7;y<10;y++) for(int z=43;z<45;z++) put(83,y,z,ROCK);
    flood(88,7,43);
    for(int k=0;k<SZ;k++) if(reached[k]) assert(in_under(k%W,k/(W*W),k/W%W));
  }
  puts("PASS 36 islands: every room reachable from camp, sealed from caves and sea, gates shut, no digging or building");
}
static void darts(void) {
  for(int b=0;b<BANDS;b++) {
    Player *p=site(1701,0,89,6,dart_z(b,1));
    int warn=-1,hit=-1;
    for(int n=0;n<2*DART_BEAT && hit<0;n++) { tick();if(dart_clock(b)==0 && warn<0) warn=n;if(p->hp<10) hit=n; }
    assert(hit>=0 && p->hp==8 && s.impact[0].cause==TRAP);
    // Standing in a safe row is safe for as long as you like.
    p=site(1701,0,89,6,53.5f+4*b);
    for(int n=0;n<4*DART_BEAT;n++) { tick();assert(p->hp==10); }
  }
  Player *p=site(1701,1,89,6,dart_z(1,1));
  for(int n=0;n<200;n++) tick();
  assert(p->hp==10);
  puts("PASS three dart volleys, two damage, safe rows, harmless in a peaceful world");
}
static void pads(void) {
  Player *p=site(1701,0,padAt[3].x+1,5,padAt[3].z+1);
  for(int n=0;n<PAD_DROP+6;n++) tick();
  assert(at(padAt[3].x,PAD_Y,padAt[3].z)==AIR && p->pos.y<4.9f);
  for(int n=0;n<60;n++) tick();
  assert(p->pos.y<2.1f && p->hp==8 && !under_dig(idx(p->pos.x,20,p->pos.z)));
  // Walk out by the steps without a jump, and the plank has come back.
  flood(fl(p->pos.x),2,fl(p->pos.z));
  assert(reached[idx(88,5,67)] && reached[idx(92,3,70)]);
  p->pos=v(88,5.001f,67.5f);
  for(int n=0;n<PAD_BACK;n++) tick();
  for(int i=0;i<PADS;i++) assert(!s.under.fall[i] && at(padAt[i].x+1,PAD_Y,padAt[i].z+1)==BOARD);
  // A plank never closes over someone beneath it.
  s.under.fall[3]=PAD_BACK;for(int c=0;c<4;c++) put(padAt[3].x+c%2,PAD_Y,padAt[3].z+c/2,AIR);
  p->pos=v(padAt[3].x+1,3.2f,padAt[3].z+1);p->vy=0;step();
  assert(s.under.fall[3]==PAD_BACK);
  puts("PASS falling planks, one sting, steps out of the pit, planks return and never trap anyone");
}
static void bars(void) {
  for(int i=0;i<BARS;i++) for(int off=0;off<BAR_BEAT;off+=3) {
    Player *p=site(1701,0,100.5f,4,bar_z(i)+1);
    s.tick+=off;
    int began=bar_clock(i);
    int hp=10;
    for(int n=0;n<BAR_BEAT+9;n++) {
      tick();
      assert(!blocked(p->pos));
      if(p->hp<hp) { assert(hp-p->hp==4);hp=p->hp; }
      // Never left inside the stone.
      assert(p->pos.z<=bar_z(i)-person.radius || p->pos.z>=bar_z(i)+2+person.radius || p->pos.y+person.high<=4+bar_gap(i,0)+.01f);
    }
    assert(hp==6 || began>BAR_DROP-2);
  }
  puts("PASS three crushers from every moment of the cycle: four damage once, pushed clear, never stuck");
}
// --- A player who only has the controls
static float heading(V from,float x,float z) { return atan2f(x-from.x,from.z-z); }
static bool go(float x,float z,int limitTicks,bool jump) {
  Player *p=self();
  for(int n=0;n<limitTicks;n++) {
    if(hypotf(p->pos.x-x,p->pos.z-z)<.22f) { idle();return true; }
    idle();
    p->yaw=heading(p->pos,x,z);
    in[0].dz=1;
    if(jump && p->ground) in[0].bits=JUMP;
    tick();
    if(!p->hp) return false;
  }
  idle();
  return false;
}
static void hold(int n) { idle();while(n--) tick(); }
static void descend(void) {
  Player *p=self();
  assert(go(86,43.9f,300,false) && go(88.9f,46.5f,200,false) && go(88.9f,53.5f,200,false));
  // Wait in each safe row for its volley to pass, then cross.
  for(int b=0;b<BANDS;b++) {
    while(dart_clock(b)!=DART_WARN+DART_FLY+1) hold(1);
    assert(go(88.9f,b==2 ? 66 : 57.5f+4*b,60,false));
  }
  assert(p->hp==10 && go(88.9f,68.4f,100,false));
  // Hop from plank to plank.
  static const int path[]={0,2,3,4,6};
  assert(under_room(p->pos)==BROKEN_FLOOR);
  for(int i=0;i<LEN(path);i++) {
    int k=path[i]==2 ? 1 : path[i];
    assert(go(padAt[k].x+1,padAt[k].z+1,60,true));
    while(!p->ground) hold(1);
    assert(p->pos.y>4.9f);
  }
  assert(go(88.5f,79.5f,80,true) && go(95,79,200,false) && go(100.5f,77.5f,200,false));
  for(int i=BARS-1;i>=0;i--) {
    while(bar_clock(i)!=(BAR_DROP+4+BAR_HOLD+15)%BAR_BEAT) hold(1);
    assert(go(100.5f,i ? bar_z(i)-1 : 63.5f,60,false));
  }
  assert(p->hp==10 && go(100.9f,60,100,false) && go(101.5f,54,100,false));
  p->yaw=0;p->pitch=-.15f;
  Hit h=aim(p);
  assert(h.k>=0 && world[h.k]==WICK);
  in[0].bits=USE;tick();idle();
  assert(s.under.opened==WAY_OPEN && world[h.k]==WICK_LIT && at(93,8,43)==AIR);
}
static int fight(void) {
  Player *p=self();
  Under *u=&s.under;
  assert(go(103,56.9f,100,false) && go(109.6f,56.9f,200,false));
  int n=0;
  for(;n<30*240;n++) {
    if(!u->hp && n>5) break;
    idle();
    float away=hypotf(p->pos.x-u->pos.x,p->pos.z-u->pos.z);
    float face=heading(p->pos,u->pos.x,u->pos.z);
    if(u->phase==OPENS) {
      p->yaw=face;p->pitch=-.1f;
      if(away>2.2f) in[0].dz=1;
      in[0].bits=DIG;
    } else if(u->phase==RUSHES || (u->phase==WINDS && delver_move()==DO_RUSH && u->timer<11)) {
      // Step off the line of the rush.
      float side=sinf(u->a)*(p->pos.z-u->pos.z)+cosf(u->a)*(p->pos.x-u->pos.x);
      p->yaw=u->a+(side>0 ? PI/2 : -PI/2);
      in[0].dz=1;in[0].bits=SPRINT;
    } else if(u->phase==QUAKES) {
      float ring=quake_size(0);
      if(away-ring<1.7f && away-ring>0 && p->ground) in[0].bits=JUMP;
    } else if(u->phase==WINDS && delver_move()==DO_ROCKS) {
      V to=p->pos;
      float best=-1;
      for(int a=0;a<16;a++) {
        V q=add(p->pos,v(1.7f*cosf(a*PI/8),0,1.7f*sinf(a*PI/8)));
        float gap=9;
        for(int i=0;i<ROCKS;i++) gap=fminf(gap,hypotf(q.x-rock_spot(i).x,q.z-rock_spot(i).z));
        if(!blocked(q) && gap>best) { best=gap;to=q; }
      }
      float here=9;
      for(int i=0;i<ROCKS;i++) here=fminf(here,hypotf(p->pos.x-rock_spot(i).x,p->pos.z-rock_spot(i).z));
      if(here<1.5f) { p->yaw=heading(p->pos,to.x,to.z);in[0].dz=1; }
    } else if(away<4.2f) { p->yaw=heading(p->pos,115,62.5f)+(away<2 ? .9f : 0);in[0].dz=away<3.5f; }
    tick();
    if(!p->hp) return -1;
  }
  return n;
}
static void adventure(void) {
  int lost=0;
  for(D seed=1701;seed<1709;seed++) {
    Player *p=site(seed,0,80.5f,7,43.9f);
    descend();
    p->inv[BUSH]=0;
    int n=fight();
    printf("seed %u: descent clean, fight %d ticks, HP %d\n",seed,n,p->hp);
    if(n<0) { lost++;continue; }
    assert(s.under.wins[0]==1 && s.under.opened==3 && s.under.best && s.under.rest==(D)s.days+1 && at(114,3,50)==AIR);
    // It stays down until tomorrow.
    for(int i=0;i<200;i++) { hold(1);assert(!s.under.hp); }
    assert(go(114.9f,54,300,false) && go(114.9f,46,200,false) && go(112.5f,44.6f,200,false));
    p->yaw=0;p->pitch=-.55f;
    Hit h=aim(p);
    assert(plinth_at(h.k)==0);
    in[0].bits=USE;tick();idle();
    assert(s.under.gear[0]==FAULT_PICK);
    assert(go(115.5f,44.8f,200,false));p->yaw=0;p->pitch=-.55f;
    assert(plinth_at(aim(p).k)==1);in[0].bits=USE;tick();idle();
    assert(s.under.gear[0]==FAULT_PICK && strstr(p->note,"BEAT THE DELVER"));
    // Home by the shortcut, without meeting another trap.
    assert(go(114.9f,47,100,false) && go(114.9f,54,200,false) && go(108.6f,56.9f,200,false) && go(103,56.9f,200,false) &&
           go(97.9f,53,200,false) && go(97.9f,43.9f,300,false) && go(86,43.9f,300,false) && p->hp>0);
  }
  assert(lost<=2);
  puts("PASS full descents by controller input: no damage from traps, Delver beaten, gear chosen, shortcut home");
}
static void delver(void) {
  // Standing still is punished by each of the three attacks.
  for(int want=0;want<3;want++) {
    Player *p=site(1701,0,112,2,62.5f);
    Under *u=&s.under;
    tick();assert(u->hp==78 && u->phase==STALKS);
    u->round=want;if(want==2) u->hp=30;
    int warn=0;
    for(int n=0;n<400 && p->hp==10;n++) { tick();warn+=u->phase==WINDS; }
    assert(p->hp==(want ? 8 : 7) && warn>=29);
  }
  // Armor turns blows until the core opens.
  Player *p=site(1701,0,112,2,62.5f);
  Under *u=&s.under;
  tick();p->pos=v(115,2.001f,64.6f);p->yaw=0;p->pitch=-.1f;
  assert(delver_aim(p));in[0].bits=DIG;tick();assert(u->hp==78 && u->clang);
  delver_phase(OPENS,60);p->cool=0;tick();assert(u->hp==75 && u->flash);idle();
  // A jammed drill stays open twice as long.
  p=site(1701,0,120.5f,2,55.5f);tick();
  u->pos=v(115,2,55.5f);u->a=PI/2;u->round=0;delver_phase(RUSHES,60);p->pos=v(109,2.001f,72);
  while(u->phase==RUSHES) tick();
  assert(u->phase==OPENS && u->timer==110 && !delver_blocked(u->pos));
  // Everyone leaves, and it recovers.
  p->pos=v(88,7.001f,43.5f);for(int n=0;n<80;n++) tick();
  assert(!u->hp && !u->phase);
  // Two explorers face more health and both are credited.
  p=site(1701,0,112,2,60.5f);
  s.p[1]=*p;s.p[1].pos=v(112,2.001f,65);s.p[1].active=1;tick();
  assert(u->hp==104);
  // A third arrives in the middle, then leaves again.
  u->hp=50;s.p[2]=*p;s.p[2].pos=v(118,2.001f,70);s.p[2].active=1;tick();assert(u->full==130 && u->hp==76);
  s.p[2].active=0;tick();assert(u->full==130 && u->hp==76);
  delver_phase(OPENS,60);u->hp=1;u->pos=v(112,2,58);p->yaw=0;p->cool=0;in[0].bits=DIG;
  tick();idle();assert(u->wins[0]==1 && u->wins[1]==1 && u->opened==VAULT_OPEN && !u->hp);
  // It wakes again the next day. A fourth win pays in ore.
  s.days++;tick();assert(u->hp);
  u->wins[0]=3;delver_phase(OPENS,60);u->hp=1;u->pos=v(112,2,58);p->cool=0;int ore=p->inv[STAR];in[0].bits=DIG;tick();idle();
  assert(u->wins[0]==4 && p->inv[STAR]==ore+5);
  // Gear cannot outnumber victories.
  State t=s;t.under.wins[2]=1;t.under.gear[2]=3;assert(!valid(&t));
  t=s;t.under.opened=4;assert(!valid(&t));t=s;t.under.spare[0]=1;assert(!valid(&t));t=s;t.under.pos.x=3;t.under.hp=t.under.full=50;t.under.phase=1;assert(!valid(&t));
  t=s;t.under.built=0;assert(!valid(&t));
  puts("PASS three warned attacks, armor, open core, pillar jam, reset, two player fight, rematch and rejected records");
}
static void spoils_worn(void) {
  Player *p=site(1701,0,64.5f,18,70);
  s.under.wins[0]=3;s.under.gear[0]=7;
  p->inv[PICK]=1;
  // A wall of rock two high opens with one stroke at head height.
  for(int y=18;y<21;y++) for(int x=63;x<67;x++) put(x,y,67,ROCK);
  for(int y=18;y<21;y++) put(64,y,68,AIR);
  p->yaw=0;p->pitch=0;
  int had=p->inv[ROCK];
  for(int n=0;n<400 && at(64,19,67)==ROCK;n++) { idle();in[0].bits=DIG;tick(); }
  idle();
  assert(at(64,19,67)==AIR && at(64,18,67)==AIR && at(64,20,67)==ROCK && p->inv[ROCK]==had+2);
  // A hard landing strikes what stands beside it and does not hurt.
  Mob *m=s.crit+GUARDIAN-1;
  *m=(Mob){.pos=v(66,18.1f,70),.kind=2,.hp=3};
  s.wild.breed[GUARDIAN-1]=0;s.tick=7300;
  p->pos=v(64.5f,24,70);p->ground=0;p->vy=0;p->hurt=0;p->hp=10;
  for(int n=0;n<60 && !p->ground;n++) { m->pos=v(66,18.1f,70);m->wait=0;tick(); }
  assert(m->hp==1 && p->hp==10);
  // Wounds close twice as fast.
  int healed[2];
  for(int i=0;i<2;i++) {
    p=site(1701,0,64.5f,18,70);s.under.wins[0]=3;s.under.gear[0]=i ? HEARTSTONE : 0;p->hp=1;
    for(int n=0;n<540;n++) { idle();step();p->food=9;p->hurt=0; }
    healed[i]=p->hp-1;
  }
  assert(healed[0]==4 && healed[1]==8);
  puts("PASS fault pick, quake boots and heartstone");
}
static void keeping(const char *base) {
  strcpy(basepath,base);
  Player *p=site(1701,0,88.9f,5,70);
  (void)p;slot=1;
  strcpy(savefile,"");
  closeworld();
  newLand=0;newLayout=0;mode=0;seed=1701;slot=1;
  assert(!open_snapshot(basepath,1,0,1701,0,0,true) && s.under.built);
  idle();quiet();self()->pos=v(padAt[0].x+1,5.001f,padAt[0].z+1);
  for(int n=0;n<PAD_DROP+8;n++) tick();
  s.under.opened=WAY_OPEN;for(int y=7;y<10;y++) for(int z=43;z<45;z++) put(93,y,z,AIR);
  put(101,4,52,WICK_LIT);
  s.under.wins[0]=2;s.under.gear[0]=QUAKE_BOOTS;
  nc=0;dirty=true;
  D sum=digest(world,SZ);State was=s;
  assert(savegame() && committedHeader.magic==MAGIC);closeworld();
  assert(openworld(basepath,1,0,0)==1 && digest(world,SZ)==sum && !memcmp(&was.under,&s.under,sizeof s.under));
  for(int n=0;n<PAD_BACK+10;n++) { self()->pos=v(88,5.001f,67.5f);tick(); }
  // One altered stone makes the file unreadable rather than half working.
  put(90,8,39,at(90,8,39)==AIR ? ROCK : AIR);assert(!valid_under_blocks(&s,world));
  closeworld();
  // An island from before 5.8 keeps its ground until a copy asks for it.
  assert(!open_snapshot(basepath,2,0,1733,0,0,false));
  assert(!s.under.built && savegame() && committedHeader.magic<LAND_MAGIC);
  D old=digest(world,SZ);
  closeworld();
  slot=2;openpage(CREATE);slotinfo();openpage(COPY_SLOT);destination=3;copyDark=copyUnder=false;
  assert(under_choice());paint();grab(base,"copy-off");
  for(int n=0;n<4 && !copyUnder;n++) button(6);
  assert(copyUnder);paint();grab(base,"copy-on");
  button(0);
  assert(openworld(basepath,3,0,0)==1 && s.under.built && s.wild.rules && !s.raid.ready && committedHeader.magic==UNDER_MAGIC && valid_under_blocks(&s,world));
  flood(64,18,67);assert(found(DEEP_HALL)>100);
  closeworld();
  assert(openworld(basepath,2,0,0)==1 && !s.under.built && digest(world,SZ)==old);
  put(100,5,68,AIR);put(100,5,70,GLASS);dirty=true;nc=0;assert(savegame());closeworld();
  slotinfo();
  slot=2;openpage(CREATE);slotinfo();
  assert(strstr(copy_projects(basepath,2,4,occupied,preview_sum,0,false,ADD_UNDER),"GLASS AT X100 Y5 Z70") && empty_slot(basepath,4));
  puts("PASS v29 save and reopen mid-trap, damaged rooms refused, opt-in copy, original kept, edits never replaced");
}
static void gallery(const char *base) {
  static const struct { float x,y,z,yaw,pitch;int tick;const char *name; } shot[]={
    {86.5f,7,43.5f,1.57f,-.1f,2300,"gate"},{88.9f,6,52.6f,PI,-.05f,0,"darts"},{88.9f,5,67.6f,PI,-.35f,2300,"planks"},
    {100.8f,4,78.5f,0,0,0,"crushers"},{99.5f,3,58.5f,.3f,-.02f,2300,"lever"},{109.6f,2,56.9f,2.2f,0,2300,"asleep"},
    {115,2,69,0,.05f,2300,"rush"},{115,2,69,0,.02f,2300,"quake"},{115,2,70,0,.02f,2300,"rocks"},{115,2,66.2f,0,0,2300,"open"},{115.4f,2,47.6f,0,-.12f,2300,"vault"},{115,2,53,0,0,2300,"glass"}};
  for(int i=0;i<LEN(shot);i++) {
    Player *p=site(1701,0,shot[i].x,shot[i].y,shot[i].z);
    p->yaw=shot[i].yaw;p->pitch=shot[i].pitch;
    if(shot[i].tick) s.tick=shot[i].tick;
    if(i==1) while(dart_clock(1)!=DART_WARN+6) s.tick++;
    if(i==3) while(bar_clock(1)!=BAR_DROP-6) s.tick++;
    Under *u=&s.under;
    if(i>=6 && i<10) {
      u->full=54;u->hp=i==8 ? 22 : 40;u->pos=v(115,2,62.5f);u->mark=v(115,2,68);u->a=PI;u->round=i==6 ? 0 : i==7 ? 1 : 2;
      delver_phase(i==7 ? QUAKES : i==9 ? OPENS : WINDS,i==7 ? 18 : i==9 ? 40 : 16);
    }
    openpage(PLAY);tracking=0;paint();
    grab(base,shot[i].name);
  }
  openpage(MAP);selectedPlace=UNDER_PLACE;cur=0;paint();grab(base,"atlas");
}
int main(int n,char **a) {
  setvbuf(stdout,NULL,_IOLBF,0);
  assert(n==2 && !mkdir(a[1],0700));
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();
  geography();darts();pads();bars();delver();spoils_worn();keeping(a[1]);adventure();gallery(a[1]);
  return 0;
}
