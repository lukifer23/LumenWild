// Night raids: lighting a fire, waves, traps, broken blocks that always
// return, saving mid-raid, opt-in copies and a guest's packets.
#define main game_main
#include "main.c"
#undef main
static int fx,fy,fz;
static void idle(void) { memset(in,0,sizeof in);for(int i=0;i<N;i++) in[i].slot=-1; }
static void tick(void) { for(int i=0;i<N;i++) s.p[i].food=6;step();assert(valid(&s)); }
static U was[MAX_CELLS];
static void keep(void) { refresh_sky();memcpy(was,world,SZ); }
static int changed(void) { int n=0;for(int k=0;k<SZ;k++) n+=was[k]!=world[k] && hardness[was[k]]>0 && was[k]!=GRASS && was[k]!=DIRT;return n; }
static void plot(D seed,int m,int held) {
  raise_world(seed,m,true,0);idle();
  fx=44;fz=48;fy=19;
  for(int u=-22;u<=22;u++) for(int w=-22;w<=22;w++) {
    for(int y=fy;y<H;y++) put(fx+u,y,fz+w,AIR);
    for(int y=fy-4;y<fy;y++) put(fx+u,y,fz+w,y==fy-1 ? GRASS : DIRT);
  }
  put(fx,fy,fz,WATCHFIRE);s.raid.built=1;s.raid.held=held;
  refresh_sky();
  Player *p=self();
  p->pos=v(fx+.5f,fy+.001f,fz+2.5f);p->inv[BOARD]=99;
  s.tick=DUSK-40;
}
static void walls(int high,int block,bool gaps) {
  for(int u=-4;u<=4;u++) for(int w=-4;w<=4;w++) for(int y=0;y<high;y++)
    if(max(abs(u),abs(w))==4 && !(gaps && y<2 && (!u || !w))) put(fx+u,fy+y,fz+w,block);
}
static int fire(void) { return idx(fx,fy,fz); }
static void light(void) { assert(raid_use(self(),fire()) && s.raid.phase==RAID_SET && world[fire()]==WATCHFIRE_LIT); }
static void begin(void) { light();for(int n=0;n<80 && !raiding();n++) tick();assert(raiding()); }
// Nobody home: the crew waits out of reach of every creature.
static void away(void) { Player *p=self();p->pos=v(3.5f,44,3.5f);p->vy=0;p->hp=10; }
static void mend(void) { for(int n=0;n<1500 && s.raid.phase;n++) tick();assert(!s.raid.phase && !wrecks(&s)); }
static Mob *stand(int breed,float x,float y,float z) {
  for(int i=0;i<M;i++) if(s.crit[i].kind==2) { s.crit[i].hp=0;s.crit[i].wait=30;s.wild.breed[i]=s.wild.phase[i]=s.wild.timer[i]=0; }
  Mob *m=s.crit+12;
  s.wild.breed[12]=breed;m->hp=20;m->wait=0;m->pos=v(x,y+.001f,z);m->a=0;
  s.raid.chew[12]=s.raid.stale[12]=s.raid.dodge[12]=0;s.raid.near[12]=255;
  s.raid.lull=0;s.raid.wave=1;s.raid.left=0;s.raid.clock=0;
  return m;
}
static void lighting(void) {
  plot(1713,0,0);
  Player *p=self();
  p->inv[BOARD]=3;raid_use(p,fire());assert(!s.raid.phase && !strcmp(p->note,"NEED 4 PLANKS TO LIGHT IT"));
  p->inv[BOARD]=10;put(fx,fy+6,fz,GLASS);raid_use(p,fire());assert(!s.raid.phase && p->inv[BOARD]==10);put(fx,fy+6,fz,AIR);
  light();assert(p->inv[BOARD]==6 && s.raid.side && dig_limit(p,fire()));
  put(fx+2,fy,fz,WATCHFIRE);raid_use(p,idx(fx+2,fy,fz));assert(world[idx(fx+2,fy,fz)]==WATCHFIRE);
  raid_use(p,fire());assert(!s.raid.phase && p->inv[BOARD]==10 && world[fire()]==WATCHFIRE);
  // Lit in the morning, it waits. Nothing breaks and nothing comes early.
  s.tick=2300;light();
  for(int n=0;n<200;n++) tick();
  assert(s.raid.phase==RAID_SET && !wrecks(&s));
  // Lit after the first moments of night it waits for the next dusk.
  s.tick=DUSK+700;tick();assert(s.raid.phase==RAID_SET);
  s.tick=DUSK-1;tick();tick();assert(raiding() && s.raid.fire==50 && s.raid.lull);
  restBed=0;assert(!strcmp(rest_check(p),"SEE THE RAID THROUGH FIRST"));
  for(int m=1;m<3;m++) { plot(1713,m,0);raid_use(self(),fire());assert(!s.raid.phase && world[fire()]==WATCHFIRE); }
  // Until a fire is lit no creature can take a block, lit nights or not.
  plot(1713,0,0);walls(3,BOARD,false);keep();
  for(int n=0;n<5000;n++) { self()->hp=10;tick(); }
  assert(!changed() && !wrecks(&s) && !breakable(idx(fx+4,fy,fz)));
  puts("PASS lighting fee, open sky, one fire, put out, waits for dusk, peaceful worlds, ordinary nights break nothing");
}
static void breaking(void) {
  static const U stuff[]={BOARD,BLOCK,BRICK,GLASS,LOG,WOOL,DIRT,LAMP,TRELLIS,JADE};
  int slow=0;
  for(int i=0;i<LEN(stuff);i++) {
    plot(1713,0,0);walls(3,stuff[i],false);begin();away();keep();
    Mob *m=stand(BRUTE,fx+.5f,fy,fz+9.5f);
    int n=0;
    for(;n<2400 && !wrecks(&s);n++) { away();s.raid.fire=50;s.raid.clock=0;m->hp=20;tick(); }
    assert(wrecks(&s));
    if(stuff[i]==BRICK) slow=n;
    if(stuff[i]==WOOL) assert(n<slow);
    for(;n<4000 && s.raid.flash<9;n++) { away();s.raid.clock=0;m->hp=20;tick(); }
    assert(n<4000); // It reaches the fire through the hole.
    s.raid.fire=0;away();mend();
    assert(!changed() && world[fire()]==WATCHFIRE);
  }
  // Doors come down and go back up in one piece. Furniture stays.
  plot(1713,0,0);walls(3,BLOCK,false);
  put(fx,fy,fz+4,DOOR);put(fx,fy+1,fz+4,DOOR_TOP);
  put(fx+4,fy,fz,CHEST);put(fx-4,fy,fz,BED);put(fx-4,fy,fz+1,OVEN);put(fx+4,fy,fz+1,SHELF);put(fx+4,fy,fz+2,GRASS);put(fx+4,fy+1,fz+2,SPROUT);
  begin();keep();
  assert(!breakable(idx(fx+4,fy,fz)) && !breakable(idx(fx-4,fy,fz)) && !breakable(idx(fx-4,fy,fz+1)) && !breakable(idx(fx+4,fy,fz+1)) &&
         !breakable(idx(fx+4,fy,fz+2)) && !breakable(idx(fx,fy-1,fz)) && !breakable(idx(fx+20,fy-1,fz)) && !breakable(fire()));
  nc=0;assert(raid_break(idx(fx,fy+1,fz+4)) && wrecks(&s)==2 && at(fx,fy,fz+4)==AIR && at(fx,fy+1,fz+4)==AIR);
  // Patched with one plank. The plank is paid back to the vault.
  int vault=s.vault[BRICK];
  nc=0;assert(change(idx(fx,fy,fz+4),BRICK));
  nc=0;assert(raid_break(idx(fx,fy,fz+4)) && wrecks(&s)==2 && s.vault[BRICK]==vault+1);
  nc=0;assert(change(idx(fx,fy,fz+4),BRICK));
  s.raid.fire=0;away();mend();
  assert(!changed() && at(fx,fy,fz+4)==DOOR && at(fx,fy+1,fz+4)==DOOR_TOP && s.vault[BRICK]==vault+2);
  // Only a plain block fits a gap, so a garden can never be cut in half.
  plot(1713,0,0);walls(3,BOARD,false);begin();
  nc=0;assert(raid_break(idx(fx,fy,fz+4)));
  Plan patch={.n=1,.shape=SINGLE,.cells={idx(fx,fy,fz+4)},.blocks={BOARD}};
  assert(!gap_problem(&patch));patch.shape=ENTRY;patch.blocks[0]=DOOR;assert(gap_problem(&patch));
  // The list is full at sixty four. The rest of the base then holds.
  for(int y=0;y<12;y++) for(int u=-8;u<=8;u++) put(fx+u,fy+y,fz-6,BOARD);
  keep();was[idx(fx,fy,fz+4)]=BOARD;
  for(int y=0;y<12;y++) for(int u=-8;u<=8;u++) { nc=0;raid_break(idx(fx+u,fy+y,fz-6)); }
  assert(wrecks(&s)==WRECKS && valid(&s));
  s.raid.fire=0;away();mend();assert(!changed());
  puts("PASS ten materials broken and restored, doors whole, furniture and crops safe, patches repaid, sixty four block limit");
}
static void standing_in_gaps(void) {
  // A player, a grazer and a deep hole. All of it closes without trapping anyone.
  plot(1713,0,0);walls(3,BOARD,false);
  for(int y=1;y<4;y++) put(fx+6,fy-y,fz,BLOCK);
  begin();keep();
  for(int y=0;y<3;y++) { nc=0;assert(raid_break(idx(fx+4,fy+y,fz))); }
  for(int y=1;y<4;y++) { nc=0;assert(raid_break(idx(fx+6,fy-y,fz))); }
  Player *p=self();
  p->pos=v(fx+6.5f,fy-2.999f,fz+.5f);s.p[1].active=1;s.p[1].hp=10;s.p[1].pos=v(fx+4.5f,fy+.001f,fz+.5f);
  s.raid.fire=0;
  for(int n=0;n<1500 && s.raid.phase;n++) tick();
  assert(!s.raid.phase && !changed() && !blocked(p->pos) && !blocked(s.p[1].pos));
  puts("PASS mending waits, then lifts anyone still standing in the gap");
}
static void traps(void) {
  // Spikes, all four dart lanes and the crusher, on raiders and nobody else.
  for(int kind=0;kind<6;kind++) for(int breed=0;breed<=RAMMER;breed++) {
    plot(1713,0,0);begin();away();
    float x=fx+10.5f,z=fz+10.5f;
    int u=fx+10,w=fz+10;
    if(!kind) put(u,fy,w,SPIKES);
    else if(kind==5) { put(u,fy+3,w,CRUSHER); }
    else put(u-4*glowX[kind-1],fy,w-4*glowZ[kind-1],DART_N+kind-1);
    Mob *m=stand(breed,x,fy,z);
    bool shot=false;
    for(int n=0;n<2*CRUSH_BEAT && m->hp==20;n++) { away();m->pos=v(x,fy+.001f,z);s.wild.phase[12]=s.wild.timer[12]=0;tick(); }
    for(int j=0;j<SHOTS;j++) shot|=s.raid.shot[j].life>0;
    assert(m->hp==20-(!kind ? 2 : kind==5 ? 6 : 3) && shot);
  }
  // A wall across the lane stops the dart. Behind the post nothing happens.
  plot(1713,0,0);begin();put(fx+6,fy,fz+10,DART_E);put(fx+8,fy,fz+10,BOARD);
  Mob *m=stand(0,fx+10.5f,fy,fz+10.5f);
  for(int n=0;n<100;n++) { away();m->pos=v(fx+10.5f,fy+.001f,fz+10.5f);tick(); }
  assert(m->hp==20);
  for(int n=0;n<100;n++) { away();m->pos=v(fx+3.5f,fy+.001f,fz+10.5f);tick(); }
  assert(m->hp==20);
  // Explorers and animals can stand on and under all of it.
  put(fx+2,fy,fz+2,SPIKES);put(fx+2,fy+3,fz+2,CRUSHER);put(fx+2,fy,fz+5,DART_N);stand(0,fx+12.5f,fy,fz);s.crit[12].hp=0;
  Player *p=self();
  for(int n=0;n<300;n++) { p->pos=v(fx+2.5f,fy+.001f,fz+2.5f);s.raid.left=0;s.raid.wave=1;s.raid.lull=99;tick();assert(p->hp==10); }
  // Taken apart, a trap gives back what it cost.
  for(int i=SPIKES;i<=CRUSHER;i++) {
    plot(1713,0,0);
    memset(p->inv,0,sizeof p->inv);nc=0;put(fx+3,fy,fz,i);dismantle_trap(p,idx(fx+3,fy,fz));
    Blueprint b={0};component(&b,0,0,0,i);
    for(int j=1;j<ITEMS;j++) assert(p->inv[j]==b.cost[j]);
    assert(at(fx+3,fy,fz)==AIR);
  }
  puts("PASS spikes, four dart lanes and crusher on five kinds of raider, blocked lanes, harmless to the crew, full refund");
}
static void creatures(void) {
  // The rammer warns, runs in a line, breaks through and is then open.
  plot(1713,0,2);walls(3,BRICK,false);begin();away();keep();
  Mob *m=stand(RAMMER,fx+.5f,fy,fz+11.5f);
  int seen=0;
  for(int n=0;n<900 && !(seen&8);n++) { away();s.raid.clock=0;tick();seen|=1<<s.wild.phase[12];if(wrecks(&s)) seen|=16; }
  assert(seen==31 && wrecks(&s)<=3);
  int hp=m->hp;nc=0;Player *p=self();
  p->pos=add(m->pos,v(1.2f,0,0));s.wild.phase[12]=FOE_OPEN;land_blow(p,12,3,0,0);assert(m->hp==hp-3);
  // It misses anyone who steps aside late, and hurts anyone who does not.
  for(int dodge=0;dodge<2;dodge++) {
    plot(1713,0,2);begin();m=stand(RAMMER,fx+.5f,fy,fz+12.5f);
    Player *q=self();q->hp=10;q->hurt=0;q->pos=v(fx+.5f,fy+.001f,fz+6.5f);
    for(int n=0;n<300 && s.wild.phase[12]!=FOE_OPEN;n++) { if(dodge && s.wild.phase[12]==FOE_WARN && s.wild.timer[12]<7) q->pos.x=fx+3.5f;q->pos.y=fy+.001f;tick(); }
    assert(dodge ? q->hp==10 : q->hp<10);
  }
  // Lanterns do not turn raiders away. A watchful spitter reaches the fire.
  plot(1713,0,2);begin();put(fx+1,fy,fz+1,LAMP);m=stand(0,fx+.5f,fy,fz+3.9f);
  self()->pos=v(fx+.5f,fy+.001f,fz+2.5f);
  for(int n=0;n<200 && self()->hp==10;n++) tick();
  assert(self()->hp<10);
  plot(1713,0,2);begin();m=stand(SPITTER,fx+.5f,fy+1,fz+10.5f);
  for(int n=0;n<900 && s.raid.fire==50;n++) { away();s.raid.clock=0;tick(); }
  assert(s.raid.fire==48);
  // Feeding the fire costs a plank and never overfills it.
  Player *q=self();q->inv[BOARD]=5;raid_use(q,fire());assert(s.raid.fire==50 && q->inv[BOARD]==4);raid_use(q,fire());assert(q->inv[BOARD]==4);
  puts("PASS rammer warning, charge, breach, stun and sidestep, lanterns ignored, spit at the fire, feeding");
}
static void growth(void) {
  int last=0;
  for(int held=0;held<14;held++) {
    int total=0,kinds=0;
    for(int w=1;w<=raid_waves(held);w++) { int size=wave_size(held,w,1);total+=size;for(int n=0;n<size;n++) kinds|=1<<wave_breed(held,w,n,size); }
    assert(total>=last && raid_waves(held)<=RAID_WAVES && wave_size(held,raid_waves(held),4)<=20);
    assert(!(kinds&(1<<RAMMER))==(held<2) && !(kinds&(1<<BRUTE))==(held<1));
    last=total;
  }
  // Held raids count up, pay the whole crew and unlock in order.
  for(int held=0;held<11;held+=held<3 ? 1 : 2) {
    plot(1713,0,held);begin();s.p[1].active=1;s.p[1].hp=10;s.p[1].pos=self()->pos;
    int a=self()->inv[STAR],b=s.p[1].inv[STAR];
    assert(unlocked(CRUSH_GATE)==(held>0) && s.raid.full==(held>=HELD_EMBERS ? 75 : 50));
    clear_raiders();s.raid.wave=raid_waves(held);s.raid.left=s.raid.lull=0;
    tick();assert(s.raid.phase==RAID_MEND && s.raid.held==held+1);
    assert(self()->inv[STAR]==a+3+min(held+1,9) && s.p[1].inv[STAR]==b+3+min(held+1,9));
    mend();
  }
  // Dawn ends it as well, with the fire still burning. So does a dead fire.
  plot(1713,0,4);begin();s.raid.wave=1;s.raid.left=3;s.raid.lull=0;s.tick=DAY-5;
  for(int n=0;n<400 && raiding();n++) { away();s.raid.fire=50;tick(); }
  assert(s.raid.phase==RAID_MEND && s.raid.held==5);
  plot(1713,0,4);begin();s.raid.fire=0;tick();assert(s.raid.phase==RAID_MEND && s.raid.held==4);mend();
  // Wild spirits return to their own places afterwards.
  for(int n=0;n<3000;n++) { away();tick(); }
  int up=0;for(int i=0;i<M;i++) up+=s.crit[i].kind==2 && s.crit[i].hp>0;
  assert(up>6);
  puts("PASS fourteen raids each at least as large, kinds in order, crew rewards, unlocks, dawn and a lost fire");
}
// A whole raid against a modest base with nobody home, then with a player.
static void whole_raids(void) {
  for(int i=0;i<3;i++) {
    plot(1713+i*40,i==2 ? 3 : 0,i*3);walls(3,i&1 ? BRICK : BOARD,true);
    for(int j=0;j<4;j++) { put(fx+6*glowX[j],fy,fz+6*glowZ[j],SPIKES);put(fx+2*glowX[j],fy,fz+2*glowZ[j],DART_N+j); }
    s.rng+=i;begin();keep();was[fire()]=WATCHFIRE;
    int most=0,n=0;
    for(;n<6000 && raiding();n++) { away();tick();most=max(most,raiders_up());assert(raiders_up()<=RAID_CROWD); }
    assert(n<6000 && most>=3);mend();
    assert(!changed());
  }
  puts("PASS three whole raids to their end, every block back");
}
static void keeping(const char *base) {
  strcpy(basepath,base);strcpy(savefile,"");closeworld();
  newLand=0;newLayout=0;mode=0;seed=1713;slot=1;
  assert(!open_snapshot(basepath,1,0,1713,0,0,true) && s.raid.ready);
  // Mid-raid, with the wall down: save, close and open again.
  plot(1713,0,2);walls(3,BOARD,false);begin();keep();was[fire()]=WATCHFIRE;
  for(int y=0;y<3;y++) { nc=0;assert(raid_break(idx(fx+4,fy+y,fz))); }
  away();nc=0;dirty=true;
  assert(savegame() && committedHeader.magic==MAGIC);
  State held=s;
  closeworld();assert(openworld(basepath,1,0,0)==1);
  assert(!memcmp(&held.raid,&s.raid,sizeof s.raid) && raiding() && wrecks(&s)==3 && at(fx+4,fy,fz)==AIR);
  for(int n=0;n<100;n++) { away();tick(); }
  s.raid.fire=0;tick();
  for(int n=0;n<24;n++) tick();
  // Half mended, and closed again.
  nc=0;dirty=true;assert(savegame());closeworld();assert(openworld(basepath,1,0,0)==1);
  mend();assert(!changed());
  // A raid in progress can be copied as it stands, but not rebuilt.
  begin();nc=0;dirty=true;assert(savegame());closeworld();
  slot=1;openpage(CREATE);slotinfo();
  assert(!strcmp(copy_projects(basepath,1,5,occupied,preview_sum,0,false,ADD_HOLLOWS),"FINISH THE RAID FIRST") && empty_slot(basepath,5));
  assert(!copy_slot(basepath,1,5,occupied,preview_sum) && openworld(basepath,5,0,0)==1 && raiding());
  closeworld();
  // Damaged records are refused.
  plot(1713,0,2);begin();
  for(int j=0;j<9;j++) {
    State bad=s;
    switch(j) {
      case 0: bad.raid.ready=0;break;
      case 1: bad.raid.phase=9;break;
      case 2: bad.raid.fire=99;break;
      case 3: bad.raid.wreck[3]=5;break;
      case 4: bad.raid.wreck[0]=fx|fz<<8|fy<<16|(D)250<<24;break;
      case 5: bad.raid.site=200;break;
      case 6: bad.raid.built=0;break;
      case 7: bad.hunt.area=1;break;
      default: bad.raid.wave=77;
    }
    assert(!valid(&bad));
  }
  assert(valid(&s));
  puts("PASS save and reopen mid-raid and mid-repair, copy as it stands, damaged records refused");
}
static void older(const char *base) {
  // An island from before 6.2 stays in its own format until a copy asks.
  plot(1733,0,0);raise_world(1733,0,true,0);s.raid=(Raid){0};
  strcpy(savefile,"");slot=2;
  assert(!open_snapshot(basepath,2,0,1733,0,0,true));
  s.raid=(Raid){0};nc=0;dirty=true;assert(savegame() && committedHeader.magic==UNDER_MAGIC);
  D old=digest(world,SZ);State was2=s;
  assert(!unlocked(FIRE_PLAN) && !unlocked(SPIKE_ROW) && !unlocked(DART_PLAN));
  closeworld();assert(openworld(basepath,2,0,0)==1 && committedHeader.magic==UNDER_MAGIC && digest(world,SZ)==old && !s.raid.ready);
  closeworld();
  slot=2;openpage(CREATE);slotinfo();openpage(COPY_SLOT);destination=3;copyDark=copyUnder=copyRaids=false;
  assert(raid_choice() && extras_choice());paint();grab(base,"copy-off");
  for(int n=0;n<8 && !copyRaids;n++) button(6);
  assert(copyRaids);paint();grab(base,"copy-on");
  button(0);
  assert(openworld(basepath,3,0,0)==1 && s.raid.ready && !s.raid.built && committedHeader.magic==MAGIC && digest(world,SZ)==old);
  assert(unlocked(FIRE_PLAN) && !unlocked(CRUSH_GATE) && !memcmp(s.p[0].inv,was2.p[0].inv,sizeof was2.p[0].inv));
  closeworld();
  assert(openworld(basepath,2,0,0)==1 && !s.raid.ready && digest(world,SZ)==old);closeworld();
  puts("PASS v29 island unchanged, opt-in through a copied island, pack kept");
}
// Built, lit, fed and fought through the controls alone.
static void controls(void) {
  plot(1713,0,1);put(fx,fy,fz,AIR);refresh_sky();
  Player *p=self();
  p->inv[LOG]=p->inv[COPPER]=p->inv[BLOCK]=50;p->belt[0]=BOARD;p->slot=0;
  static const struct { int shape,block,n; } make[]={{FIRE_PLAN,WATCHFIRE,1},{SPIKE_ROW,SPIKES,3},{DART_PLAN,DART_N,1},{CRUSH_GATE,CRUSHER,1}};
  for(int i=0;i<LEN(make);i++) for(int r=0;r<4;r++) {
    for(int u=-6;u<=6;u++) for(int w=-6;w<=6;w++) for(int y=0;y<6;y++) put(fx+u,fy+y,fz+w,AIR);
    refresh_sky();
    p->pos=v(fx+.5f,fy+.001f,fz+.5f);p->yaw=r*PI/2;p->pitch=-.62f;
    // Cedar or stone is enough in hand. Planks are only needed by some.
    p->belt[0]=required_material(make[i].shape);
    Blueprint need=blueprint(make[i].shape);
    for(int j=1;j<ITEMS;j++) p->inv[j]=need.cost[j];
    int before[ITEMS];memcpy(before,p->inv,sizeof before);
    Hit h=aim(p);
    Plan plan=place_against(p,h,make[i].shape,0,false);
    assert(!plan.error && plan.n);
    nc=0;use_pattern(p,h,make[i].shape);
    int n=0;
    for(int k=0;k<plan.n;k++) n+=world[plan.cells[k]]==(make[i].block==DART_N ? DART_N+r : make[i].block);
    assert(n==make[i].n);
    Blueprint b=blueprint(make[i].shape);
    for(int j=1;j<ITEMS;j++) assert(before[j]-p->inv[j]==b.cost[j]);
  }
  plot(1713,0,0);p->pos=v(fx+.5f,fy+.001f,fz+2.4f);p->yaw=0;p->pitch=-.5f;
  assert(aim(p).k==fire());
  in[0].bits=USE;tick();assert(s.raid.phase==RAID_SET);idle();
  while(!raiding()) tick();
  s.raid.fire=20;in[0].bits=USE;tick();assert(s.raid.fire==22);idle();
  in[0].bits=DIG;for(int n=0;n<60;n++) tick();
  assert(world[fire()]==WATCHFIRE_LIT);
  puts("PASS four plans at four turns with exact costs, and the fire lit, fed and protected through the controls");
}
static void two_players(void) {
  // The host's own packets, decoded as a guest would, through a full raid.
  plot(1713,0,2);walls(3,BOARD,true);begin();keep();was[fire()]=WATCHFIRE;
  s.p[1].active=1;s.p[1].hp=10;s.p[1].pos=v(fx+1.5f,fy+.001f,fz+1.5f);
  static State host,mirror;
  static U hostMap[MAX_CELLS],mirrorMap[MAX_CELLS];
  mirror=s;memcpy(mirrorMap,world,SZ);
  int edits=0,ticks=0;
  for(;ticks<7000 && s.raid.phase;ticks++) {
    away();s.p[1].hp=10;s.p[1].food=9;
    if(ticks==1500) s.raid.fire=0;
    tick();
    if(ticks%7 && !nc) continue;
    // Exactly what broadcast() sends, read exactly as a guest reads it.
    static U message[CAP];
    int n=encode_tick()-16;
    memcpy(message,packet+16,n);
    edits+=nc;
    host=s;memcpy(hostMap,world,SZ);
    s=mirror;memcpy(world,mirrorMap,SZ);refresh_sky();
    Peer link={.fd=-1};
    client=true;joined=1;me=1;
    bool ok=handle(&link,3,message,n);
    client=false;joined=0;me=0;
    assert(ok && !memcmp(&s,&host,sizeof s) && !memcmp(world,hostMap,SZ));
    mirror=s;memcpy(mirrorMap,world,SZ);
    s=host;
  }
  assert(!s.raid.phase && edits>4 && !changed());
  printf("PASS guest mirror equal through a whole raid and its mending, %d edits, %d ticks\n",edits,ticks);
}
static void gallery(const char *base) {
  plot(1713,0,3);walls(3,BOARD,true);
  for(int j=0;j<4;j++) { for(int i=-1;i<=1;i++) put(fx+6*glowX[j]+i*!glowX[j],fy,fz+6*glowZ[j]+i*!glowZ[j],SPIKES);put(fx+2*glowX[j],fy,fz+2*glowZ[j],DART_N+j);put(fx+4*glowX[j],fy+2,fz+4*glowZ[j],CRUSHER); }
  refresh_sky();
  Player *p=self();
  begin();stand(RAMMER,fx+.5f,fy,fz+9.5f);
  for(int i=14;i<17;i++) { s.crit[i].hp=9;s.crit[i].pos=v(fx-2.5f+i-13,fy+.2f,fz+11.5f);s.wild.breed[i]=i-13;s.raid.near[i]=255; }
  p->pos=v(fx+4.5f,fy+.001f,fz+14.5f);p->yaw=-.45f;p->pitch=-.1f;p->ttl=0;
  openpage(PLAY);tracking=0;paint();grab(base,"assault");
  p->pos=v(fx+1.9f,fy+.001f,fz+2.3f);p->yaw=-.7f;p->pitch=-.25f;paint();grab(base,"fire");
  s.raid.lull=80;paint();grab(base,"lull");
  openpage(NIGHT_BOOK);cur=3;paint();grab(base,"book");
  openpage(PLANS);cur=CRUSH_GATE;paint();grab(base,"plans");
}
int main(int n,char **a) {
  setvbuf(stdout,NULL,_IOLBF,0);
  assert(n==2 && !mkdir(a[1],0700));
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();
  lighting();breaking();standing_in_gaps();traps();creatures();growth();whole_raids();controls();two_players();
  gallery(a[1]);keeping(a[1]);older(a[1]);
  return 0;
}
