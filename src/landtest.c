// Emberfall and Mirefen: terrain, landmarks, routes to every beacon,
// burning, steam, peat, both gifts, World Select and the save format.
#define main game_main
#include "main.c"
#undef main
static void idle(void) { memset(in,0,sizeof in);for(int i=0;i<N;i++) in[i].slot=-1; }
static void tick(void) { self()->food=6;step();assert(valid(&s)); }
static void land(D seed,int m,int style) { raise_world(seed,m,true,style);idle();s.tick=2300; }
static void quiet(void) { for(int i=0;i<M;i++) if(s.crit[i].kind==2) { s.crit[i].hp=0;s.crit[i].wait=30000; } }
// Every dry tile a traveller can walk to. With hops, a gap of one may
// be jumped in a straight line on the level or one step up or down.
static U reached[HOME_SIDE*HOME_SIDE*H];
static int spread(int x,int y,int z,bool hops) {
  static D queue[HOME_SIDE*HOME_SIDE*8];
  int head=0,tail=0;
  memset(reached,0,sizeof reached);
  assert(can_stand(x,y,z));
  queue[tail++]=paw_id(x,y,z);reached[idx(x,y,z)]=1;
  static const int step[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
  while(head<tail) {
    D q=queue[head++];
    int u=q&255,v0=q>>8&255,h=q>>16;
    for(int i=0;i<4;i++) {
      D list[4]={walk_neighbor(q,step[i][0],step[i][1])};
      int a=u+2*step[i][0],b=v0+2*step[i][1];
      if(hops && (unsigned)a<(unsigned)W && (unsigned)b<(unsigned)W && walk_open(at(u,h+2,v0)) &&
         walk_open(at(u+step[i][0],h+1,v0+step[i][1])) && walk_open(at(u+step[i][0],h+2,v0+step[i][1])))
        for(int k=-1;k<=1;k++) if(can_stand(a,h+k,b) && walk_open(at(a,h+2,b))) list[k+2]=paw_id(a,h+k,b);
      for(int j=0;j<4;j++) if(list[j]) {
        int k=idx(list[j]&255,list[j]>>16,list[j]>>8&255);
        if(!reached[k]) { reached[k]=1;assert(tail<LEN(queue));queue[tail++]=list[j]; }
      }
    }
  }
  return tail;
}
static bool near_cell(int k) {
  int x=k%W,y=k/(W*W),z=k/W%W;
  for(int a=-2;a<=2;a++) for(int b=-2;b<=2;b++) for(int c=-2;c<=1;c++)
    if(inside(x+a,y+c,z+b) && reached[idx(x+a,y+c,z+b)]) return true;
  return false;
}
static void geography(void) {
  for(int style=EMBERFALL;style<LANDS;style++) for(D seed=1700;seed<1724;seed++) {
    land(seed,1,style);
    assert(valid(&s) && terrain_style(&s)==style && !strcmp(home_name(&s),landNames[style]));
    D sum=digest(world,SZ);
    int n=spread(64,18,67,false),found=0,sizes[MATERIALS]={0};
    V q=warden_spot(style);
    assert(!terrain_overlap(q,person));
    bool talk=false;
    for(int a=-3;a<=3;a++) for(int b=-3;b<=3;b++) talk|=reached[idx(fl(q.x)+a,fl(q.y),fl(q.z)+b)];
    if(!talk) { fprintf(stderr,"seed %u style %d reached %d\n",seed,style,n); }
    assert(talk);
    for(int i=0;i<4;i++) assert(near_cell(court_cell(i,0,0,0)));
    assert(near_cell(idx(MOUTH,FLOOR_Y,FORK_Z)));
    for(int i=0;i<WICKS;i++) found|=near_cell(wick_cell(i))<<i;
    spread(64,18,67,true);
    for(int i=0;i<WICKS;i++) found|=near_cell(wick_cell(i))<<(3+i);
    if(style==EMBERFALL) {
      // The rim is a plain walk, the tube needs short hops.
      if((found&9)!=9 || !(found&16)) fprintf(stderr,"seed %u found %x\n",seed,found);
      assert((found&1) && (found&16));
      assert(reached[idx(PEAK_X,38,PEAK_Z+6)]);
      for(int y=32;y<38;y++) assert(at(PEAK_X,y,PEAK_Z+5)==STEPS);
      spread(PEAK_X,32,PEAK_Z+4,true);
      assert(near_cell(wick_cell(2)));
      // Falling in the lake is not a trap. The ladder is back in reach.
      assert(at(PEAK_X+3,31,PEAK_Z+2)==MAGMA && reached[idx(PEAK_X,32,PEAK_Z+4)]);
    } else {
      if(!(found&1) || !(found&32)) fprintf(stderr,"seed %u found %x\n",seed,found);
      assert((found&1) && (found&32));
      int k=wick_cell(1);
      assert(world[k+1-W*W]==BLOCK && world[k+1]==SEA && world[k-2]==SEA && world[k+2]==BLOCK);
    }
    for(int k=0;k<W*W*H;k++) sizes[world[k]]++;
    if(style==EMBERFALL) assert(sizes[ASH]>1500 && sizes[MAGMA]>200 && sizes[EMBERSTONE]>40 && sizes[FUMAROLE]==9 && !sizes[PEAT]);
    else assert(sizes[PEAT]>1200 && sizes[REEDS]>60 && sizes[GLOWCAP]>12 && !sizes[ASH] && !sizes[MAGMA]);
    assert(sizes[WICK]==WICKS+1 && !wicks_lit() && sizes[STAR]>300 && sizes[COPPER]>300 && sizes[LOG]>200);
    land(seed,1,style);
    assert(digest(world,SZ)==sum);
  }
  puts("PASS 48 islands: fixed terrain, keeper, four courts, mine and all beacons reachable, magma never required");
}
// A few ridges lift the Frost Spire past the older lands' limit. 5.7
// could not reopen those islands.
static void tall_spires(const char *base) {
  int tall=0;
  for(D seed=2278;tall<3;seed++) {
    land(seed,0,EMBERFALL);assert(valid(&s));
    if(s.court[FROST]<=33) continue;
    tall++;
    spread(64,18,67,false);assert(near_cell(court_cell(FROST,0,0,0)));
    newLand=EMBERFALL;
    assert(!open_snapshot(base,70+tall,0,seed,0,0,true));
    newLand=0;
    assert(s.court[FROST]>33 && savegame());closeworld();
    assert(openworld(base,70+tall,0,0)==1 && s.land.style==EMBERFALL && s.court[FROST]>33);closeworld();
  }
  puts("PASS Frost Spires above Y33 are reachable, save and reopen");
}
static void hazards(void) {
  land(1701,0,EMBERFALL);
  Player *p=self();
  quiet();
  p->pos=v(PEAK_X+3.5f,32.001f,PEAK_Z+2.5f);p->hp=10;p->hurt=0;
  for(int i=0;i<12;i++) tick();
  assert(p->hp==10 && p->ground); // Time to jump clear.
  for(int i=0;i<12;i++) tick();
  assert(p->hp==8 && s.impact[0].cause==BURN);
  for(int i=0;i<400 && p->hp;i++) tick();
  assert(!p->hp && s.lastFall[0].cause==BURN);
  paint();
  in[0].op=RESPAWN;tick();idle();assert(p->hp==10);
  // Cover it, or hold the ember's heart, and it is only a floor.
  p->pos=v(PEAK_X+3.5f,33.001f,PEAK_Z+2.5f);put(PEAK_X+3,32,PEAK_Z+2,BOARD);p->hurt=0;
  for(int i=0;i<90;i++) tick();
  assert(p->hp==10);
  put(PEAK_X+3,32,PEAK_Z+2,AIR);s.land.gift[0]=1;
  for(int i=0;i<90;i++) tick();
  assert(p->hp==10 && floor_under(p)==MAGMA);
  s.land.gift[0]=0;
  assert(!strncmp(dig_limit(p,idx(PEAK_X+3,31,PEAK_Z+2)),"TOO HOT",7));
  assert(!strncmp(dig_limit(p,wick_cell(0)),"L2 LIGHT",8));
  // Peaceful worlds never burn.
  s.mode=1;for(int i=0;i<90;i++) tick();assert(p->hp==10);s.mode=0;
  // Ride the steam from the hall to the rim. It holds no one between breaths.
  s.tick=BREATH_TIME*20+BREATH_LIFT+1;p->pos=v(PEAK_X+7.5f,18.001f,PEAK_Z+.5f);p->vy=0;
  for(int i=0;i<40;i++) { tick();assert(p->pos.y<18.1f); }
  float best=0;
  for(int i=0;i<190;i++) { tick();best=fmaxf(best,p->pos.y); }
  assert(best>38.6f);
  // Steering out at the top lands on the rim unhurt.
  s.tick=BREATH_TIME*30;p->vy=0;p->pos=v(PEAK_X+7.5f,18.001f,PEAK_Z+.5f);p->hp=10;p->hurt=0;p->yaw=PI/2;
  for(int i=0;i<200;i++) { idle();if(p->pos.y>38.3f || (p->pos.x>PEAK_X+8.6f)) in[0].dz=p->pos.x<PEAK_X+9.6f;tick(); }
  assert(p->ground && p->pos.y>35.5f && p->hp==10);
  puts("PASS magma burns in steps, cover, gift, respawn card, peaceful worlds and the steam lift");
}
static float stride(int floor,int seat) {
  Player *p=self();
  for(int x=88;x<112;x++) for(int z=40;z<56;z++) for(int y=17;y<23;y++) put(x,y,z,y==17 ? floor : AIR);
  (void)seat;
  p->pos=v(100.5f,18.001f,54.5f);p->yaw=0;p->vy=0;idle();
  tick();float z=p->pos.z;
  in[0].dz=1;for(int i=0;i<30;i++) tick();
  idle();return z-p->pos.z;
}
static void bog(void) {
  land(1702,1,MIREFEN);
  float grass=stride(GRASS,0),peat=stride(PEAT,0);
  assert(peat<grass*.7f && peat>grass*.55f);
  s.land.gift[0]=1;
  assert(fabsf(stride(PEAT,0)-grass)<.05f);
  Player *p=self();
  float swim[2];
  for(int g=0;g<2;g++) {
    s.land.gift[0]=g;
    for(int x=88;x<112;x++) for(int z=40;z<56;z++) for(int y=14;y<23;y++) put(x,y,z,y<15 ? SAND : y<21 ? SEA : AIR);
    p->pos=v(100.5f,17.5f,54.5f);idle();in[0].dz=1;
    for(int i=0;i<25;i++) tick();
    swim[g]=54.5f-p->pos.z;
  }
  assert(swim[1]>swim[0]*1.2f);
  // Hunters lose a cloaked explorer beyond a few paces.
  for(int g=0;g<2;g++) {
    land(1702,0,MIREFEN);s.tick=7333;s.land.gift[0]=g;p=self();
    quiet();
    for(int x=84;x<112;x++) for(int z=28;z<56;z++) for(int y=17;y<23;y++) put(x,y,z,y==17 ? GRASS : AIR);
    refresh_sky();
    p->pos=v(98.5f,18.001f,50.5f);p->hp=10;
    s.crit[17]=(Mob){.pos=v(98.5f,18.001f,37.5f),.kind=2,.hp=3};
    for(int i=0;i<160;i++) tick();
    float d=dist(s.crit[17].pos,p->pos);
    assert(g ? d>12 : d<9);
  }
  puts("PASS peat slows, the cloak restores pace, swims faster and hides from hunters");
}
static void kindle(void) {
  for(int style=EMBERFALL;style<LANDS;style++) {
    land(1703,0,style);
    Player *p=self();
    p->inv[COPPER]=p->inv[CHAR]=p->inv[STAR]=p->inv[GLASS]=p->inv[JADE]=p->inv[WOOL]=0;
    warden_gift(p);assert(!s.land.gift[0]);
    for(int i=0;i<WICKS;i++) {
      int k=wick_cell(i);
      const Offering *o=wick_fee(i);
      apply_use(p,(Hit){.k=k,.prev=k+W*W,.side=1,.t=2},0,0,false);
      assert(!wick_lit(i));
      p->inv[o->item]=o->count+1;
      apply_use(p,(Hit){.k=k,.prev=k+W*W,.side=1,.t=2},0,0,false);
      assert(wick_lit(i) && p->inv[o->item]==1 && wicks_lit()==i+1);
      apply_use(p,(Hit){.k=k,.prev=k+W*W,.side=1,.t=2},0,0,false);
      assert(p->inv[o->item]==1);
      nc=0;
    }
    int score=p->score;
    warden_gift(p);assert(!s.land.gift[0]); // Too far away.
    p->pos=add(warden_spot(style),v(0,0,1.5f));p->yaw=0;p->pitch=0;
    openpage(PLAY);
    assert(warden_aim(p) && interaction(p,aim(p),-1,-1).action==Y_KEEPER);
    interact();assert(page==KEEPER_PAGE);paint();
    button(0);assert(s.land.gift[0] && p->score==score+400 && page==KEEPER_PAGE);paint();
    button(0);assert(p->score==score+400);
    if(page!=PLAY) button(1);
    assert(page==PLAY && valid(&s));
    // Nobody walks through the keeper, and nothing is built into them.
    in[0].dz=1;for(int i=0;i<60;i++) tick();idle();
    assert(p->pos.z>warden_spot(style).z+.5f);
    V q=warden_spot(style);
    assert(occupied_by(fl(q.x),fl(q.y),fl(q.z)));
    // The smith's gift adds a point to every strike on a creature.
    for(int i=0;i<M;i++) if(i!=12) s.crit[i].hp=0;
    s.crit[12]=(Mob){.pos=add(p->pos,v(0,0,-1)),.kind=2,.hp=3};s.tick=7333;
    land_blow(p,12,1,0,0);
    assert(s.crit[12].hp==(style==EMBERFALL ? 1 : 2));
  }
  puts("PASS beacon costs, one payment each, keeper page, gift, collision and the extra strike");
}
static void spoils(void) {
  land(1704,0,EMBERFALL);
  static const struct { int block,item,n; } yield[]={{ASH,SAND,1},{FUMAROLE,CHAR,1},{EMBERSTONE,LAMP,2},{PEAT,DIRT,1},{REEDS,BEAN,1},{GLOWCAP,BUSH,2}};
  Player *p=self();
  p->pos=v(64.5f,18.001f,68.5f);
  for(int i=0;i<LEN(yield);i++) {
    put(64,19,66,yield[i].block);p->cool=p->mine=0;
    int k=idx(64,19,66),before=p->inv[yield[i].item];
    for(int n=0;n<60 && world[k]!=AIR;n++) { p->cool=0;mine(p,(Hit){.k=k,.prev=k+W,.side=2,.t=2});nc=0; }
    assert(world[k]==AIR && p->inv[yield[i].item]==before+yield[i].n);
  }
  puts("PASS drops from all six harvestable blocks");
}
static void choosing(const char *base) {
  strcpy(basepath,base);
  slot=1;seed=1701;newLand=0;mode=0;
  openpage(CREATE);slotinfo();
  assert(!occupied && entries()==5);
  paint();grab(base,"select");
  cur=3;
  static const int order[]={KEYS,PINES,WOOD,EMBERFALL,MIREFEN,VALE};
  // Seed 1701 opens on Cloudpine or another seed land. Walk all six.
  while(newLand || landform(seed)!=VALE) { D was=seed;button(14);assert(seed/4==was/4); }
  for(int i=0;i<6;i++) {
    button(14);
    assert((newLand ? newLand : landform(seed))==order[i] && !strcmp(land_title(seed),landNames[order[i]]));
    if(order[i]>=EMBERFALL) { char name[20];snprintf(name,sizeof name,"select-%d",order[i]);paint();grab(base,name); }
  }
  button(13);assert(newLand==MIREFEN);button(13);assert(newLand==EMBERFALL);
  // A mountain island in a big archipelago, saved and opened again.
  newLayout=3;cur=4;button(0);
  assert(page==PLAY && s.land.style==EMBERFALL && s.far.layout==3 && s.wild.rules && has_line(&s) && has_halls(&s));
  assert(tracking==TRACK_PLACE+KEEPER_PLACE && committedHeader.magic==MAGIC && committedHeader.len<1000000);
  paint();grab(base,"arrival");
  s.land.gift[2]=1;s.land.burn[1]=7;
  for(int i=0;i<WICKS;i++) { assert(change(wick_cell(i),WICK_LIT)); }
  nc=0;dirty=true;
  D sum=digest(world,SZ);
  assert(savegame());closeworld();
  assert(openworld(basepath,1,0,0)==1 && s.land.style==EMBERFALL && s.land.gift[2] && wicks_lit()==3 && digest(world,SZ)==sum);
  openpage(MAP);selectedPlace=KEEPER_PLACE;cur=0;paint();grab(base,"atlas");
  closeworld();
  // Copies keep the land. A land never reaches an older format.
  openpage(CREATE);slotinfo();assert(occupied==PRIMARY && entries()==4);
  paint();grab(base,"saved");
  assert(!copy_slot(basepath,1,2,occupied,preview_sum));
  assert(openworld(basepath,2,0,0)==1 && s.land.style==EMBERFALL && wicks_lit()==3);
  closeworld();
  // The four older lands carry no land record.
  newLand=0;newLayout=0;mode=0;seed=1701;slot=3;
  assert(!open_snapshot(basepath,3,0,1701,0,0,true) && !s.land.style && savegame() && committedHeader.magic==MAGIC);
  closeworld();
  State t;memset(&t,0,sizeof t);
  land(1701,1,MIREFEN);t=s;assert(valid(&t));
  t.land.gift[2]=1;switch_owner(&t,2);assert(t.land.gift[0]==1 && !t.land.gift[2]);t=s;
  t.land.style=2;assert(!valid(&t));t=s;t.land.style=LANDS;assert(!valid(&t));
  t=s;t.land.spare[1]=1;assert(!valid(&t));t=s;t.land.gift[0]=2;assert(!valid(&t));
  t=s;t.land.style=0;t.land.gift[0]=1;assert(!valid(&t));t=s;t.court[0]=0;assert(!valid(&t));
  puts("PASS six lands in World Select, archipelago, v28 reopen, copies and rejected records");
}
static void gallery(const char *base) {
  static const struct { int style;float x,y,z,yaw,pitch;int tick,lit;bool third;const char *name; } shot[]={
    {EMBERFALL,76.5f,18,47,0,.3f,2300,0,false,"mountain"},{EMBERFALL,74.5f,18,24,0,0,2300,3,false,"forge"},
    {EMBERFALL,64.5f,15,17.5f,-1.57f,-.25f,2300,2,false,"tube"},{EMBERFALL,74.5f,38,24.5f,0,-.45f,2300,4,false,"crater"},
    {EMBERFALL,76.5f,18,17.5f,1.57f,.1f,2390,0,false,"steam"},{EMBERFALL,71.5f,18,15.6f,0,0,2300,7,false,"branna"},
    {MIREFEN,76.5f,16,36,0,.25f,2300,0,false,"oak"},{MIREFEN,74.5f,16,20.3f,0,0,2300,0,false,"oona"},
    {MIREFEN,74.5f,33,21.5f,0,-.05f,2300,1,false,"crown"},{MIREFEN,82.5f,12.3f,22.5f,1.57f,0,2300,2,false,"crypt"},
    {MIREFEN,66.5f,16,24,-.9f,-.1f,5600,7,false,"dusk"},{MIREFEN,76.5f,24,15.5f,-2.4f,-.5f,2300,0,false,"stairs"}};
  for(int i=0;i<LEN(shot);i++) {
    land(1701,1,shot[i].style);
    Player *p=self();
    for(int j=0;j<WICKS;j++) if(shot[i].lit>>j&1) put(wick_cell(j)%W,wick_cell(j)/(W*W),wick_cell(j)/W%W,WICK_LIT);
    s.tick=shot[i].tick;p->pos=v(shot[i].x,shot[i].y+.001f,shot[i].z);p->yaw=shot[i].yaw;p->pitch=shot[i].pitch;
    openpage(PLAY);third=shot[i].third;tracking=0;
    State was=s;paint();assert(!memcmp(&was,&s,sizeof s));
    grab(base,shot[i].name);
  }
  third=false;
}
int main(int n,char **a) {
  setvbuf(stdout,NULL,_IOLBF,0);
  assert(n==2 && !mkdir(a[1],0700));
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();
  geography();tall_spires(a[1]);hazards();bog();kindle();spoils();choosing(a[1]);gallery(a[1]);
  return 0;
}
