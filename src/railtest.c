// Replays use the real player tick and the same commands as both pads.
// The high platform isolates contact tests from random island scenery.
#define LW_BEFORE_UNDERWAY true
#define main lumen_entry
#include "main.c"
#undef main
static Cmd driver(int keys) { return (Cmd){.slot=-1,.op=DRIVE_CART,.item=keys}; }
static void local_tick(int keys) {
  in[me]=driver(keys);
  step();
  assert(valid(&s) && valid_line_blocks(&s,world));
}
static void capture_line(const char *name) {
  paint();
  grab(basepath,name);
  assert(!done);
}
static void rail_board(Player *p) {
  int i=p-s.p;
  player(p,(Cmd){.slot=-1,.op=BOARD_CART});
  assert(riding(i) && !terrain_overlap(p->pos,cartBody));
}
static void railway_yard(void) {
  generate(1701,1);
  openpage(PLAY); close_builder();
  s.railway.kind=CUSTOM_RAIL;
  for(int x=47;x<=59;x++) for(int z=38;z<=65;z++)
    for(int y=31;y<H;y++) put(x,y,z,y==31 ? ROCK : AIR);
  for(int z=41;z<=62;z++) put(51,32,z,z==60 ? SUN_RAIL : RAIL);
  for(int i=0;i<N;i++) in[i]=(Cmd){.slot=-1};
  self()->pos=v(51.5f,33,62.5f);
  self()->pitch=-.25f;
  self()->ground=1;
  refresh_sky();
  nc=0;
}
static void cart_faces(void) {
  railway_yard();
  Player *p=self();
  rail_board(p);
  Cart *c=s.railway.cart;
  int k=idx(52,34,62);
  for(int i=0;i<3;i++) {
    // On this bend, the cab just touches x=52 at the midpoint.
    c->enter=0;c->exit=1;
    put(52,34,62,((int[]){BRICK,SEA,GLASS})[i]);
    c->phase=CART_CENTER;
    p->pos=cart_pos(c);
    assert(valid(&s) && valid_line_blocks(&s,world) && !cart_obstacle(p,p->pos));
    c->phase++;
    p->pos=cart_pos(c);
    assert(valid(&s) && !valid_line_blocks(&s,world) && cart_obstacle(p,p->pos)==TRACK_BLOCKED);
    reverse_cart(c);
    assert(valid(&s) && !valid_line_blocks(&s,world));
  }
  put(52,34,62,AIR);
  put(51,33,62,SEA);
  assert(!valid_line_blocks(&s,world) && cart_obstacle(p,p->pos)==TRACK_BLOCKED);
  put(51,33,62,AIR);
  assert(valid_line_blocks(&s,world));
  assert(!cart_clear(v(W-.37f,33,10),W,(BlockRead){.blocks=world}));
  assert(!cart_clear(v(.37f,33,10),W,(BlockRead){.blocks=world}));
  // Same-tick support and headroom edits. Reject atomically if the last
  // write would enclose the rider, even if an earlier one was clear.
  c->enter=0;c->exit=1;c->phase=CART_CENTER+1;
  p->pos=cart_pos(c);
  s.p[1].active=1;
  s.p[1].pos=v(55.5f,32,62.5f);
  State boarded=s;
  D support=tie_index(c->tie,W);
  U *a=packet+16;
  a[0]=3;
  memcpy(a+1,&support,4);a[5]=RAIL;
  memcpy(a+6,&k,4);a[10]=AIR;
  memcpy(a+11,&k,4);a[15]=SEA;
  memcpy(a+16,&stamp,sizeof stamp);
  int n=16+sizeof stamp;
  n+=pack(a+n,(U *)&boarded,sizeof boarded);
  client=joined=me=1;
  stow_cart(0);
  put(51,32,62,AIR);
  assert(!handle(peers,3,a,n) && !riding(0) && !world[support] && !world[k]);
  a[10]=SEA;a[15]=AIR;
  assert(handle(peers,3,a,n) && riding(0) && world[support]==RAIL && valid_line_blocks(&s,world));
  assert(!memcmp(&s,&boarded,sizeof s));
  client=joined=me=0;
  puts("PASS exact bend clearance, water, edges, partial obstruction, boarding and repeated co-op edits applied atomically");
}
static void ride_motion(void) {
  railway_yard();
  Player *p=self();
  rail_board(p);
  Cart *c=s.railway.cart;
  poseFraction=1;
  animate_crew();
  assert(motion[0].aboard && motion[0].chassis.brake==1);
  int wraps=0,full=0;
  for(int j=0;j<36;j++) {
    Motion before=motion[0];
    local_tick(j ? CART_FAST : CART_GO|CART_FAST);
    State saved=s;
    animate_crew();
    Motion after=motion[0];
    poseFraction=.5f;
    Motion half=pose_at(0);
    assert(dist(half.pos,mul(add(p->pos,before.pos),.5f))<.0001f);
    float spin=remainderf(half.chassis.spin-before.chassis.spin,CART_SPIN);
    assert(spin>=0 && spin<=13);
    if(after.chassis.spin<before.chassis.spin) { assert(spin>0);wraps++; }
    if(c->speed==CART_TOP) { assert(spin==13);full++; }
    animate_crew();
    assert(!memcmp(&s,&saved,sizeof s) && !memcmp(motion,&after,sizeof after));
  }
  assert(wraps>2 && full>4 && !motion[0].chassis.brake);
  V pos=p->pos;
  for(int j=0;j<24;j++) {
    float yaw=motion[0].chassis.yaw;
    local_tick(j ? 0 : CART_FLIP);
    animate_crew();
    assert(!c->speed && dist(p->pos,pos)<.0001f);
    assert(fabsf(remainderf(pose_at(0).chassis.yaw-yaw,2*PI))<.091f);
  }
  assert(fabsf(remainderf(motion[0].chassis.yaw-PI,2*PI))<.001f && motion[0].chassis.brake==1);
  local_tick(CART_OFF);
  animate_crew();
  assert(!motion[0].aboard && !motion[0].speed);
  poseFraction=1;
  puts("PASS boosted cart poses and hub wrap, brake, gradual turn, no drift, dismount and unchanged simulation");
}

static void contact(void) {
  Player *p=self();
  for(int i=0;i<6;i++) {
    railway_yard();
    Cart *c=s.railway.cart;
    if(i==0) put(51,33,55,GLASS);
    if(i==1) put(51,34,55,BOARD);
    if(i==2) s.crit[0].pos=v(51.5f,33,55.5f);
    if(i==3) { s.p[1]=*p;s.p[1].pos=v(51.5f,33,55.5f); }
    if(i==4) { s.p[1]=*p;s.p[1].pos=v(51.5f,33,55.5f);rail_board(s.p+1); }
    if(i==5) put(51,32,55,AIR);
    rail_board(p);
    int top=0;
    for(int j=0;j<55;j++) {
      V from=p->pos;
      player(p,driver(CART_FAST|(!j?CART_GO:0)));
      top=max(top,c->speed);
      assert(dist(from,p->pos)<.412f && !terrain_overlap(p->pos,cartBody));
      assert(!actor_collision(p->pos,cartBody,p,NULL) && valid(&s));
    }
    assert(top==CART_TOP && p->pos.z>=56 && p->pos.z<=56.6f && !c->speed);
    assert(c->stuck==(i<2 ? TRACK_BLOCKED : i==5 ? TRACK_END : TRACK_BUSY));
    V from=p->pos;
    assert(dig_limit(s.p+1,tie_index(c->tie,W)));
    if(i<5) player(p,driver(CART_FLIP));
    assert(dist(from,p->pos)<.0001f && c->exit==2);
    for(int j=0;j<90;j++) player(p,driver(j?CART_FAST:CART_GO));
    assert(c->stuck==TRACK_END && !c->speed && fabsf(p->pos.z-62.5f)<.0001f);
    player(p,driver(CART_OFF));
    assert(!riding(0) && !blocked(p->pos));
  }
  railway_yard();
  p->pos.x=51.675f;
  put(52,34,62,BRICK);
  player(p,(Cmd){.slot=-1,.op=BOARD_CART});
  assert(!riding(0) && !blocked(p->pos));
  p->pos.x=51.5f;
  put(51,32,56,BELL_STOP);
  rail_board(p);
  for(int i=0;i<99;i++) player(p,driver((!i?CART_GO:0)|CART_FAST));
  assert(p->pos.z==56.5f && !s.railway.cart->speed);
  player(p,driver(CART_GO));
  assert(p->pos.z<56.5f);
  for(int j=0;j<8;j++) player(p,driver(CART_FAST));
  for(int j=0;j<7;j++) player(p,driver(j==0 ? CART_BRAKE : CART_FAST));
  assert(!s.railway.cart->speed);
  V from=p->pos;
  player(p,driver(CART_OFF));
  int k=idx(51,32,56);
  // A late throttle packet must never mine the block in front of us.
  Cmd old=driver(CART_GO|CART_FAST);
  old.bits=USE|DIG;
  player(p,old);
  assert(!riding(me) && !p->mine && !nc && dist(p->pos,from)<.001f && world[k]==BELL_STOP);
  puts("PASS powered sweeps against glass, ceiling, gap, grazer, pedestrian and cart, no restart on held throttle, late packet ignored");
}
static void corners(void) {
  railway_yard();
  Player *p=self();
  Cart *c=s.railway.cart;
  for(int i=0;i<4;i++) for(int j=0;j<4;j++) {
    if((i^j)==2) continue;
    int x=54,z=53;
    put(x,32,z,RAIL);
    for(int a=-1;a<=1;a++) for(int b=-1;b<=1;b++) {
      bool clear=(!a && !b) || (a==-railX[i] && b==-railZ[i]) || (a==railX[j] && b==railZ[j]);
      for(int h=33;h<=34;h++) put(x+a,h,z+b,clear ? AIR : ROCK);
    }
    *c=(Cart){.tie=paw_tile(x,33,z),.enter=i,.exit=j};
    for(int t=0;t<=CART_STEP;t++) {
      c->phase=t;
      p->pos=cart_pos(c);
      assert(!cart_obstacle(p,p->pos));
      reverse_cart(c);
      assert(dist(p->pos,cart_pos(c))<.00001f && !cart_obstacle(p,cart_pos(c)));
      reverse_cart(c);
      assert(c->phase==t && c->enter==i && c->exit==j);
    }
  }
  stow_cart(me);
  puts("PASS 12300 reversible curve positions, including inside walls next to both edges");
}

static int board_pixels(Lens l,V corner,int approach,int turn) {
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) depth[y][x]=100;
  bend_board(l,corner,approach,turn);
  int n=0;
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) n+=depth[y][x]<100;
  return n;
}
static void bend_clearance(void) {
  generate_world(1701,1,true);
  RailMap m=line_map(s.seed);
  for(int i=-1;i<=1;i+=2) for(int j=-1;j<=1;j+=2) {
    int x=i<0 ? m.west : m.east,z=j<0 ? m.north : m.fork;
    V corner=v(x+.5f,LINE_Y,z+.5f);
    D tie=paw_tile(x,LINE_Y,z);
    for(int a=0;a<2;a++) {
      int approach=a ? (i>0 ? 1 : 3) : (j>0 ? 2 : 0);
      int turn=a ? -i*j : i*j;
      assert(rail_outlets(tie,approach,true)==(1<<((approach+turn+4)&3)));
      Player cam={.pos=add(corner,v(-3*railX[approach],0,-3*railZ[approach])),.yaw=rail_angle(approach)};
      Lens l=lens(&cam);
      int k=idx(x+4*railX[approach],LINE_Y+1,z+4*railZ[approach]);
      int backing=world[k];
      int pixels=board_pixels(l,corner,approach,turn);
      if(pixels<751) fprintf(stderr,"Board (%d,%d) a%d %d pixels far %d wall %d\n",x,z,approach,pixels,farclip,backing);
      assert(pixels>750);
      world[k]=AIR;
      assert(!board_pixels(l,corner,approach,turn));
      world[k]=backing;
    }
  }
  puts("PASS every bend board indicates the chosen track from both approaches and removes with its supporting wall");
}
// Terrain rays alone cannot detect a bell or a gear hanging below a
// lintel. Compare the rider's actual silhouette against every opaque
// station part while the camera follows through the arch in both directions.
static void arch_clearance(void) {
  generate_world(1701,1,true);
  openpage(PLAY);
  RailMap m=line_map(s.seed);
  Player *p=self();
  Cart *c=s.railway.cart;
  static float rider[SH][SW];
  p->pos=v(LINE_X+.5f,LINE_Y,LINE_Z+.5f);
  *c=(Cart){.tie=paw_tile(LINE_X,LINE_Y,LINE_Z),.phase=CART_CENTER};
  for(int j=0;j<360;j++) {
    p->yaw=j*(PI/180);p->pitch=DRIVER_PITCH;
    Player cam;
    assert(shoulder_view(&cam,p) && dist(cam.pos,p->pos)>3.1f);
  }
  int samples=0;
  for(int i=0;i<LINE_GATES;i++) for(int d=0;d<=2;d+=2) {
    int x=line_x(m,i);
    for(int f=-16;f<=40;f++) {
      int along=(f+16)/8-2;
      *c=(Cart){.tie=paw_tile(x,LINE_Y,m.gate[i]+railZ[d]*along),
                .phase=(f+16)%8*128,.enter=d,.exit=d,.speed=320,.clock=200,
                .mail=f>=4 ? 1<<i : 0};
      p->pos=cart_pos(c);
      p->yaw=rail_angle(d);p->pitch=DRIVER_PITCH;
      s.tick+=3;
      Player cam;
      assert(shoulder_view(&cam,p));
      for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) depth[y][x]=100;
      explorer(&cam,p,0);
      memcpy(rider,depth,sizeof rider);
      rail_scene(&cam);
      int visible=0,covered=0;
      for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) if(rider[y][x]<100) {
        visible++;
        if(depth[y][x]<rider[y][x]) covered++;
      }
      if(covered) fprintf(stderr,"Signal %d direction %d phase %d hid %d of %d rider pixels\n",i,d,f,covered,visible);
      assert(visible>1000 && !covered);
      samples++;
    }
  }
  printf("PASS 360 degrees of depot clearance, %d chase views, no rider pixels obscured under any signal in either direction\n",samples);
}

static void way_back(void) {
  generate_world(1701,1,true);
  openpage(PLAY);
  RailMap m=line_map(s.seed);
  Player *p=self();
  Cart *c=s.railway.cart;
  for(int j=0;j<LINE_GATES;j++) {
    int x=line_x(m,j);
    for(int side=0;side<=2;side+=2) {
      p->pos=v(x+.5f,LINE_Y,m.gate[j]+.5f);
      p->ground=1;p->yaw=rail_angle(side);
      rail_board(p);
      for(int k=0;k<820;k++) {
        int key=CART_FAST|(!k ? CART_GO : 0);
        if(!c->turn) {
          RailSwitch pick=next_switch(c);
          if(pick.tie) assert(pick.suggested);
          key|=(int[]){0,CART_LEFT,CART_RIGHT,CART_AHEAD}[pick.suggested];
        }
        local_tick(key);
        if(!c->speed) break;
      }
      assert(at_depot(c->tie) && !c->clock && !c->speed && !s.railway.log->trips);
      local_tick(CART_OFF);
    }
    p->pos=v(x+.5f,LINE_Y,m.gate[j]+.5f);
    p->ground=1;p->yaw=0;
    tracking=0;
    button(4);assert(page==RAIL_BOOK);
    button(9);assert(page==PLAY && line_way_out());
    for(int k=0;by_line(p) && k<110;k++) {
      const LinePath *path=line_path(true);
      int start=line_start(path,p);
      assert(start>=0 && path->steps[start]>0);
      int next=path->next[start];
      assert(path->steps[next]+1==path->steps[start]);
      V q=path_square(next);
      if(!k) {
        look_at(add(q,v(0,1.16f,0)));
        needle=(RouteArrow){0};
        trail(p);
        assert(needle.active && strstr(needle.line,"TO EXIT"));
        if(!j) capture_line("way-home");
      }
      walk_to(q.x,q.z);
      await_ground();
      assert(!blocked(p->pos) && dist(p->pos,q)<.06f);
    }
    assert(mine_here(p)==mine_cell(LINE_X,FORK_Z-1));
    MinePlan *home=mine_plan(mine_here(p),WANT_EXIT);
    assert(home->count>3 && home->path[home->count-1]==mine_cell(MOUTH,59));
  }
  // A glass wall at the top must suppress the exit prompt, but not
  // the safe route back to the depot. Clear it and plan again.
  p->pos=v(LINE_X+.5f,LINE_Y,LINE_Z+.5f);
  put(LINE_X,FLOOR_Y,FORK_Z-1,GLASS);
  assert(line_start(line_path(true),p)<0 && line_start(line_path(false),p)>=0);
  put(LINE_X,FLOOR_Y,FORK_Z-1,AIR);
  assert(line_start(line_path(true),p)>=0);
  p->pos=v(LINE_X+.5f,LINE_Y,m.fork+.5f);p->yaw=0;
  rail_board(p);
  RailSwitch pick=next_switch(c);
  assert(pick.tie==c->tie && !pick.blocks);
  local_tick(CART_GO|CART_RIGHT);
  assert(c->exit==1 && !c->turn);
  local_tick(CART_OFF);
  tracking=0;
  puts("PASS free rides both ways from all stations, immediate switch, L1 walk out, blocked exit and return to Glowdeep");
}

static void approach_depot(bool photos) {
  assert(!riding(me) && has_line(&s));
  Player *p=self();
  approach_cave();
  if(photos) capture_line("mouth");
  walk_to(68.5f,50.5f);
  MinePlan *m=mine_plan(mine_here(p),WANT_DEPOT);
  assert(m->count>5 && m->path[m->count-1]==mine_cell(70,42));
  walk_to(68.5f,43.5f);
  walk_to(70.5f,43.5f);
  look_at(v(70.5f,6.1f,38.5f));
  if(photos) capture_line("stairs");
  walk_to(70.5f,36.5f);await_ground();
  assert(at_depot(track_under(p)) && !blocked(p->pos));
  if(photos) capture_line("depot");
}
static void rejoin_cart(void) {
  Cart old=s.railway.cart[0];
  Player who=*self();
  D tick=s.tick;
  assert(savegame() && remember_route());
  tracking=0;
  assert(openworld(basepath,slot,0,1)==1);
  restore_route(false);
  assert(committedHeader.magic==LIGHT_MAGIC && has_halls(&s) && riding(0) && !movedOnLoad && tracking==LINE_ROUTE);
  assert(!memcmp(&old,s.railway.cart,sizeof old) && tick==s.tick && !memcmp(&who,self(),sizeof who));
}
static int follow_route(bool check,bool fast) {
  RailLog log=*s.railway.log;
  Cart *c=s.railway.cart;
  bool reloaded=false;
  D ticks=0;
  int positions=0,boosts=0,inputs=0,delivered=0;
  for(int i=0;i<1400;i++) {
    int keys=fast ? CART_FAST : 0;
    if(i==0) keys|=CART_GO;
    if(!c->turn) {
      RailSwitch next=next_switch(c);
      if(next.tie) {
        assert(next.suggested);
        keys|=(int[]){0,CART_LEFT,CART_RIGHT,CART_AHEAD}[next.suggested];
        inputs++;
      }
    }
    V old=self()->pos;
    int charge=c->charge;
    local_tick(keys);
    if(c->charge>charge) boosts++;
    assert(dist(old,self()->pos)<.412f);
    assert(!terrain_overlap(self()->pos,cartBody));
    if(c->clock) assert(c->clock==++ticks);
    if(check && c->enter!=c->exit && !reloaded && c->mail && c->phase>100) {
      rejoin_cart();
      reloaded=true;
    }
    if(check && i==33) capture_line("wheels");
    if(check && c->mail && delivered!=c->mail) {
      delivered=c->mail;
      capture_line(three_count(delivered)==1 ? "first-drop" : three_count(delivered)==2 ? "middle-drop" : "last-drop");
    }
    positions++;
    if(!c->speed) break;
  }
  if(!at_depot(c->tie) || c->clock || !s.railway.log->best)
    printf("Run ended seed%u ticks%u %d turns at %d %d   %s\n",s.seed,ticks,inputs,c->tie&255,c->tie>>8&255,self()->note);
  assert(!c->speed && !c->clock && at_depot(c->tie) && !c->mail);
  assert(inputs==5 && boosts==4 && positions<1400 && (!check || (reloaded && delivered==7)));
  assert(s.railway.log->trips==log.trips+1 && s.railway.log->dispatches==7);
  int best=log.trips ? min((int)log.best,positions) : positions;
  assert(s.railway.log->best==(D)best && line_rating(best,s.seed)==s.railway.log->medals);
  return positions;
}
static void journey(void) {
  slot=1;mode=1;seed=1701;newLayout=newRules=hosting=0;
  openpage(CREATE);
  launch();
  assert(page==PLAY && has_line(&s) && !outfit_ready(CONDUCTOR));
  command(self(),DRESS,CONDUCTOR);
  assert(!s.outfit[0]);
  button(6);button(13);assert(page==RAIL_BOOK && !cur);
  capture_line("card");button(3);assert(cur==1);
  capture_line("plans");button(0);
  assert(tracking==LINE_ROUTE && page==PLAY);
  approach_depot(true);
  button(3);assert(next.op==BOARD_CART);
  act_tick(next);
  next=(Cmd){.slot=-1};
  assert(riding(0));
  capture_line("driver");
  button(6);button(2);assert(third && page==PLAY);
  capture_line("rider");
  button(4);assert(page==RAIL_BOOK);button(1);
  button(6);button(2);assert(!third);
  int cruise=follow_route(true,false);
  assert(outfit_ready(CONDUCTOR));
  capture_line("return-home");
  int fast=follow_route(false,true);
  assert(fast<cruise && s.railway.log->medals==3);
  rejoin_cart();
  capture_line("gold");
  button(4);capture_line("timetable");button(4);
  local_tick(CART_OFF);
  act_tick((Cmd){.op=DRESS,.slot=-1,.item=CONDUCTOR});
  assert(s.outfit[0]==CONDUCTOR && savegame() && openworld(basepath,slot,0,1)==1);
  assert(s.outfit[0]==CONDUCTOR && s.railway.log->trips==2 && s.railway.log->best==(D)fast);
  assert(at_depot(track_under(self())) && !riding(0));
  walk_to(70.5f,43.5f);walk_to(68.5f,43.5f);walk_to(68.5f,60.5f);
  assert(at_mine_exit(self()));
  closeworld();
  printf("PASS from camp on foot, two deliveries in %d and %d ticks, reload during curve, gold, conductor coat, route book and climb home\n",cruise,fast);
}
static Hit rail_ground(int x,int y,int z) {
  return (Hit){.k=idx(x,y-1,z),.prev=idx(x,y,z),.side=1};
}
static void rail_workshop(void) {
  front();slot=2;
  assert(!openworld(basepath,slot,1,1701));
  openpage(PLAY);
  Player *p=self();
  walk_to(64.5f,65.5f);
  look_at(v(64.5f,17.99f,68.5f));
  assert(savegame() && committedHeader.magic==SKY_MAGIC);
  D before=committedHeader.sum;
  button(6);button(13);assert(page==RAIL_BOOK && !has_line(&s));
  capture_line("old-island");
  button(2);assert(page==PLANS && cur==RAIL_TIE);
  button(12);assert(cur==RAIL_RUN);capture_line("five-rails");
  button(4);
  assert(page==PLAY && builder.on && pattern==RAIL_RUN && p->inv[BOARD]==16);
  Hit hit=aim(p);
  Plan b=plan_build(p,hit,pattern);
  if (b.error) printf("Run at %d %d %s\n",hit.k%W,hit.k/W%W,b.error);
  assert(!b.error && b.n==5 && b.cells[0]==idx(64,18,68));
  Cmd build={.slot=-1,.bits=USE|plan_bits(pattern,buildTurns)};
  act_tick(build);
  assert(builder.at==1 && p->inv[BOARD]==11 && nc==5 && strstr(p->note,"END BUILD"));
  for(int i=0;i<5;i++) assert(at(64,18,68+i)==RAIL);
  assert(s.railway.kind==CUSTOM_RAIL && valid(&s));
  button(13);act_tick((Cmd){.slot=-1});
  assert(!builder.at && p->inv[BOARD]==16 && nc==5 && at(64,18,68)==AIR);
  button(14);act_tick((Cmd){.slot=-1});
  assert(builder.at==1 && p->inv[BOARD]==11 && nc==5);
  assert(savegame() && committedHeader.magic==RAIL_MAGIC);
  char archive[690];
  snprintf(archive,sizeof archive,"%s.pre40-%08x",savefile,before);
  State old;
  assert(loadfile(archive,&old)==1 && !old.railway.kind && old.p[0].inv[BOARD]==16);
  button(4);assert(!builder.on);
  assert(openworld(basepath,slot,0,1)==1 && !badmain && !has_line(&s) && p->inv[BOARD]==11);
  walk_to(64.5f,68.5f);await_ground();
  assert(track_under(p));
  button(3);act_tick(next);next=(Cmd){.slot=-1};
  assert(riding(me) && !s.railway.cart->clock);
  for(int j=0;j<37;j++) local_tick(!j ? CART_GO : 0);
  assert(!s.railway.cart->speed && p->pos.z==72.5f && !line_complete(&s));
  local_tick(CART_OFF);
  capture_line("home-built");
  // A short extension follows the end face, even across open water.
  Hit h={.k=idx(64,18,72),.prev=idx(64,18,73),.side=2};
  p->pos=v(65.5f,18,71.5f);
  for(int j=73;j<=77;j++) for(int y=17;y<=21;y++) put(64,y,j,y==17 ? SEA : AIR);
  b=facing_plan(p,h,RAIL_RUN,0);
  assert(!b.error && b.n==5 && b.cells[4]==idx(64,18,77));
  assert(facing_plan(p,h,RAIL_RUN,2).error);
  put(64,20,75,GLASS);
  b=facing_plan(p,h,RAIL_RUN,0);
  assert(b.error && b.obstacle==idx(64,20,75)+1);
  put(64,20,75,AIR);
  assert(!p->inv[STAR]);
  b=facing_plan(p,h,RAIL_BOOST,0);
  assert(b.error && b.missing==STAR && b.shortage==1);
  use_pattern(p,h,RAIL_BOOST);
  assert(at(64,18,73)==AIR && p->inv[BOARD]==11);
  p->inv[STAR]=1;
  use_pattern(p,h,RAIL_BOOST);
  assert(at(64,18,73)==SUN_RAIL && !p->inv[STAR] && p->inv[BOARD]==10);
  h.k=h.prev;h.prev=idx(64,18,74);
  int lamps=p->inv[LAMP];
  use_pattern(p,h,RAIL_HALT);
  assert(at(64,18,74)==BELL_STOP && p->inv[LAMP]==lamps-1 && p->inv[BOARD]==9);
  Design d;Blueprint recipe;
  assert(!copy_design(v(64,18,68),v(64,18,74),&d));
  assert(d.n==7 && design_recipe(&d,&recipe) && recipe.cost[BOARD]==7 &&
         recipe.cost[STAR]==1 && recipe.cost[LAMP]==1);
  p->inv[STAR]=999;
  Hit target=rail_ground(64,19,73);
  for(int j=0;j<24;j++) mine(p,target);
  assert(at(64,18,73)==SUN_RAIL && p->inv[BOARD]==9);
  p->inv[STAR]=0;
  for(int j=0;j<32 && at(64,18,73);j++) mine(p,target);
  assert(at(64,18,73)==AIR && p->inv[BOARD]==10 && p->inv[STAR]==1);
  target=rail_ground(64,19,74);
  for(int j=0;j<32 && at(64,18,74);j++) mine(p,target);
  assert(at(64,18,74)==AIR && p->inv[BOARD]==11 && p->inv[LAMP]==lamps);
  closeworld();
  puts("PASS player-built railway, five-plank receipt, undo/redo, archive and reopen, free ride, overwater joins, roof, multi-part cost and full-pack salvage");
}
static void occupied_mine(void) {
  for(int wide=0;wide<2;wide++) {
    generate(1701,1);
    if(wide) assert(expand_world(5,0));
    // Two existing hollows in this seed. One gains a roof and the
    // other loses a floor during excavation.
    for(int k=0;k<2;k++) {
      V pos=k ? v(67.5f,6,11.5f) : v(58.5f,8,11.5f);
      assert(!blocked(pos) && solid(get(add(pos,v(0,-.1f,0)))));
      State t=s;
      t.crit[0].pos=pos;
      t.crit[0].hp=2;
      t.crit[0].wait=7;
      memcpy(work,world,SZ);
      assert(!restore_line(&t,work) && valid(&t));
      Mob *m=t.crit;
      assert(m->kind==1 && m->hp==2 && m->wait==7 && dist(m->pos,pos)>1);
      int base=idx(fl(m->pos.x),fl(m->pos.y),fl(m->pos.z));
      assert(open_pasture(work,base,W));
      int exits=0;
      for(int j=0;j<4;j++) exits+=open_pasture(work,base+railX[j]+W*railZ[j],W);
      assert(exits>=2);
      for(int kind=0;kind<4;kind++) {
        t=s;
        if(kind==0) t.p[0].pos=pos;
        if(kind==1) t.p[1].pos=pos;
        if(kind==2) {
          t.crit[0].pos=pos;
          t.herd[0]=(Bond){.order=STAYING,.name="RUBY"};
        }
        if(kind==3) t.crit[FERN].pos=pos;
        memcpy(work,world,SZ);
        assert(restore_line(&t,work) && !has_line(&t));
      }
    }
  }
  puts("PASS wild grazer to open pasture on both map widths, blocked by a player, offline guest, companion or Fern even above a removed floor");
}
static void migration(void) {
  front();
  slot=3;
  assert(!openworld(basepath,slot,1,1701));
  openpage(PLAY);
  int k=idx(94,33,47);
  assert(change(k,GLASS));
  assert(savegame());
  D saved=committedHeader.sum;
  closeworld();
  openpage(CREATE);
  assert(occupied && preview_sum==saved && !info.railway.kind);
  button(2);assert(page==COPY_SLOT && !copyLine);
  int target=destination;
  button(3);assert(copyLine);
  capture_line("upgrade");
  button(0);
  assert(page==CREATE && slot==target && has_line(&info));
  launch();assert(page==PLAY && has_line(&s) && world[k]==GLASS);
  assert(savegame() && committedHeader.magic==RAIL_MAGIC && valid_line_blocks(&s,world));
  assert(openworld(basepath,3,1,9)==1 && committedHeader.sum==saved);
  assert(!s.railway.kind && world[k]==GLASS);
  closeworld();
  assert(!copy_options(basepath,3,5,PRIMARY,saved,3,true));
  assert(openworld(basepath,5,1,9)==1 && W==256 && has_line(&s) && at(94,33,47)==GLASS);
  approach_depot(false);
  rail_board(self());local_tick(CART_GO|CART_LEFT);
  assert(valid_line_blocks(&s,world) && savegame());
  // Preserve a player's block in a tunnel that would be excavated,
  // including edits on a large island, even if the line upgrade fails.
  for(int i=0;i<2;i++) {
    assert(openworld(basepath,3,1,9)==1);
    if(i) assert(expand_world(5,0));
    assert(change(idx(LINE_X,LINE_Y,LINE_Z),GLASS));
    assert(savegame());
    D sum=committedHeader.sum;
    closeworld();
    const char *why=copy_options(basepath,3,6,PRIMARY,sum,0,true);
    assert(why && strstr(why,"EDITED") && empty_slot(basepath,6));
    assert(openworld(basepath,3,0,0)==1 && committedHeader.sum==sum);
    assert(!has_line(&s) && at(LINE_X,LINE_Y,LINE_Z)==GLASS);
    closeworld();
  }
  puts("PASS untouched copy and expanded copy open with depot, changed tunnels protected on both widths, original checksums retained");
}
static void safeguards(void) {
  generate_world(1701,0,true);openpage(PLAY);
  Player *p=self();
  p->pos=v(70.5f,4,36.5f);
  p->ground=1;
  p->yaw=0;
  int k=idx(70,3,36);
  assert(dig_limit(p,k) && !change(k,AIR) && !change(k+W*W,GLASS));
  assert(occupied_by(70,5,36) && occupied_by(70,7,41) && !change(idx(70,4,37),BRICK));
  int side=idx(71,3,34);
  assert(change(side,RAIL));
  rail_board(p);
  Cart *c=s.railway.cart;
  assert(next_switch(c).blocks==5);
  local_tick(CART_GO|CART_RIGHT);
  State invalid=s;
  invalid.railway.cart->phase=1025;assert(!valid(&invalid));
  invalid=s;invalid.p[0].pos.x+=.035f;assert(!valid(&invalid));
  invalid=s;invalid.railway.cart->enter=2;assert(!valid(&invalid));
  invalid=s;invalid.railway.cart->mail=1;assert(!valid(&invalid));
  invalid=s;invalid.railway.log->trips=1;assert(!valid(&invalid));
  invalid=s;invalid.outfit[0]=CONDUCTOR;assert(!valid(&invalid));
  invalid=s;invalid.railway.cart->tie=paw_tile(71,4,34);
  invalid.p[0].pos=cart_pos(invalid.railway.cart);assert(!valid(&invalid));
  memcpy(work,world,SZ);
  for(int j=0;j<3;j++) {
    work[k+j*W*W]=GLASS;
    assert(!valid_line_blocks(&s,work));work[k+j*W*W]=world[k+j*W*W];
  }
  for(int j=0;j<42;j++) local_tick(CART_FAST);
  assert(c->clock==43 && c->exit==1 && !c->turn && c->speed && p->pos.x>73);
  Cmd old=driver(CART_RIGHT|CART_GO);merge(&old,driver(CART_LEFT));merge(&old,driver(CART_FAST));
  assert(old.item==(CART_LEFT|CART_GO|CART_FAST));
  p->hp=1;p->hurt=0;p->food=0;
  s.tick=134;
  local_tick(0);
  assert(down(0) && !riding(0) && s.impact->cause==HUNGER && !s.railway.cart->clock);
  act_tick((Cmd){.slot=-1,.op=RESPAWN});
  assert(!riding(0) && !blocked(p->pos) && valid(&s));
  railway_yard();
  s.p[1]=*p;p->pos.x+=2;rail_board(s.p+1);
  s.p[1].active=0;
  assert(change(idx(51,32,62),AIR) && !riding(1) && valid(&s));
  puts("PASS public line, branch priority, latest queued turn, incoherent saves, tampered blocks, hunger defeat, respawn and abandoned siding");
}
int main(int argc,char **argv) {
  assert(argc==2 && !mkdir(argv[1],0700));
  for(int i=0;i<N;i++) peers[i].fd=-1;
  strcpy(basepath,argv[1]);
  textures();
  front();
  contact();
  cart_faces();
  ride_motion();
  corners();
  bend_clearance();
  arch_clearance();
  way_back();
  journey();
  rail_workshop();
  occupied_mine();
  migration();
  safeguards();
  closeworld();
  return 0;
}
