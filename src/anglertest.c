// Exercise whole trips through the ordinary tick, hit tests and disk
// encoder. Every write stays in the disposable directory from test.sh.
#define main lumenwild_entry
#include "main.c"
#undef main
static void picture(const char *name) { paint(); grab(basepath,name); }
static void wait_line(int timer) {
  while(s.anglers[me].timer>timer) act_tick((Cmd){.slot=-1});
  assert(s.anglers[me].timer==timer);
}
static void reel(int when,int kind,bool gold) {
  int score=self()->score, stock=basket(&s,me,kind);
  wait_line(when);
  assert(s.tides.bag[me].line==kind && great_catch(when)==gold);
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(!s.anglers[me].timer && !s.tides.bag[me].line && self()->score==score+(gold ? 24 : 12));
  assert(basket(&s,me,kind)==stock+1 && s.tides.best[kind] && s.tides.landed[kind]);
  assert(valid(&s));
}
static void cast_at(int kind) {
  Player *p=self();
  Place pt=fishing_spot(kind);
  int top=kind>=LOCAL_FISH ? SEA_LINE : 18;
  assert(pt.name && in_season(kind));
  Hit h=look_at(v(pt.x+.5f,top,pt.z+.5f));
  int k=cast_cell(p,h);
  if (k!=idx(pt.x,top-1,pt.z))
    printf("From %.2f %.2f %.2f, %s target %d %d got %d, hit %d\n",
           p->pos.x,p->pos.y,p->pos.z,pt.name,pt.x,pt.z,k,h.k);
  assert(k==idx(pt.x,top-1,pt.z));
  int bait=p->inv[BEAN];
  button(3); assert(page==TIDE_LOG && log_kind(cur)==kind && tide.tank<0);
  button(1); assert(page==PLAY);
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(p->inv[BEAN]==bait-(!lure() && s.mode!=2));
  assert(s.anglers[0].timer>REEL_TICKS && s.anglers[0].cell==k && s.tides.bag[0].line==kind);
}
static void island_route(void) {
  front();
  assert(!openworld(basepath,1,1,1701));
  openpage(PLAY);
  Player *p=self();
  pier_walk();
  // Reading the log and taking the waypoint must not upgrade the file.
  act_tick((Cmd){.slot=0,.op=MARK,.item=355});
  button(6); button(4); assert(page==TIDE_LOG && !cur);
  button(9); assert(cur==3); button(10); button(14); assert(cur==1);
  button(3); assert(tide.tips); picture("rewards"); button(1); assert(!tide.tips);
  picture("leafskip");
  D before=digest((U*)pixels,sizeof pixels);
  button(14);paint();button(13);paint(); assert(digest((U*)pixels,sizeof pixels)==before);
  button(2); assert(page==PLAY && tracking==TRACK_PLACE+FISH_ROUTE+LEAFSKIP);
  button(4);assert(page==MAP && selectedPlace==FISH_ROUTE+LEAFSKIP);
  picture("leaf-route");button(3);assert(page==TIDE_LOG && cur==1);
  button(1);assert(page==MAP && selectedPlace==FISH_ROUTE+LEAFSKIP);
  button(3);button(0);assert(page==PLAY && p->slot==6 && p->belt[0]==BOARD);
  assert(pin_column(&s,0)==355 && savegame() && committedHeader.magic==SKY_MAGIC);
  assert(remember_route());tracking=0;restore_route(false);
  assert(tracking==TRACK_PLACE+FISH_ROUTE+LEAFSKIP);
  Head early=committedHeader;
  assert(!outfit_ready(MARINER));
  cast_at(SUNFIN);
  wait_line(REEL_TICKS); picture("bite-first");
  wait_line(1); picture("bite-last"); reel(1,SUNFIN,false);
  assert(p->inv[BEAN]==1 && !s.tides.gold && savegame() && committedHeader.magic==TIDE_MAGIC);
  char path[700];snprintf(path,sizeof path,"%s.pre37-%08x",savefile,early.sum);
  State old;
  assert(loadfile(path,&old)==1 && !tide_count(&old) && !old.anglers[0].fish);
  walk_to(63.36f,83.4f);
  cast_at(LEAFSKIP);
  wait_line(GOLD_TICK);
  picture("bonus");
  assert(savegame() && openworld(basepath,1,1,0)==1 && !badmain);
  assert(!p->inv[BEAN] && gold_width()==4);
  reel(GOLD_TICK-4,LEAFSKIP,true);
  assert(s.tides.bag[0].recent==((LEAFSKIP+1)|LAND_GOLD) && s.tides.bag[0].length==s.tides.best[LEAFSKIP]);
  assert(s.tides.gold==(1<<LEAFSKIP) && gold_width()==8 && !lure());
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=12});
  assert(p->inv[BEAN]==4);
  walk_to(65.63f,83.4f);
  cast_at(GLASSRAY);reel(GOLD_TICK+8,GLASSRAY,true);
  assert(lure() && !outfit_ready(MARINER) && p->inv[BEAN]==3);
  // Let the normal clock take Haven into night. No changes to the sun,
  // terrain, fish counts or the player's position during this journey.
  for(int j=0;j<DAY && !in_season(MOON_EEL);j++) act_tick((Cmd){.slot=-1});
  walk_to(64.5f,83.4f);
  assert(in_season(MOON_EEL) && !in_season(SUNFIN));
  cast_at(MOON_EEL);reel(45,MOON_EEL,false); assert(p->inv[BEAN]==3);
  assert(tide_count(&s)==4 && outfit_ready(MARINER));
  button(2);button(2);button(3);button(11);
  assert(page==STYLE && cur==MARINER);button(0);picture("mariner");
  assert(s.outfit[0]==MARINER);
  button(1);button(1);assert(page==PLAY);
  cast_at(MOON_EEL);reel(32,MOON_EEL,true);
  walk_to(64.5f,80.4f);
  look_at(v(63.5f,18.5f,79.5f));
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(p->inv[FOOD]==2 && basket(&s,0,MOON_EEL)==1 && s.anglers[0].fish==4);
  command(p,STORE,BEAN); // No vault nearby, so the three real seeds stay put.
  assert(p->inv[BEAN]==3);
  assert(savegame() && openworld(basepath,1,1,0)==1 && valid(&s) && s.outfit[0]==MARINER);
  closeworld();
  puts("PASS natural Haven pier, waypoint, old save archive, 4 habitats, first and last tick, bonus, free lure, Mariner and supper");
}
static void outer_fish(void) {
  int seen=0;
  for(int i=1;i<=GEOLOGIES;i++) {
    front(); slot=i+1;
    assert(!openworld(basepath,slot,1,7017+i));
    assert(expand_world(i,0));openpage(PLAY);
    assert(log_length()==7);
    act_tick((Cmd){.slot=6,.op=CRAFT,.item=12});
    for(int j=0;j<SHORES;j++) {
      int kind=log_kind(LOCAL_FISH+j);
      button(6);button(4);assert(page==TIDE_LOG);
      while(cur!=j+LOCAL_FISH) button(14);
      button(2);assert(tracking==TRACK_PLACE+FISH_ROUTE+kind);
      button(4);assert(selectedPlace==FISH_ROUTE+kind);paint();
      button(7);assert(page==CROSSINGS && ticket==j+1);
      button(1);assert(page==MAP);button(1);assert(page==PLAY);
      act_tick((Cmd){.slot=-1,.op=FERRY,.item=j+1});
      assert(coast_at(self()->pos)==j);
      walk_to(shore_x(j,64,9)+.5f,shore_z(j,64,9)+.5f);
      assert(catch_shore(kind)==j && fish_on_chart(&s,kind));
      cast_at(kind);reel(GOLD_TICK,kind,true);
      seen|=1<<(kind-LOCAL_FISH);
      tracking=0;
    }
    assert(tide_count(&s)==3 && s.anglers[0].fish==3 && lure());
    assert(savegame() && s.hollow.built && committedHeader.magic==MOON_MAGIC && openworld(basepath,slot,1,0)==1 && !badmain);
    assert(tide_count(&s)==3 && valid(&s));
    closeworld();
  }
  assert(seen==(1<<THEMES)-1);
  puts("PASS all 18 ferries, 6 remote species across shuffled layouts, active compass, Atlas SEL+L1, gold and reload");
}
static void tank_trip(void) {
  front();
  slot=1;
  assert(openworld(basepath,1,1,1)==1 && tide_count(&s)==4);
  openpage(PLAY);
  Player *p=self();
  // Use the previous catches, plus a supply of sand for this fixture.
  p->inv[SAND]=3;p->inv[ROCK]=1;
  act_tick((Cmd){.slot=1,.op=CRAFT,.item=5});
  assert(p->inv[GLASS]==6);
  act_tick((Cmd){.slot=-1,.op=RECALL});
  walk_to(64.5f,69.75f);
  build_active();
  int k=idx(64,19,67),base=k-W*W;
  stack_on(64,18,67,LAMP); stack_on(64,19,67,GLASS);
  assert(tank_glass(k) && tank_index(k)<0 && builder.at==2);
  builder.on=false;
  assert(look_at(v(64.5f,19.5f,67.5f)).k==k && can_tend(p,aim(p)));
  button(3);assert(page==TIDE_LOG && tide.tank==k && tide.old<0);
  button(2);assert(page==TIDE_LOG && notice[0] && s.anglers[0].fish==4);
  while (log_kind(cur)!=GLASSRAY) button(14);
  picture("new-tank");
  button(0);
  assert(page==PLAY && !builder.used && !builder.at && tank_fish(k)==GLASSRAY && !basket(&s,0,GLASSRAY));
  build_active();
  rewind_build(p,false); assert(tank_block(k) && tank_block(base));
  builder.on=false;
  assert(s.anglers[0].fish==3 && dig_limit(p,k) && dig_limit(p,base));
  for(int i=0;i<19;i++) act_tick((Cmd){.slot=-1,.bits=DIG});
  assert(!p->mine && tank_fish(k)==GLASSRAY && tank_glass(k));
  picture("ray-in-glass");
  button(3);while (log_kind(cur)!=LEAFSKIP) button(14);
  picture("swap");button(0);
  assert(tank_fish(k)==LEAFSKIP && basket(&s,0,GLASSRAY)==1 && !basket(&s,0,LEAFSKIP));
  button(3);button(2);
  assert(tank_fish(k)<0 && !tank_block(k) && !dig_limit(p,k) && !dig_limit(p,base));
  assert(basket(&s,0,LEAFSKIP)==1 && s.anglers[0].fish==4);
  button(3);
  while(log_kind(cur)!=MOON_EEL) button(13);
  button(0);assert(tank_fish(k)==MOON_EEL && s.anglers[0].fish==3);
  Design d;
  assert(!copy_design(v(64,18,67),v(64,19,67),&d) && d.n==2);
  Hit h=look_at(v(62.5f,17.99f,67.5f));
  assert(h.prev==idx(62,18,67));
  build_active();
  act_tick((Cmd){.slot=-1,.bits=USE|PERSONAL_PLAN,.surface=design_surface(h),.design=d});
  assert(tank_glass(k-2) && tank_fish(k-2)<0 && tank_fish(k)==MOON_EEL && builder.at==1);
  assert(s.anglers[0].fish==3);
  close_builder();
  command(p,STORE,BEAN);
  put(65,18,69,CHEST);
  command(p,STORE,BEAN);
  assert(!p->inv[BEAN] && s.vault[BEAN]==3);
  command(p,EQUIP,BEAN);assert(p->belt[p->slot]==BEAN && !p->inv[BEAN] && stocked(BEAN));
  Hit dirt=look_at(v(63.5f,17.99f,69.5f));
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(world[dirt.prev]==AIR && !p->inv[BEAN]); // A lure cannot create crops.
  assert(savegame() && openworld(basepath,1,1,0)==1 && tank_fish(k)==MOON_EEL && valid_tanks(&s,world));
  D check=committedHeader.sum;
  assert(copy_slot_as(basepath,1,8,PRIMARY,check,1)); // Open slots are locked.
  closeworld();
  assert(!copy_slot_as(basepath,1,8,PRIMARY,check,1));
  assert(openworld(basepath,8,1,1)==1 && W==256 && valid(&s));
  k=idx(64,19,67);
  assert(tank_fish(k)==MOON_EEL && tank_fish(k-2)<0 && valid_tanks(&s,world) && basket(&s,0,GLASSRAY)==1);
  assert(look_at(v(64.5f,19.4f,67.5f)).k==k);
  button(3);button(2);assert(tank_fish(k)<0 && basket(&s,0,MOON_EEL)==1);
  harvest(64,19,67,.5f);harvest(64,18,67,.5f);
  assert(savegame() && openworld(basepath,1,1,0)==1 && W==128 && tank_fish(idx(64,19,67))==MOON_EEL);
  closeworld();
  puts("PASS lantern and glass through builder, swap, undo and mining guards, unoccupied duplicate, no free crops, wide copy, independent original");
}

static int updates(U *out,const State *t,int k) {
  *out++=2;
  D top=k,bottom=k-W*W;
  memcpy(out,&top,4);out[4]=GLASS;
  memcpy(out+5,&bottom,4);out[9]=LAMP;
  SaveStamp data={0};
  memcpy(out+10,&data,sizeof data);
  int n=11+sizeof data;
  return n+pack(out+10+sizeof data,(const U*)t,sizeof *t);
}
static void tank_crew(void) {
  front();slot=1;
  assert(openworld(basepath,1,1,0)==1);
  openpage(PLAY);pinnedRecipe=-1;
  Player *p=self(),*guest=p+1;
  int k=idx(64,19,67);
  assert(tank_fish(k)==MOON_EEL);
  p->pos=v(64.5f,18,69.5f);
  p->yaw=p->pitch=0;
  guest->active=1;
  guest->pos=v(66.5f,18,67.5f);
  guest->yaw=-PI*.5f;guest->pitch=0;
  assert(can_tend(p,aim(p)) && can_tend(guest,aim(guest)));
  Cmd take={.slot=-1,.op=TEND_TANK,.item=tank_request(k,MOON_EEL,-1)};
  Peer remote={.id=1};
  in[0]=take;
  assert(handle(&remote,2,(U *)&take,BASIC_CMD));
  step();
  assert(tank_fish(k)==-1 && basket(&s,0,MOON_EEL)==1 && !s.anglers[1].fish);
  // Stale UI stays open if a fellow player claims it before A.
  command(p,TEND_TANK,tank_request(k,-1,MOON_EEL));
  button(3);assert(page==TIDE_LOG && tide.old==MOON_EEL);
  command(guest,take.op,take.item);
  button(0);assert(page==TIDE_LOG && notice[0] && stale_tank() && !tank_block(k));
  button(1);assert(page==PLAY);
  assert(!basket(&s,0,MOON_EEL) && basket(&s,1,MOON_EEL)==1);
  // When both players try to stock the tank, only one basket is billed.
  Cmd deposit={.slot=-1,.op=TEND_TANK,.item=tank_request(k,-1,MOON_EEL)};
  in[0]=(Cmd){.slot=-1,.op=TEND_TANK,.item=tank_request(k,-1,LEAFSKIP)};
  assert(handle(&remote,2,(U *)&deposit,BASIC_CMD));
  step();
  assert(tank_fish(k)==LEAFSKIP && basket(&s,1,MOON_EEL)==1 && !basket(&s,0,LEAFSKIP));
  // A full basket still permits a trade. It cannot take a 100th fish.
  keep_fish(1,SUNFIN,98);
  command(guest,TEND_TANK,tank_request(k,LEAFSKIP,-1));
  assert(tank_fish(k)==LEAFSKIP && s.anglers[1].fish==99);
  command(guest,TEND_TANK,tank_request(k,LEAFSKIP,MOON_EEL));
  assert(tank_fish(k)==MOON_EEL && basket(&s,1,LEAFSKIP)==1 && s.anglers[1].fish==99);
  keep_fish(1,SUNFIN,-98);
  int sand=idx(65,19,67);
  put(65,19,67,BLOCK);
  command(guest,take.op,take.item);
  assert(tank_fish(k)==MOON_EEL && !basket(&s,1,MOON_EEL));
  put(65,19,67,AIR);
  Tides data=s.tides;
  command(guest,TEND_TANK,-1);
  command(guest,TEND_TANK,tank_request(k,MOON_EEL,15-1));
  command(guest,TEND_TANK,tank_request(k+1,MOON_EEL,LEAFSKIP));
  command(guest,TEND_TANK,tank_request(k,MOON_EEL,GLASSRAY));
  assert(!memcmp(&s.tides,&data,sizeof data) && !world[sand] && valid(&s));
  // Both terrain changes and occupant in a single packet. Validate all
  // three before publishing anything, even if malformed input arrives.
  State t=s,snapshot=s;
  U *update=packet+16;
  int n=updates(update,&t,k);
  client=joined=1;me=1;
  put(64,18,67,AIR);put(64,19,67,AIR);s.tides.tank[0]=0;
  update[10]=ROCK;
  assert(!handle(peers,3,update,n) && !world[k] && !world[k-W*W] && !s.tides.tank[0]);
  update[10]=LAMP;
  assert(handle(peers,3,update,n) && valid_tanks(&s,world) && !memcmp(&s,&snapshot,sizeof s));
  t.tides.tank[1]=t.tides.tank[0];assert(!valid(&t));t=s;
  t.tides.bag[1].other[0]=2;assert(!valid(&t));t=s;
  // Moving fish across seats or through a tank may neither duplicate a
  // catch nor turn a small fish into a gold one.
  t.anglers[1].fish=99;
  t.tides.bag[1].other[MOON_EEL-1]=98;
  assert(basket(&t,1,SUNFIN)>=0 && !valid(&t));t=s;
  t.tides.gold|=1<<LEAFSKIP;
  t.tides.best[LEAFSKIP]=shoal[LEAFSKIP].small;
  assert(!valid(&t));t=s;
  t.tides.bag[1].line=MOON_EEL;assert(!valid(&t));t=s;
  t.tides.best[0]=255;assert(!valid(&t));t=s;
  t.tides.tank[0]=(15u<<TANK_SHIFT)|k;assert(!valid(&t));t=s;
  t.tides.tank[0]=k;assert(!valid(&t));t=s;
  t.tides.tank[0]=(1<<TANK_SHIFT)|TANK_CELL;assert(!valid(&t));t=s;
  t.tides.bag[0].recent=LAND_GOLD;assert(!valid(&t));t=s;
  t.tides.bag[0].length=199;assert(!valid(&t));t=s;
  t.tides.gold|=1<<14;assert(!valid(&t));
  assert(!crew_copy(9));
  me=0;joined=client=0;closeworld();
  assert(openworld(basepath,9,1,0)==1 && basket(&s,0,LEAFSKIP)==1 && !basket(&s,1,LEAFSKIP));
  assert(tank_fish(k)==MOON_EEL && !s.p[1].active);
  closeworld();
  puts("PASS competing deposits and withdrawals, stale guest, full swap, blocked glass, wire rollback, invalid records and guest copy");
}
static void tank_limit(void) {
  front();
  assert(!openworld(basepath,10,2,11551) && expand_world_kind(1,0,true,false));
  s.anglers[0].fish=99;
  assert(savegame() && committedHeader.magic==HARBOR_MAGIC);
  D old=committedHeader.sum;
  assert(openworld(basepath,10,2,0)==1 && basket(&s,0,SUNFIN)==99);
  Player *p=self();
  p->pitch=p->yaw=0;
  for(int i=0;i<=TANK_LIMIT;i++) {
    int x=50+2*i;
    put(x,38,76,LAMP);put(x,39,76,GLASS);
    int k=idx(x,39,76);
    p->pos=v(x+.5f,38,78.5f);
    command(p,TEND_TANK,tank_request(k,-1,SUNFIN));
    assert(tank_fish(k)==(i<TANK_LIMIT ? SUNFIN : -1));
    assert(s.anglers[0].fish==99-min(i+1,TANK_LIMIT));
  }
  assert(valid(&s) && valid_tanks(&s,world) && savegame() && committedHeader.magic==TIDE_MAGIC);
  char path[700];snprintf(path,sizeof path,"%s.pre37-%08x",savefile,old);
  State t;assert(loadfile(path,&t)==1 && basket(&t,0,SUNFIN)==99 && !t.tides.tank[0]);
  int size=snapshot(0);
  U *ptr=packet+16;
  t=s;t.tides.tank[0]+=W;memcpy(ptr,&t,sizeof t);
  assert(!decode(ptr,size-16,NULL,MAGIC) && valid_tanks(&s,world));
  assert(openworld(basepath,10,2,0)==1 && s.anglers[0].fish==83);
  assert(valid_tanks(&s,world) && !tide_count(&s));
  closeworld();
  puts("PASS 16 aquariums, creative consumes real fish, 99 legacy Sunfin, v13 archive, v14 reload and corrupt glass rejection");
}
// Compare all four edges of the glass, animated occupants and plants
// near the split line. Vary projection, pitch, texture depth and ambient
// light. A different row owner cannot move the outline by even one pixel.
static void display_wall(void) {
  enum { VIEWS=48 };
  D rgb[VIEWS],z[VIEWS];
  generate(1701,1);
  openpage(PLAY);
  Player *p=self();
  for(int i=0;i<TANK_LIMIT;i++) {
    int x=60+i%8,y=18+2*(i/8),kind=i%LOCAL_FISH;
    int k=idx(x,y+1,66);
    put(x,y,66,LAMP);
    put(x,y+1,66,GLASS);
    s.tides.tank[i]=k|((kind+1)<<TANK_SHIFT);
    s.tides.best[kind]=shoal[kind].large;
    s.tides.landed[kind]++;
  }
  refresh_sky();
  assert(valid(&s) && valid_tanks(&s,world));
  for (int pass=0;pass<2;pass++) {
    if(pass) { start_worker(); assert(worker); }
    for (int n=0;n<VIEWS;n++) {
      hd=(n/2)%2;
      set_projection((float[]){195,97,280}[(n/4)%3]);
      s.tick=(n&1 ? 8100 : 1800)+n;
      p->pos=v(64.5f,18,68.5f+(n/12)*1.4f);
      p->yaw=.21f*sinf(n*.63f);
      p->pitch=.1f+.21f*cosf(n*.73f);
      view(p);
      D a=digest((const U*)pixels,sizeof pixels),b=digest((const U*)depth,sizeof depth);
      if (!pass) { rgb[n]=a; z[n]=b; }
      else assert(a==rgb[n] && b==z[n] && !rowJob && !actorStep);
    }
  }
  stop_worker();
  hd=0;
  set_projection(195);
  puts("PASS 48 identical color and depth images with 16 aquariums, wide and zoomed views, day and night in both detail levels");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();island_route();outer_fish();tank_trip();tank_crew();tank_limit();display_wall();
  return 0;
}
