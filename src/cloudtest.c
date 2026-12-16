// Save upgrades and the ways a player can leave a course, intentionally
// or accidentally. All writes go to new slots in a temporary profile.
#define main lumenwild_entry
#include "main.c"
#undef main
static void old_coast(void) {
  slot=1;
  assert(!openworld(basepath,slot,0,905411));
  assert(expand_world_kind(1,LONG_DAYS,false,false));
  assert(!harbors() && W==256);
  strcpy(s.name,"SKYWATCH");
  s.p[1].inv[BRICK]=83;
  s.book.best[STUDY_JAY]=67;
  s.far.visits=3;
  s.far.trials[1]=3;
  s.far.drums[1]=7;
  s.vault[TILES]=59;
  int first=hash(s.seed)%4+1;
  Tile q=port_center(0,first);
  put(q.x+1,41,q.z-4,ROSE);
  assert(valid(&s) && savegame() && committedHeader.magic==NAME_MAGIC);
  D originalSum=committedHeader.sum,hashBefore=digest(world,SZ);
  char path[680];
  strcpy(path,savefile);
  // An entirely occupied sky refuses the upgrade without changing the
  // source, even when the first two sites would have been fine.
  for(int i=1;i<=4;i++) {
    Tile q=port_center(2,i);
    put(q.x,46,q.z,BOARD);
  }
  D painted=digest(world,SZ);
  State untouched=s;
  assert(!raise_ports(&s,world) && !memcmp(&s,&untouched,sizeof s) && digest(world,SZ)==painted);
  assert(savegame());
  D full=committedHeader.sum;
  closeworld();
  assert(copy_slot_as(basepath,1,2,PRIMARY,full,COPY_PORTS) && empty_slot(basepath,2));
  assert(!copy_slot(basepath,1,2,BACKUP,originalSum));
  assert(openworld(basepath,2,0,0)==1 && !harbors() && digest(world,SZ)==hashBefore);
  strcpy(path,savefile);
  closeworld();
  front();
  slot=2;
  button(0);
  assert(page==CREATE && occupied==PRIMARY && !info.cloud.site[0]);
  button(2); button(2);
  assert(page==COPY_SLOT && copyLayout==COPY_PORTS);
  int to=destination;
  paint(); grab(basepath,"add");
  button(2); assert(!copyLayout && empty_slot(basepath,to));
  button(2); button(0);
  assert(page==CREATE && slot==to && info.cloud.site[0] && info.cloud.site[0]!=first);
  button(0);
  assert(page==PLAY && harbors() && committedHeader.magic==HARBOR_MAGIC);
  assert(at(q.x+1,41,q.z-4)==ROSE && s.p[1].inv[BRICK]==83 && s.book.best[STUDY_JAY]==67 &&
         s.vault[TILES]==59 && s.far.trials[1]==3 && s.far.drums[1]==7 && !strcmp(s.name,"SKYWATCH"));
  State source;
  assert(loadfile(path,&source)==1 && !source.cloud.site[0] && digest(work,SZ)==hashBefore);
  Head head;
  memcpy(&head,packet,sizeof head);
  assert(head.magic==NAME_MAGIC && head.sum==originalSum);
  for(int k=0;k<SZ;k++) if(world[k]!=work[k])
    assert(work[k]==AIR && port_of(&s,k%W,k/(W*W),k/W%W)>=0);
  puts("PASS v12 wide copy via selector, occupied alternate and full sky, complete source and all prior blocks preserved");
}
static D deck_digest(int i) {
  Tile c=cloud_center(i);
  D sum=19;
  for(int y=KEEL;y<H;y++) for(int z=-13;z<=13;z++)
    sum=sum*31+digest(&world[idx(c.x-13,y,c.z+z)],27);
  return sum;
}
static void choices(void) {
  Player *p=self();
  V home=p->pos;
  for(int k=-2;k<=SHORES+2;k++) {
    command(p,SKY_TRIP,k);
    assert(!aloft(me) && dist(p->pos,home)==0);
  }
  button(4); button(7);
  assert(page==CROSSINGS);
  while(ticket!=1) button(14);
  key(SDL_SCANCODE_TAB);
  assert(page==PORT_LOG && cur==0);
  button(0);
  assert(page==PORT_LOG && notice[0] && !aloft(me));
  button(14); button(14); button(1);
  assert(page==CROSSINGS && ticket==3);
  button(8); button(14);
  assert(page==PORT_LOG && cur==0);
  button(2);
  assert(page==PLAY && coast_at(p->pos)==0 && pilot_talk(p)==0 && guide_aim(p)<0);
  V dock=p->pos,guide=s.cloud.guide[0].pos;
  assert(player_contact(p,guide) && actor_collision(guide,person,p,NULL));
  assert(occupied_by(fl(guide.x),16,fl(guide.z)));
  look_at(add(guide,v(0,1.3f,0)));
  bool touched=false;
  for(int k=0;k<42;k++) {
    act_tick((Cmd){.slot=-1,.dz=1,.bits=DIG});
    if(guide_aim(p)==0 && dist(guide,p->pos)<.94f) touched=true;
    assert(!blocked(p->pos) && !overlaps(p->pos,person,guide,body(&s.cloud.guide[0])));
  }
  assert(touched && guide_aim(p)<0);
  look_at(add(guide,v(0,1.35f,0)));
  assert(s.cloud.guide[0].hp==3 && dist(dock,p->pos)>1 && guide_aim(p)==0);
  button(3); assert(page==PORT_LOG);
  button(0); assert(page==PLAY && aloft(me) && valid(&s));
  D blocks=deck_digest(0);
  int food=p->food,hp=p->hp;
  for (int j=0;j<184;j++) act_tick((Cmd){.slot=-1,.bits=DIG|FLY|ACT,.op=FERRY,.item=2});
  assert(deck_digest(0)==blocks && !p->fly && p->hp==hp && p->food==food && aloft(me));
  button(4); assert(page==PORT_LOG);
  button(1); assert(page==PLAY && s.cloud.run[me].time>=184);
  button(3); button(2);
  assert(page==PLAY && !s.cloud.run[me].time && aloft(me));
  button(6); assert(page==PAUSED);
  paint(); grab(basepath,"pause");
  button(8); button(7); button(9); button(3);
  assert(page==PAUSED && !builder.on);
  cur=4; button(0);
  if (aloft(me)) act_tick(next);
  next=(Cmd){.slot=-1};
  assert(page==PLAY && !aloft(me) && near_port(p->pos) && valid(&s));
  puts("PASS desktop and pad harbor preview, actual pilot contact and protection, retry, cancel, menu restrictions and pier return");
}
static void voyage(int island) {
  Player *p=self();
  command(p,FERRY,island+1);
  assert(!aloft(0) && coast_at(p->pos)==island && can_board(p,island));
  command(p,SKY_TRIP,island+1);
  assert(aloft(0) && valid(&s));
}
static void safety(void) {
  Player *p=self();
  voyage(1);
  Tile c=cloud_center(1);
  CloudRun *r=s.cloud.run;
  p->yaw=0;
  // Fall in a gap away from the ladders. Swim to the ladder on the
  // north side of the starting pad, climb it and walk back onto the deck.
  for(int j=0;j<16;j++) act_tick((Cmd){.slot=-1,.dx=1});
  for(int j=0;j<30;j++) act_tick((Cmd){.slot=-1});
  assert(get(p->pos)==SEA && p->pos.y<34.1f);
  for(int j=0;j<15;j++) act_tick((Cmd){.slot=-1,.dz=1});
  for(int j=0;j<23 && get(p->pos)!=STEPS;j++) act_tick((Cmd){.slot=-1,.dx=-1});
  assert(get(p->pos)==STEPS);
  for(int j=0;j<38;j++) act_tick((Cmd){.slot=-1,.bits=JUMP,.dz=j>15 ? -1 : 0});
  assert(p->pos.y>=35.99f && !blocked(p->pos));
  assert(r->marks==0 && valid(&s));
  // Test recovery of a damaged position, including the case where
  // every arrival pad is blocked. This should never move a valid save.
  put(fl(p->pos.x),fl(p->pos.y),fl(p->pos.z),BLOCK);
  assert(clear_arrival(0) && aloft(me) && !blocked(p->pos) && valid(&s));
  for(int z=9;z<=11;z++) for(int x=-3;x<=3;x++) put(c.x+x,36,c.z+z,BLOCK);
  assert(clear_arrival(0) && !aloft(me) && near_port(p->pos) && !blocked(p->pos) && valid(&s));
  closeworld();
  generate(140,2);
  assert(expand_world(2,0));
  p->fly=1;
  voyage(0);
  assert(r->flying && !p->fly);
  c=cloud_center(0);
  p->pos=v(c.x+.5f,33,c.z+.5f);
  assert(!blocked(p->pos) && get(eyes(p))==SEA);
  for(int j=0;j<360;j++) act_tick((Cmd){.bits=DOWN,.slot=-1});
  assert(r->strikes==1 && !r->breath && p->pos.y>=38.99f && p->hp==10 && r->time==360 && course_time(r)==420);
  s.hunt.won=s.hunt.entered=1<<PEARL;
  s.hunt.best[PEARL]=1032;
  p->pos=v(c.x+.5f,33,c.z+.5f);
  for(int j=0;j<390;j++) act_tick((Cmd){.bits=DOWN,.slot=-1});
  assert(r->strikes==1 && !r->breath && get(eyes(p))==SEA);
  command(p,SKY_TRIP,0);
  assert(!aloft(0) && p->fly && near_port(p->pos));
  puts("PASS missed jump and ladder recovery, obstructed save, occupied launch, raft rescue, breathing relic, flight restored");
}

static void guest_run(void) {
  slot=4;
  D seed=2002;
  while(ice_layout(seed)) seed++;
  assert(!openworld(basepath,slot,1,seed) && expand_world(1,FAIR_SKIES));
  voyage(2);
  Player *a=self(),*b=s.p+1;
  b->active=1;
  command(b,FERRY,3); command(b,SKY_TRIP,3);
  assert(skating(0) && skating(1) && dist(a->pos,b->pos)==4);
  CloudRun *host=s.cloud.run,*guest=host+1;
  Tile c=cloud_center(2);
  a->pos=deck_point(c,(Tile){-4,4},36);
  b->pos=deck_point(c,(Tile){0,8},36);
  in[0]=(Cmd){.slot=-1,.dx=1};
  // Even if a D-pad edge is combined with a following packet, the
  // guest must not enter the square already reserved by the host.
  in[1]=(Cmd){.slot=-1,.bits=1<<20};
  merge(in+1,(Cmd){.slot=-1});
  assert(in[1].bits&SKATE_KEYS);
  step();
  assert(host->slide==2 && !guest->slide && strstr(b->note,"BUSY") && !(in[1].bits&SKATE_KEYS));
  in[0]=(Cmd){.slot=-1};
  for(int n=0;n<51;n++) {
    step();
    assert(!overlaps(a->pos,person,b->pos,person) && valid(&s));
  }
  assert(host->marks==4 && !guest->marks && !host->slide);
  in[1]=(Cmd){.slot=-1,.bits=1<<20};
  step();
  assert(guest->slide==1);
  s.cloud.best[0]=401; s.cloud.won=1;
  s.cloud.spent[0]=46; s.cloud.spent[1]=9;
  State copy=s;
  switch_owner(&copy,1);
  assert(copy.cloud.run[0].slide==1 && copy.cloud.run[1].marks==4 && copy.cloud.spent[0]==9 && valid(&copy));
  assert(savegame());
  me=1;
  assert(!crew_copy(5));
  me=0;
  assert(openworld(basepath,5,0,0)==1 && valid(&s));
  assert(host->slide==1 && guest->marks==4 && !s.p[1].active && s.cloud.spent[0]==9);
  for(int n=0;n<18;n++) step();
  assert(host->slide==0 && !blocked(a->pos) && a->pos.z==c.z+4.5f);
  b->pos=a->pos;
  b->active=1;
  space_arrival(1);
  assert(skating(1) && guest->marks==4 && valid(&s) && dist(b->pos,a->pos)>=4);
  // Force an outside visitor into the lane after departure. The mover
  // has to return to its old square and stay on the grid.
  b->active=0;
  V startPos=a->pos;
  act_tick((Cmd){.slot=-1,.dx=-1});
  s.p[2].pos=add(startPos,v(-2,0,0));
  s.p[2].active=1;
  for(int n=0;n<30;n++) {
    step();
    assert(!overlaps(a->pos,person,s.p[2].pos,person) && valid(&s));
  }
  assert(!host->slide && !host->returning && !dist(a->pos,startPos));
  s.p[2].active=0;
  copy=s;
  copy.cloud.run[0].slide=5; assert(!valid(&copy));
  copy=s; copy.cloud.run[0].marks=7; assert(!valid(&copy));
  copy=s; copy.p[0].pos.x+=.5f; assert(!valid(&copy));
  copy=s; copy.cloud.guide[0].a=INFINITY; assert(!valid(&copy));
  copy=s; copy.cloud.won=3; assert(!valid(&copy));
  copy=s; copy.cloud.site[1]=0; assert(!valid(&copy));
  closeworld();
  puts("PASS simultaneous lane reservation, merged D-pad tap, guest take-home save, mid-slide restart, rebound and malformed state");
}
static void travel_gifts(void) {
  generate(1337,0);
  assert(expand_world(1,0));
  Player *p=self();
  for(int z=72;z<85;z++) for(int x=75;x<=80;x++) {
    put(x,31,z,ROCK);
    for(int y=32;y<H;y++) put(x,y,z,z==76 && y<36 ? BRICK : AIR);
  }
  refresh_sky();
  p->pos=v(77.5f,32,78.5f);
  p->ground=1; p->yaw=p->pitch=0;
  act_tick((Cmd){.slot=-1,.bits=JUMP});
  act_tick((Cmd){.slot=-1,.bits=WINDSTEP});
  assert(!s.cloud.spent[0] && !s.cloud.gust[0]);
  s.cloud.won=1; s.cloud.best[0]=192;
  in[0]=(Cmd){.slot=-1,.bits=WINDSTEP};
  merge(in,(Cmd){.slot=-1});
  step();
  assert(s.cloud.spent[0]==65 && s.cloud.gust[0]==8);
  for(int j=0;j<28;j++) {
    act_tick((Cmd){.slot=-1,.bits=WINDSTEP,.dz=1});
    assert(!blocked(p->pos) && p->pos.z>=77+person.radius && s.cloud.spent[0]==64-j);
  }
  assert(p->ground && !can_call_ferry(p));
  s.cloud.won=3; s.cloud.best[1]=631;
  p->pos.y=45; p->ground=0; p->hurt=0; p->vy=-.62f;
  int hp=p->hp;
  for(int j=0;j<35;j++) act_tick((Cmd){.slot=-1});
  assert(p->hp==hp && p->ground && !can_call_ferry(p));
  s.cloud.won=7; s.cloud.best[2]=371;
  assert(can_call_ferry(p));
  put(77,39,fl(p->pos.z),ROCK);
  assert(!can_call_ferry(p));
  put(77,39,fl(p->pos.z),AIR); refresh_sky();
  assert(can_call_ferry(p));
  command(p,FERRY,3);
  assert(coast_at(p->pos)==2 && valid(&s));
  puts("PASS airborne unlock, collision during dash, cooldown, featherfall and ferry cover checks");
}

static void overhead_render(void) {
  openpage(PLAY);
  int seen=0;
  start_worker();
  for(int seed=1;seen!=255;seed++) {
    int bit=1<<ice_layout(seed);
    if(seen&bit) continue;
    seen|=bit;
    generate(seed,0);
    assert(expand_world(1,0));
    voyage(2);
    for(int j=0;j<6;j++) {
      s.tick=(int[]){1196,3530,6010,9113,10090,4040}[j];
      hd=j%2; farclip=j==3 ? 16 : j==4 ? 56 : 36;
      s.fitted[0]=j==2 || j==4 ? HEADLAMP : 0;
      s.p[1].active=0;
      paint(); assert(rink.ready && focal==195);
      if(j>=2 && j<=4) s.tick+=49;
      in[0]=(Cmd){.slot=-1,.dx=1};
      step();
      s.p[1].active=1;
      s.p[1].pos=deck_point(cloud_center(2),(Tile){0,-8},36);
      paint();
      D a=digest((const U *)pixels,sizeof pixels);
      D b=digest((const U *)depth,sizeof depth);
      rink.ready=false;
      paint();
      assert(focal==195 && a==digest((const U *)pixels,sizeof pixels) && b==digest((const U *)depth,sizeof depth));
    }
  }
  stop_worker();
  hd=0; farclip=36;
  puts("PASS same pixels and depth with and without the ice cache, all 8 layouts, 2 detail levels, lamp, guest, day and night");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<490 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures(); front();
  old_coast();
  choices();
  safety();
  guest_run();
  travel_gifts();
  overhead_render();
  assert(!done);
  return 0;
}
