// Input, motion, timing, persistence and campaign regressions. Never run
// against live profiles. argv[1] must be a new directory.
#define main lumenwild_entry
#include "main.c"
#undef main

static void control_tests(void) {
  Stick quiet=response(.08f,-.07f,true);
  assert(!quiet.x && !quiet.y);
  float before=0;
  for(int i=0;i<=100;i++) {
    float t=i*.01f;
    Stick a=response(t*.6f,t*.8f,false),b=response(t*.6f,t*.8f,true);
    assert(hypotf(a.x,a.y)<=1.00001f && b.x<=a.x+.0001f);
    assert(b.x+.00001f>=before && fabsf(b.x*4-b.y*3)<.0001f);
    before=b.x;
  }
  bool held=false;
  float values[]={0,.47f,.42f,.66f,.31f,.45f,.21f,.48f,0};
  int presses=0;
  for(int i=0;i<LEN(values);i++) presses+=latch_trigger(&held,values[i]);
  assert(presses==2 && !held);
  openpage(PLAY);
  for(int half=0;half<=1;half++) {
    Cadence c={0};
    frameRate=half;
    int frames=0;
    for(int i=0;i<550;i++) {
      if(!frame_due(&c,1+i*1000,55000,55,true)) continue;
      frames++;
    }
    assert(frames==(half ? 275 : 550));
    c=(Cadence){0};
    frames=0;
    for(int i=0;i<10000;i++) frames+=frame_due(&c,i,60000,60,false);
    assert(frames==(half ? 5 : 10));
    if (half) {
      // Some SDL software backends only limit the interval since the
      // last present. After an idle scan they may not block at all.
      c=(Cadence){0};
      frames=0;
      for(int i=0;i<60000;i+=10) frames+=frame_due(&c,i,60000,60,true);
      assert(frames==30);
    }
    openpage(MOON_BOARD);
    c=(Cadence){0};
    frames=0;
    for(int i=0;i<550;i++) frames+=frame_due(&c,1+i*1000,55000,55,true);
    assert(frames==(half ? 275 : 550));
    openpage(OPTIONS);
    for(int synced=0;synced<2;synced++) {
      // A quiet menu paints at 20 Hz. Even a one-tick press arriving
      // just after a paint must survive until the next allowed frame.
      c=(Cadence){0};
      frames=0;
      for(int i=0;i<60000;i+=100) frames+=frame_due(&c,i,60000,60,synced);
      assert(frames==20);
      c=(Cadence){0};
      int step=(half+1)*1000;
      assert(frame_due(&c,0,60000,60,synced));
      c.changed=true;
      assert(!frame_due(&c,1,60000,60,synced));
      assert(!frame_due(&c,step-1,60000,60,synced) && c.changed);
      assert(frame_due(&c,step,60000,60,synced) && !c.changed);
      assert(!frame_due(&c,step+2999,60000,60,synced));
      assert(frame_due(&c,step+3000,60000,60,synced));
      frames=0;
      for(int i=0;i<60000;i+=10) {
        c.changed=true;
        frames+=frame_due(&c,step+3000+i,60000,60,synced);
      }
      assert(frames==(half ? 29 : 59));
    }
    openpage(PLAY);
  }
  puts("PASS quiet menus at 20 Hz, taps wake on next eligible scan, Moonwing map and burst limit at native and half sync");
  frameRate=FPS_NATIVE;
  openpage(OPTIONS);
  cur=7; button(13);
  assert(frameRate==FPS_HALF);
  prefs(true);
  frameRate=FPS_NATIVE;
  prefs(false);
  assert(frameRate==FPS_HALF);
  button(14);
  assert(frameRate==FPS_NATIVE);
  for(int i=7;i<=12;i++) { cur=i; button(14); }
  assert(frameRate && rawCamera && invertLook);
  assert(keepRunning && manualAim && toggleSprint);
  prefs(true);
  frameRate=FPS_NATIVE;
  keepRunning=manualAim=toggleSprint=rawCamera=invertLook=false;
  prefs(false);
  assert(frameRate && rawCamera && invertLook && keepRunning && manualAim && toggleSprint);
  generate(1701,1);
  openpage(PLAY);
  button(7);
  assert(sprinting((Stick){0}) && sprinting((Stick){0,-1}) && !sprinting((Stick){0}));
  button(7);
  assert(sprinting((Stick){.25f,0}));
  openpage(PAUSED);
  assert(!sprintOn);
  openpage(PLAY);
  Cmd rest={.slot=-1};
  assert(!idle_pause(0,rest) && !idle_pause(50000,rest) && !idleTracking);
  char name[650];
  optionspath(name);
  FILE *legacy=fopen(name,"w");
  assert(legacy && fprintf(legacy,"0 36 4 8 0 0 7 0 0 0\n")>0 && !fclose(legacy));
  prefs(false);
  assert(!frameRate && !rawCamera && !invertLook && !keepRunning && !manualAim && !toggleSprint);
  prefs(true);
  assert(!idle_pause(1,rest) && !idle_pause(45000,rest));
  assert(!idle_pause(45001,(Cmd){.slot=-1,.yaw=.1f}));
  assert(!idle_pause(90000,rest) && idle_pause(90001,rest));
  assert(page==PAUSED && cur==0 && !next.bits && strstr(notice,"IDLE"));
  button(0);
  assert(page==PLAY && !idleTracking);
  D wrap=0xfffffff0u;
  assert(!idle_pause(wrap,rest) && !idle_pause(wrap+44999,rest) && idle_pause(wrap+45000,rest));
  openpage(PLAY);
  for (int kind=0;kind<3;kind++) {
    client=kind==0;
    training=kind==1;
    listenfd=kind==2 ? 10 : -1;
    assert(!idle_pause(100000,rest) && !idle_pause(200000,rest) && !idleTracking);
  }
  listenfd=-1;
  freeze=0;
  puts("PASS idle pause, timer wrap, active aim, sprint toggle, co-op, practice and legacy settings");
  Player *p=self();
  p->pitch=1;
  p->yaw=PI-.02f;
  smooth_view(p,0,0);
  s.tick++;
  p->yaw=-PI+.02f;
  p->pos.x+=.1f;
  Player saved=*p,blend=smooth_view(p,16,.5f);
  assert(fabsf(fabsf(blend.yaw)-PI)<.001f && fabsf(blend.pos.x-64.55f)<.001f);
  assert(!memcmp(&saved,p,sizeof saved));
  s.tick++;
  p->pos.x+=4;
  assert(smooth_view(p,35,.5f).pos.x==p->pos.x);
  puts("PASS radial sticks, trigger hysteresis, display deadlines, preferences and wrapped camera blend");
}
static void collisions(void) {
  generate(1701,1);
  Player *p=self();
  for(int j=0;j<M;j++) s.crit[j].hp=0;
  for(int z=58;z<=72;z++) for(int x=57;x<=71;x++)
    for(int y=15;y<26;y++) put(x,y,z,y<18 ? ROCK : AIR);
  const int walls[]={GLASS,DOOR,BOARD,LEAF,RELIC,OVEN,CHEST};
  for(int n=0;n<LEN(walls);n++) {
    p->pos=v(64.5f,18.01f,66.5f);
    for(int y=18;y<=20;y++) put(64,y,64,walls[n]);
    for(int j=0;j<40;j++) player(p,(Cmd){.dz=1,.slot=-1,.bits=SPRINT});
    assert(p->pos.z>=65.28f && p->pos.z<65.55f && !blocked(p->pos));
  }
  put(64,18,64,OPEN_DOOR); put(64,19,64,OPEN_TOP);
  for(int j=0;j<8;j++) player(p,(Cmd){.dz=1,.slot=-1});
  int doorCell=idx(64,18,64);
  assert(fl(p->pos.z)==64);
  use(p,(Hit){.k=doorCell});
  assert(world[doorCell]==OPEN_DOOR);
  put(64,18,64,STEPS); put(64,19,64,STEPS); put(64,20,64,AIR);
  assert(trace(eyes(p),dir(p),2,false).k<0);
  float start=p->pos.y;
  for(int j=0;j<6;j++) player(p,(Cmd){.bits=JUMP,.slot=-1});
  assert(p->pos.y>start+.9f);
  for(int j=0;j<5;j++) player(p,(Cmd){.bits=DOWN,.slot=-1,.dz=.3f});
  assert(p->pos.y<start+.4f);
  p->pos=v(64.5f,18.01f,66.5f);
  put(64,18,64,AIR); put(64,19,64,AIR);
  p->ground=1;
  for(int x=61;x<=67;x++) for(int y=15;y<18;y++) put(x,y,65,AIR);
  for(int j=0;j<80;j++) player(p,(Cmd){.dz=1,.bits=DOWN,.slot=-1});
  assert(fl(p->pos.z)==66 && p->ground);
  put(64,17,65,SEA);
  for(int j=0;j<12;j++) player(p,(Cmd){.dz=1,.bits=DOWN,.slot=-1});
  assert(fl(p->pos.z)==65); // Holding dive on the rim still enters the well.
  p->pos=v(64.5f,18.01f,66.5f);
  p->vy=0;
  for(int x=61;x<=67;x++) for(int y=15;y<18;y++) put(x,y,65,ROCK);
  Mob *m=s.crit+10;
  m->hp=3;
  m->pos=v(64.5f,18,64.5f);
  for(int j=0;j<30;j++) player(p,(Cmd){.dz=1,.slot=-1});
  assert(!overlaps(p->pos,person,m->pos,body(m)) && p->pos.z>=65.1f);
  p->pos=v(64.5f,18,66.5f);
  p->pitch=-.3f;
  assert(victim(p,4)==10);
  put(64,19,65,GLASS);
  assert(victim(p,aim(p).t)<0);
  put(64,19,65,AIR);
  m->pos.x=64.8f;
  assert(occupied_by(65,19,64));
  put(65,19,64,BLOCK);
  assert(terrain_overlap(m->pos,body(m)));
  put(65,19,64,AIR);
  m->hp=0;
  s.p[1]=*p;
  s.p[1].pos.z-=1;
  for(int j=0;j<20;j++) player(p,(Cmd){.slot=-1,.dz=1});
  assert(!overlaps(p->pos,person,s.p[1].pos,person) && p->pos.z>=66.06f);
  s.p[1].active=0;
  for(int y=18;y<H-2;y++) put(64,y,66,ROCK);
  spawn(p);
  assert(!blocked(p->pos) && p->pos.y<20 && fl(p->pos.x)!=64);
  assert(blocked(v(.1f,24,64)) && blocked(v(64,47,64)) && blocked(v(64,18,127.8f)));
  puts("PASS walls, door occupancy, ladder, ledge guard, residents, co-op, glass occlusion, spawn clearance and world edges");
}
static void disk_tests(const char *base) {
  assert(openworld(base,1,0,1701)==0 && savegame());
  int start=s.tick;
  act_tick((Cmd){.slot=-1,.op=MARK,.item=1+42*W+54});
  assert(begin_autosave());
  act_tick((Cmd){.slot=-1,.op=MARK,.item=W*W});
  assert(finish_write(true)==1 && dirty && milestone);
  State old;
  assert(loadfile(savefile,&old)==1 && old.tick==start+1u && old.waypoint[0]==1+42*W+54);
  assert(begin_autosave() && savegame() && !dirty);
  assert(openworld(base,1,0,0)==1 && s.waypoint[0]==W*W);
  char pending[652];
  snprintf(pending,sizeof pending,"%s.new",savefile);
  assert(!mkdir(pending,0700));
  act_tick((Cmd){.slot=-1,.op=MARK,.item=0});
  assert(begin_autosave() && finish_write(true)==-1 && diskFault && dirty);
  assert(loadfile(savefile,&old)==1 && old.waypoint[0]==W*W);
  assert(!rmdir(pending) && savegame() && !diskFault);
  self()->pos=v(85.5f,18.01f,64.5f);
  self()->hp=5; self()->food=3;
  put(85,18,64,BOARD); put(85,19,64,BOARD);
  assert(savegame() && openworld(base,1,0,1)==1 && movedOnLoad);
  assert(!blocked(self()->pos) && fl(self()->pos.x)==85 &&
         self()->hp==5 && self()->food==3 && self()->homeX==64);
  assert(savegame() && openworld(base,1,0,1)==1 && !movedOnLoad);
  closeworld();
  // Legacy files use the prefix of State ending at lagoon. Old worlds
  // keep the original four open altars and every existing block.
  generate(1701,0);
  for(int i=0;i<4;i++) for(int n=1;n<=(i==ECHO ? 3 : 1);n++) world[bell(i,n)]=LAMP;
  D hash=digest(world,SZ);
  int bytes=offsetof(State,court);
  memcpy(packet,&s,bytes);
  int len=bytes+pack(packet+bytes,world,SZ);
  assert(decode(packet,len,NULL,ISLAND_MAGIC) && !s.court[0] && !s.waypoint[0] && digest(world,SZ)==hash);
  char path[680],archive[680];
  snprintf(path,sizeof path,"%s/isle7.lw",base);
  Head h={ISLAND_MAGIC,len,digest(packet,len),10};
  FILE *f=fopen(path,"wb");
  assert(f && fwrite(&h,sizeof h,1,f)==1 && fwrite(packet,len,1,f)==1 && !fclose(f));
  assert(openworld(base,7,0,0)==1 && original.data && !s.court[0]);
  strcpy(archive,original.path);
  assert(access(archive,F_OK));
  closeworld();
  assert(access(archive,F_OK) && !original.data);
  assert(openworld(base,7,0,0)==1 && !mkdir(archive,0700));
  visit_shrine(0);
  assert(s.seals==1);
  assert(!savegame() && dirty && loadfile(path,&old)==1 && !old.seals);
  assert(!rmdir(archive));
  assert(begin_autosave() && finish_write(true)==1 && !original.data);
  for(int j=0;j<3;j++) {
    act_tick((Cmd){.slot=-1});
    assert(savegame());
  }
  assert(loadfile(archive,NULL)==1 && digest(world,SZ)==hash && !s.seals);
  assert(!memcmp(packet,&h,sizeof h));
  assert(openworld(base,7,0,0)==1 && !original.data && s.seals==1);
  closeworld();
  puts("PASS concurrent edit, pending save exit, disk failure, retry and legacy terrain");
}
static void snap(const char *base,const char *name) {
  paint(); grab(base,name);
}
static void recipes_test(const char *base) {
  front();
  generate(1701,1);
  textures();
  openpage(PLAY);
  Player *p=self();
  tracking=3;
  button(12);
  for (int i=0;i<4;i++) button(12);
  assert(page==BOOK && cur==4 && recipes[cur].out==PICK && pinnedRecipe==-1);
  button(2);
  assert(pinnedRecipe==4 && !next.op && !p->inv[COPPER]);
  snap(base,"drill-plan");
  button(1);
  snap(base,"gather-copper");
  p->inv[COPPER]=3;
  snap(base,"craft-ready");
  button(12);
  assert(cur==4 && page==BOOK);
  button(0);
  assert(p->inv[PICK]==1 && !p->inv[COPPER]);
  button(2); assert(pinnedRecipe<0);
  for (int j=0;j<LEN(recipes);j++) {
    cur=j;
    button(2);
    assert(pinnedRecipe==j);
    paint();
    button(1); paint();
    button(12);
    assert(page==BOOK && cur==j);
  }
  openpage(TITLE);
  assert(pinnedRecipe==-1);
  puts("PASS workbench pin, live materials, quick return, drill and reset for all recipes");
}
static void landscapes(const char *base) {
  slot=12; seed=1701;
  front();
  snap(base,"welcome");
  button(0); button(12); button(12);
  assert(page==CREATE && !occupied && cur==2);
  for(int i=0;i<4;i++) {
    assert(landform(seed)==i);
    if (i==2) snap(base,"select-cloudpine");
    generate(seed,1);
    assert(terrain_style(&s)==i && valid(&s));
    D sum=digest(world,SZ);
    generate(seed,1);
    assert(digest(world,SZ)==sum);
    openpage(MAP);
    snap(base,((const char *[]){"vale","keys","pines","wood"})[i]);
    Player *p=self();
    int x=(int[]){84,16,34,48}[i],z=(int[]){80,61,67,59}[i];
    p->pos=v(x+.5f,max(18,top(x,z))+4.25f,z+.5f);
    p->yaw=(int[]){47,15,-36,0}[i]*PI/180; p->pitch=-.34f;
    s.tick=2100;
    openpage(PLAY);
    snap(base,((const char *[]){"vale-air","keys-air","pines-air","wood-air"})[i]);
    assert(textureStyle==i);
    openpage(CREATE); cur=2;
    button(14);
  }
  seed=1701; slot=1;
  front();
  puts("PASS seed cycling, repeatable terrain and four landscape palettes");
}
static void tour(const char *base) {
  textures(); hd=0;
  assert(openworld(base,2,1,1701)==0);
  openpage(PLAY);
  button(4);
  for(int i=0;i<4;i++) button(9);
  assert(selectedPlace==FROST);
  button(2);
  assert(tracking==TRACK_PLACE);
  snap(base,"atlas");
  button(0); button(14); button(11); button(0);
  assert(page==PLAY && s.waypoint[0]==1+23+15*W);
  assert(savegame() && openworld(base,2,1,0)==1 && s.waypoint[0]==1+23+15*W);
  button(4); button(3);
  assert(!s.waypoint[0] && page==PLAY);
  Player *p=self();
  for(int i=0;i<4;i++) {
    int y=s.court[i];
    p->ttl=0;
    p->pos=v(px[i]+.5f,y+.01f,pz[i]+.5f-outward(i)*3);
    look_at(v(px[i]+.5f,y+(i==FROST ? 4 : 1),pz[i]+.5f+outward(i)*5));
    snap(base,(const char*[]){"frost","echo","pearl","weir"}[i]);
    if (i==ECHO) {
      court_walk(i,1,-2); court_walk(i,1,1); court_walk(i,0,3);
      ring_test(i,1);
      assert(savegame() && openworld(base,2,1,0)==1 && bells_lit(i)==1);
      look_at(center_of(bell(i,3)));
      act_tick((Cmd){.bits=USE,.slot=-1});
      assert(bells_lit(i)==0);
    }
    int pool=court_cell(PEARL,1,-6,6);
    Hit fill={pool-W*W,pool,1,2};
    if (i==PEARL) {
      assert(world[pool]==SEA && plan_build(p,fill,SINGLE).error);
      p->pos=v(px[i]+.5f,y-4.6f,pz[i]+4.5f);
      assert(look_at(center_of(bell(i,1))).k==bell(i,1));
      snap(base,"dive-bell");
    }
    command(p,RECALL,0);
    visit_shrine(i);
    assert(boon(i) && s.seals==i+1);
    if (i==PEARL) assert(!plan_build(p,fill,SINGLE).error);
    assert(savegame() && openworld(base,2,1,0)==1 && boon(i));
  }
  V before=p->pos;
  command(p,WAYFARE,FROST);
  assert(!dist(before,p->pos));
  s.won=1;
  button(4); for(int j=0;j<4;j++) button(9);
  snap(base,"travel");
  button(3);
  assert(page==PLAY && fl(p->pos.x)==px[0] && !blocked(p->pos));
  for(int a=-2;a<=2;a++) for(int b=1;b<=3;b++) world[court_cell(PEARL,a,0,-b)]=BOARD;
  before=p->pos;
  command(p,WAYFARE,PEARL);
  assert(!dist(before,p->pos));
  openpage(OPTIONS); cur=7; snap(base,"settings");
  closeworld();
  puts("PASS atlas controls, saved marker, four travel routes, bell reset, partial progress and blocked arrival");
}
static void parcels(const char *base) {
  assert(openworld(base,6,0,1701)==0);
  Player *p=self();
  openpage(PLAY);
  button(4); button(14); button(2); button(1);
  assert(tracking==TRACK_PLACE+PARCELS);
  D original=s.parcel[0];
  s.parcel[0]=SZ;
  assert(!valid(&s));
  s.parcel[0]=original;
  for (int i=0;i<4;i++) {
    if (i) act_tick((Cmd){.op=RECALL,.slot=0});
    int k=s.parcel[i],x=k%W,z=k/W%W;
    assert(next_parcel()>=0 && world[k]==PARCEL && parcel_count()==i);
    follow_road(i,z);
    walk_to(x+.5f+(x<64 ? 2 : -2),z+.5f);
    await_ground();
    assert(look_at(center_of(k)).k==k);
    if (i==0) {
      snap(base,"parcel");
      int saved=p->inv[BUSH];
      p->inv[BUSH]=999;
      act_tick((Cmd){.bits=USE,.slot=-1});
      assert(!parcel_count() && world[k]==PARCEL && !p->inv[WOOL]);
      p->inv[BUSH]=saved;
    }
    Parcel gift=supplies[i];
    int count=p->inv[gift.item],extra=p->inv[gift.extra],score=p->score;
    act_tick((Cmd){.bits=USE,.slot=-1});
    assert(p->inv[gift.item]==count+gift.amount && p->inv[gift.extra]==extra+gift.quantity);
    open_parcel(s.p+1,k);
    assert(p->score==score+50 && !s.p[1].score && world[k]==LAMP && parcel_count()==i+1);
    if (i%2) assert(savegame() && openworld(base,6,0,1)==1 && parcel_count()==i+1);
  }
  assert(next_parcel()<0 && valid(&s));
  s.tick=3149;
  p->food=6;
  act_tick((Cmd){.slot=-1});
  assert(p->food==6);
  s.tick=4199; p->inv[COAT]=1;
  act_tick((Cmd){.slot=-1});
  assert(p->food==5);
  command(p,RECALL,0);
  s.tick=1600;
  for(int j=0;j<80;j++) act_tick((Cmd){.slot=-1});
  snap(base,"cinder");
  assert(!tracking);
  button(2); assert(filtered && stocked(cur+1));
  snap(base,"stocked");
  button(2); button(3);
  snap(base,"cinder-outfit");
  openpage(PLAY);
  closeworld();
  puts("PASS parcel trail, full bag, one reward per crew, restart, Cinder and slower surface hunger");
}
static void combat(const char *base) {
  assert(openworld(base,3,0,1701)==0);
  Player *p=self();
  p->pos=v(75.5f,18.01f,64.5f);
  p->pitch=-.25f;
  p->hurt=0;
  s.tick=7900;
  for(int z=58;z<=66;z++) for(int y=17;y<23;y++)
    put(75,y,z,y==17 ? GRASS : AIR);
  Mob *m=&s.crit[11];
  m->pos=v(75.5f,18.01f,59.9f);
  p->pitch=-.16f;
  put(75,18,58,BOARD);
  Hit distant=aim(p);
  assert(distant.k==idx(75,18,58) && aimed_mob(p,distant)<0 && distant_wisp(p,distant));
  for(int j=0;j<24;j++) mine(p,distant);
  assert(!p->mine && world[distant.k]==BOARD && m->hp==3);
  put(75,18,58,AIR);
  p->pitch=-.25f;
  m->pos=v(75.5f,18.01f,61.5f);
  assert(victim(p,4)==11);
  Cmd focus={.slot=-1,.bits=DIG};
  guide_strike(p,&focus,11,false,true);
  assert(stroke.following && stroke.target==12 && (focus.bits&WISP_ONLY));
  focus.yaw=.02f;
  guide_strike(p,&focus,11,false,true);
  assert(!stroke.following && focus.yaw==.02f);
  focus.yaw=focus.pit=0;
  manualAim=true;
  guide_strike(p,&focus,11,false,true);
  assert(!stroke.following && !focus.pit);
  manualAim=false;
  put(75,19,63,GLASS); put(75,18,63,GLASS);
  guide_strike(p,&focus,-1,false,true);
  assert(!stroke.following && !stroke.target && stroke.intent==WISP_ONLY);
  for(int j=0;j<40;j++) dig_action(p,aim(p),focus.bits);
  assert(!p->mine && at(75,19,63)==GLASS);
  focus=(Cmd){.slot=-1};
  guide_strike(p,&focus,-1,false,false);
  assert(!stroke.intent);
  mine(p,aim(p));
  assert(m->hp==3 && !s.impact[0].target && !can_reach(m,p));
  put(75,19,63,DOOR_TOP); put(75,18,63,DOOR);
  assert(aimed_mob(p,aim(p))<0 && !can_reach(m,p));
  use(p,aim(p));
  assert(world[aim(p).k]==OPEN_TOP && aimed_mob(p,aim(p))==11 && can_reach(m,p));
  put(75,19,63,STEPS); put(75,18,63,STEPS);
  assert(aimed_mob(p,aim(p))==11 && can_reach(m,p));
  put(75,19,63,AIR); put(75,18,63,AIR);
  p->yaw=PI;
  mine(p,aim(p));
  assert(m->hp==3);
  p->yaw=0;
  player(p,(Cmd){.slot=-1,.bits=DIG|USE});
  assert(m->hp==3 && !p->cool && !p->mine);
  mine(p,aim(p)); mine(p,aim(p));
  assert(m->hp==2 && p->cool==10 && m->pos.z<61.5f);
  p->cool=0; p->inv[PICK]=1;
  mine(p,aim(p));
  assert(m->hp<=0 && p->score==20 && p->inv[STAR]==2);
  assert(!strcmp(p->note,"+20 SCORE   +2 SUNSTONE   +1 BERRY"));
  Player finished=*p;
  Mob cleared=*m;
  for (int n=1;n>=0;n--) {
    m->hp=1; m->pos=v(75.5f,18.01f,62.5f);
    p->cool=0; p->inv[STAR]=999-n; p->inv[BUSH]=999;
    mine(p,aim(p));
    assert(!m->hp && p->inv[STAR]==999 && p->inv[BUSH]==999);
    assert(!strcmp(p->note,n ? "+20 SCORE   +1 SUNSTONE" : "+20 SCORE   PACK FULL"));
  }
  *p=finished;
  *m=cleared;
  put(75,18,60,BOARD);
  assert(aim(p).k==idx(75,18,60));
  for(int j=0;j<9;j++) player(p,(Cmd){.slot=-1,.bits=DIG});
  assert(p->cool==1 && !p->mine && world[idx(75,18,60)]==BOARD);
  put(75,18,60,AIR);
  p->pos=v(64.5f,18.01f,63.5f);
  for(int j=0;j<30;j++) player(p,(Cmd){.slot=-1,.bits=DIG});
  assert(victim(p,4)==10 && s.crit[10].hp==3);
  p->hp=1;
  p->hurt=0;
  command(p,MARK,17+21*W);
  damage(p,2,FALL);
  assert(down(0) && s.impact[0].lost==20);
  assert(savegame() && openworld(base,3,1,1)==1 && down(0));
  assert(s.impact[0].cause==FALL && p->inv[STAR]==2);
  act_tick((Cmd){.slot=-1,.bits=DIG|JUMP|USE,.op=RECALL});
  assert(down(0) && p->pos.z==63.5f);
  act_tick((Cmd){.slot=-1,.op=RESPAWN});
  assert(!down(0) && p->hp==10 && fl(p->pos.z)==66);
  assert(savegame() && openworld(base,3,1,1)==1);
  assert(s.lastFall[0].cause==FALL && s.lastFall[0].x==64 && s.lastFall[0].z==63);
  assert(s.lastFall[0].y==18 && !s.lastFall[1].cause);
  s.lastFall[0].y=H;
  assert(!valid(&s));
  s.lastFall[0].y=18;
  tracking=TRACK_PLACE+MY_PIN;
  openpage(PLAY);
  button(4);
  assert(selectedPlace==LAST_FALL && tracking==TRACK_PLACE+MY_PIN);
  snap(base,"return");
  button(2);
  assert(tracking==TRACK_PLACE+LAST_FALL);
  button(1); button(4); button(3);
  assert(!s.lastFall[0].cause && !tracking && s.waypoint[0]==17+21*W);
  assert(savegame() && openworld(base,3,1,1)==1 && !s.lastFall[0].cause);
  p->hurt=0; p->food=0; p->hp=1; s.tick=8099;
  act_tick((Cmd){.slot=-1});
  assert(down(0) && s.impact[0].cause==HUNGER);
  assert(s.lastFall[0].cause==HUNGER && s.lastFall[0].z==66);
  puts("PASS retained last fall, return route, clear marker, independent waypoint and new cause");
  closeworld();
  puts("PASS miss, glass, cooldown, knockback, drill finish, protected trader, saved defeat and explicit respawn");
}
static void outfit_tests(const char *base) {
  assert(openworld(base,4,1,1701)==0);
  Player *p=self();
  openpage(PLAY);
  p->pos=v(64.5f,18.01f,63.5f); p->pitch=-.3f;
  button(3);
  assert(page==TALK && speaker==10 && dealCount>=3);
  snap(base,"outfitter");
  int deal=deal_id(speaker,offer(s.crit+10,BUSH));
  command(p,BARTER,deal^(1<<21));
  assert(!p->inv[SAND] && p->inv[BUSH]==4);
  while(cur<dealCount-1 && deals[cur]!=deal) button(12);
  button(0);
  assert(p->inv[SAND]==3 && p->inv[BUSH]==2);
  button(1);
  p->inv[WOOL]=2; p->inv[ROSE]=2; p->inv[ROCK]=1;
  command(p,CRAFT,5);
  button(2); button(2);
  assert(page==GEAR);
  for(int j=0;j<3;j++) button(12);
  button(0);
  assert(s.fitted[0]==HEADLAMP && p->inv[LAMP]==1 && p->inv[GLASS]==5);
  button(0);
  assert(p->inv[LAMP]==1 && p->inv[GLASS]==5);
  button(12); button(0);
  assert(s.fitted[0]==3 && !p->inv[WOOL] && !p->inv[ROSE]);
  snap(base,"gear");
  button(3);
  assert(page==STYLE && !cur);
  button(11); button(0);
  assert(!s.outfit[0] && cur==MARINER);
  button(11); button(0);
  assert(!s.outfit[0] && cur==7);
  snap(base,"outfit-locked");
  button(12);
  button(12); button(12); button(0);
  assert(s.outfit[0]==1 && !s.outfit[1]);
  snap(base,"outfit");
  button(10); button(10); button(10);
  snap(base,"outfit-turn");
  button(1);
  assert(page==GEAR && cur==4);
  button(1);
  assert(savegame() && openworld(base,4,1,1)==1 && s.fitted[0]==3 && !s.fitted[1] && s.outfit[0]==1);
  p->pos=v(64.5f,13,87.5f);
  float y=p->pos.y;
  act_tick((Cmd){.slot=-1,.bits=JUMP});
  assert(p->pos.y>y+.2f);
  assert(offer(s.crit+8,LEAF).product==LOG && offer(s.crit+9,SAND).product==GLASS);
  for(int i=8;i<=9;i++) {
    p->pos=add(s.crit[i].pos,v(0,0,2.42f));
    p->pitch=-.21f; p->yaw=0; p->ttl=0;
    snap(base,i==8 ? "ivy" : "kio");
    button(3);
    assert(page==TALK && speaker==i);
    snap(base,i==8 ? "ivy-trade" : "kio-trade");
    button(1);
  }
  closeworld();
  puts("PASS contextual trades, stale price rejection, gear recipe, no double charge, fins and reload");
}
// Earn the fourth route after the story ends, without supplying items,
// teleporting to a shrine or changing the victory flag.
static void keeper(const char *base) {
  front();
  slot=1;
  button(0); button(10);
  assert(page==CREATE && !occupied && slot==10);
  choose_row(entries()-1);
  complete_island(base);
  resume_island();
  assert(self()->fly && s.seals==3 && !self()->inv[BOARD]);
  act_tick((Cmd){.slot=0,.bits=FLY});
  recall_camp();
  visit_shrine(WEIR);
  assert(s.seals==4 && s.won && badges()==6 && !self()->deaths);
  checkpoint();
  for (int i=0;i<4;i++) {
    button(4);
    for(int j=i;j<4;j++) button(9);
    assert(selectedPlace==i);
    button(3);
    assert(page==PLAY && fl(self()->pos.x)==px[i] && !blocked(self()->pos));
    assert(boon(i));
  }
  checkpoint();
  assert(s.seals==4 && fl(self()->pos.x)==px[3]);
  button(2); button(2); button(3);
  assert(page==STYLE && has_line(&s));
  button(11); assert(cur==CONDUCTOR && !outfit_ready(cur));
  button(0); assert(!s.outfit[0] && cur==CONDUCTOR);
  button(11); assert(cur==MARINER);
  for(int i=0;i<4;i++) {
    button(11); button(0);
    assert(s.outfit[0]==7-i);
    snap(base,(const char*[]){"cedar-suit","pearl-suit","echo-suit","frost-suit"}[i]);
  }
  button(1); button(1);
  leave_island();
  puts("PASS earned all four seals, free flight, four safe arrivals and reopened keeper world");
}
// Run the training challenge using the same maximum turn speeds as a
// stick at default sensitivity. No inventory, HP or terrain overrides.
static void ring_tick(Cmd cmd) {
  act_tick(cmd);
  ring_progress();
}
static void training_tests(const char *base) {
  front();
  assert(!training && !savefile[0]);
  slot=1; slotinfo();
  D before=preview_sum;
  button(2);
  assert(training && page==PLAY && !savefile[0] && !client && !arena.ticks);
  assert(victim(self(),4)==FIRST_WISP);
  snap(base,"ring");
  button(6); assert(arena.paused);
  button(0); assert(!arena.paused);
  for(int i=0;i<RING_TIME && !ring_over();i++) {
    int target=-1;
    float closest=999;
    Player *p=self();
    for(int j=FIRST_WISP;j<FIRST_WISP+6;j++) {
      Mob *m=s.crit+j;
      float d=dist(p->pos,m->pos);
      if (m->hp>0 && d<closest) { closest=d; target=j; }
    }
    Cmd c={.slot=-1};
    if (target>=0) {
      V d=add(add(s.crit[target].pos,v(0,.68f,0)),mul(eyes(p),-1));
      c.yaw=limit(remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI),-.075f,.075f);
      c.pit=limit(atan2f(d.y,hypotf(d.x,d.z))-p->pitch,-.06f,.06f);
      c.bits=DIG;
    }
    if (p->hp<7 && i%30==0) c.bits|=ACT;
    ring_tick(c);
    if (!i) assert(s.crit[FIRST_WISP].hp==2);
  }
  assert(arena.cleared==6 && !down(0) && bestRing==arena.ticks);
  snap(base,"ring-win");
  button(0);
  assert(!arena.ticks && arena.wave==1 && !arena.cleared);
  for(int j=0;j<30 && !arena.cleared;j++) ring_tick((Cmd){.slot=-1,.bits=DIG});
  assert(arena.cleared==1);
  ring_tick((Cmd){.slot=-1,.pit=-.28f,.bits=USE});
  assert(self()->inv[BOARD]==11);
  for(int j=0;j<22;j++) ring_tick((Cmd){.slot=-1,.bits=DIG});
  assert(self()->inv[BOARD]==12);
  // The normal 1,300-tick reappearance must not reopen a cleared gate.
  s.crit[FIRST_WISP].wait=1;
  ring_tick((Cmd){.slot=-1});
  assert(!s.crit[FIRST_WISP].hp && arena.cleared==1);
  button(6); button(1);
  assert(page==TITLE && !training && !savefile[0] && !dirty);
  button(2);
  for(int j=0;j<RING_TIME && !ring_over();j++) ring_tick((Cmd){.slot=-1,.bits=j ? 0 : DIG});
  assert(down(0) && ring_over() && !savefile[0]);
  button(1);
  slotinfo();
  assert(page==TITLE && !training && before==preview_sum);
  puts("PASS training win, retry, plank cover, mining, exit, defeat and unchanged island");
}
static void merged_input(void) {
  generate(1701,0);
  memset(in,0,sizeof in);
  Player *p=s.p+1;
  p->active=1;
  space_arrival(1);
  assert(!overlaps(p->pos,person,self()->pos,person));
  p->ground=1;
  p->pitch=-1.f;
  merge(in+1,(Cmd){.slot=-1,.bits=DIG|WISP_ONLY});
  merge(in+1,(Cmd){.slot=-1});
  assert(in[1].bits&WISP_ONLY);
  step();
  assert(!p->mine && !in[1].bits);
  merge(in+1,(Cmd){.slot=-1,.bits=DIG|JUMP});
  merge(in+1,(Cmd){.slot=-1});
  step();
  assert(p->vy>0 && p->mine==1 && !in[1].bits);
  step();
  assert(!p->mine && !in[1].bits);
  p->hurt=0; p->hp=1;
  damage(p,2,FALL);
  assert(down(1) && !actor_collision(p->pos,person,NULL,NULL));
  assert(s.lastFall[1].cause==FALL && !s.lastFall[0].cause);
  V fallen=p->pos;
  space_arrival(1);
  assert(!dist(p->pos,fallen));
  int fd[2];
  assert(!socketpair(AF_UNIX,SOCK_STREAM,0,fd));
  setup(peers+1,fd[0]);
  peers[1].id=1;
  in[1]=(Cmd){.slot=1,.dz=1,.bits=DIG|JUMP};
  pump();
  assert(in[1].bits && in[1].dz==1);
  peers[1].controlsAt=peers[1].last=millis()-251;
  pump();
  assert(!in[1].bits && in[1].slot==-1 && !in[1].dz && peers[1].fd>=0);
  close(fd[1]); pump();
  assert(peers[1].fd==-1 && !p->active);
  puts("PASS shared arrivals, coalesced trigger and jump, downed guest clearance and stalled cable");
  // A host can have one last state on the way when the guest leaves.
  // Closing with unread bytes used to reset the handheld's local relay.
  assert(!socketpair(AF_UNIX,SOCK_STREAM,0,fd));
  setup(peers,fd[0]);
  client=joined=1;
  assert(write(fd[1],&s,sizeof s)==sizeof s);
  assert(!shutdown(fd[1],SHUT_WR));
  netreset();
  char end;
  assert(read(fd[1],&end,1)==0);
  close(fd[1]);
  assert(!client && !joined && !neterr && peers[0].fd<0);
  puts("PASS graceful guest exit with an unread host update");
}
static void jump_tests(void) {
  generate(6,1);
  Player *p=self();
  for(int i=0;i<M;i++) s.crit[i].hp=0;
  for (int x=60;x<70;x++) for(int z=60;z<70;z++)
    for(int y=15;y<25;y++) put(x,y,z,y<18 && z>=64 ? ROCK : AIR);
  for(int trial=0;trial<2;trial++) {
    p->pos=v(64.5f,18.01f,64.5f);
    p->ground=1; p->vy=0;
    s.jump[0]=(JumpWindow){0};
    for(int j=0;j<12 && p->ground;j++) player(p,(Cmd){.dz=1});
    assert(!p->ground && p->vy<0);
    for(int j=0;j<(trial ? 4 : 1);j++) player(p,(Cmd){0});
    player(p,(Cmd){.bits=JUMP});
    if (!trial) {
      assert(p->vy>.22f && !s.jump[0].grace);
      float start=p->vy;
      for(int j=0;j<6;j++) player(p,(Cmd){.bits=JUMP});
      assert(p->vy<start-.11f);
    } else assert(p->vy<0);
  }
  p->pos=v(66.5f,18.19f,66.5f); p->vy=-.1f;
  s.jump[0]=(JumpWindow){0};
  player(p,(Cmd){.bits=JUMP});
  assert(p->vy<0);
  player(p,(Cmd){0}); player(p,(Cmd){0});
  assert(p->vy>.22f && !s.jump[0].press);
  int media[]={STEPS,SEA};
  for(int i=0;i<LEN(media);i++) {
    put(66,18,66,media[i]);
    p->ground=1; p->pos.y=18.01f;
    player(p,(Cmd){.bits=JUMP});
    assert(fabsf(p->vy-.16f)<.001f && !s.jump[0].press && !s.jump[0].grace);
    player(p,(Cmd){.bits=DOWN});
    assert(p->vy<0);
  }
  put(67,18,66,BED);
  put(66,18,66,AIR);
  use(p,(Hit){.k=idx(67,18,66)});
  command(p,RECALL,0);
  assert(fl(p->pos.x)==64 && p->homeX==67);
  spawn(p);
  assert(fl(p->pos.x)==67 && fl(p->pos.y)==19);
  put(67,18,66,AIR);
  spawn(p);
  assert(fl(p->pos.x)==64 && !blocked(p->pos));
  puts("PASS late and early jump, expired input, no double jump, ladder, swim, recall and cot removal");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  control_tests();
  collisions();
  merged_input();
  jump_tests();
  disk_tests(argv[1]);
  recipes_test(argv[1]);
  landscapes(argv[1]);
  tour(argv[1]);
  parcels(argv[1]);
  combat(argv[1]);
  outfit_tests(argv[1]);
  keeper(argv[1]);
  training_tests(argv[1]);
}
