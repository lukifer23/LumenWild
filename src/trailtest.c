// Terrain guidance never injects movement. This pilot reads the same
// turn needle as the player and sends ordinary stick commands through step.
#define main lumenwild_entry
#include "main.c"
#undef main
static void fresh_path(int seed) {
  generate_world(seed,1,true);
  openpage(PLAY);
  tracking=0;
  for(int i=0;i<36 && !self()->ground;i++) act_tick((Cmd){.slot=-1});
  assert(self()->ground);
}
static int solve(V from,WalkGoal goal) {
  int updates=0,state;
  do {
    state=walk_query(from,goal,WALK_PLAY);
    assert(++updates<=1+(WALK_NODES+WALK_PLAY-1)/WALK_PLAY);
  } while(state==WALK_SEARCH);
  if(state==WALK_READY) {
    assert(walkRoute.steps[walkRoute.at]==walk_origin(from) && walkRoute.count<=WALK_LENGTH);
    assert(walk_arrived(walkRoute.steps[walkRoute.count-1],goal));
    for(int i=walkRoute.at;i<walkRoute.count;i++) {
      D q=walkRoute.steps[i];
      assert(!blocked(paw_center(q)));
      if(i==walkRoute.at) continue;
      D a=walkRoute.steps[i-1];
      int dx=(int)(q&255)-(int)(a&255),dz=(int)(q>>8&255)-(int)(a>>8&255);
      assert(abs(dx)+abs(dz)==1 && walk_neighbor(a,dx,dz)==q);
    }
  }
  return state;
}
static WalkGoal test_goal(int n) {
  Place pt=place(n);assert(pt.name);
  return atlas_goal(n,pt);
}
static void follow_path(WalkGoal goal) {
  Player *p=self();
  V target=v(goal.x+.5f,goal.y,goal.z+.5f);
  assert(solve(p->pos,goal)==WALK_READY);
  int timeout=20*walkRoute.count+200;
  while(!walk_arrived(walk_origin(p->pos),goal)) {
    assert(--timeout>0);
    needle=(RouteArrow){0};
    WalkCue cue=walk_toward(p,target,goal.reach);
    if(walkRoute.state==WALK_SEARCH) continue;
    assert(needle.active && needle.guided && needle.angle==cue.turn);
    V q=walk_aim(p->pos);
    float amount=limit(hypotf(q.x-p->pos.x,q.z-p->pos.z)/.131f,0,1);
    act_tick((Cmd){.slot=-1,.dx=sinf(needle.angle)*amount,.dz=cosf(needle.angle)*amount});
    assert(!blocked(p->pos) && !p->deaths && p->hp>0);
  }
}
static void places_and_pilot(void) {
  int routes=0,driven=0;
  for(int j=0;j<32;j++) {
    fresh_path(hash(3+j)%1000000);
    Player *p=self();
    D state=digest((const U*)&s,sizeof s),land=digest(world,SZ),edits=terrainRevision;
    for(int i=0;i<17;i++) {
      int k=s.parcel[i%4];
      WalkGoal goal=i<4 ? test_goal(i) :
        i<8 ? (WalkGoal){k%W,k/(W*W),k/W%W,1} :
        i<13 ? test_goal(CAVES+i-8) : test_goal(FISH_ROUTE+i-13);
      assert(solve(p->pos,goal)==WALK_READY);
      if(goal.reach==WALK_CAST) {
        Player pose=*p;
        pose.pos=paw_center(walkRoute.steps[walkRoute.count-1]);
        pose.slot=6;
        V v0=v(goal.x+.5f,goal.y-.03f,goal.z+.5f);
        V ray=add(v0,mul(eyes(&pose),-1));
        pose.yaw=atan2f(ray.x,-ray.z);pose.pitch=atan2f(ray.y,hypotf(ray.x,ray.z));
        assert(cast_cell(&pose,aim(&pose))==idx(goal.x,goal.y-1,goal.z));
      }
      routes++;
    }
    assert(digest((const U*)&s,sizeof s)==state && digest(world,SZ)==land && terrainRevision==edits);
  }
  for(int i=0;i<18;i++) {
    fresh_path(i<9 ? 1701 : 31601);
    follow_path(test_goal(i%9<4 ? i%9 : CAVES+i%9-4));
    driven++;
  }
  printf("PASS %d unassisted ground routes and casts, %d complete stick walks with player contacts\n",routes,driven);
}
static void narrow_passage(void) {
  fresh_path(3129);
  int y=38;
  V from=v(8.5f,y,10.5f);
  WalkGoal goal={18,y,10,0};
  // A suspended boardwalk and a narrow tunnel under it.
  for(int x=8;x<=18;x++) for(int z=9;z<=11;z++) {
    for(int a=y-6;a<=y+3;a++) put(x,a,z,AIR);
    if(z==10) { put(x,y-1,z,BOARD);put(x,y-4,z,BLOCK); }
  }
  assert(walk_query(from,goal,1)==WALK_SEARCH && walkSearch.size<=5);
  assert(solve(from,goal)==WALK_READY && walkRoute.count==11);
  WalkGoal below={18,y-3,10,0};
  assert(solve(from,below)==WALK_BLOCKED);
  assert(solve(v(8.5f,y-3,10.5f),below)==WALK_READY);
  assert(solve(from,goal)==WALK_READY);
  D first=walkRoute.origin;
  put(24,39,24,BLOOM);
  assert(walk_query(paw_center(walkRoute.steps[3]),goal,1)==WALK_READY &&
         walkRoute.at==3 && walkRoute.origin==first);
  // A door closed behind us cannot be followed in reverse later.
  put(10,y,10,DOOR);put(10,y+1,10,DOOR_TOP);
  assert(solve(v(11.5f,y,10.5f),goal)==WALK_READY);
  assert(solve(from,goal)==WALK_BLOCKED);
  put(10,y,10,OPEN_DOOR);put(10,y+1,10,OPEN_TOP);
  assert(solve(from,goal)==WALK_READY);
  put(14,y,10,SEA);
  assert(solve(from,goal)==WALK_BLOCKED && !walk_origin(v(14.5f,y,10.5f)));
  put(14,y,10,BOARD);put(13,y+2,10,BLOCK);
  assert(solve(from,goal)==WALK_BLOCKED);
  put(13,y+2,10,AIR);
  assert(solve(from,goal)==WALK_READY);
  put(14,y+1,10,BLOCK);
  for(int x=13;x<=15;x++) put(x,y-1,11,BOARD);
  assert(walk_query(from,goal,1)==WALK_SEARCH);
  assert(solve(from,goal)==WALK_READY && walkRoute.count==13);
  for(int i=0;i<walkRoute.count;i++) assert(walkRoute.steps[i]!=paw_id(14,y,10));
  // Edge case: an in-progress search sees a new obstruction behind
  // its frontier. A stale final path must never be presented for a frame.
  walkRoute.state=WALK_IDLE;
  assert(walk_query(from,goal,5)==WALK_SEARCH);
  put(9,y,10,BLOCK);put(9,y+1,10,BLOCK);
  assert(solve(from,goal)==WALK_BLOCKED);
  assert(solve(from,(WalkGoal){W,0,0,0})==WALK_IDLE);
  assert(solve(v(-1,10,5),goal)==WALK_IDLE);
  puts("PASS separate floors, low ceiling, water, doors, reverse, detour and mid-search construction");
}
static void pass_an_actor(void) {
  fresh_path(8031);
  V origin=v(10.5f,37,10.5f),middle=v(13.5f,37,10.5f);
  WalkGoal goal={17,37,10,0};
  for(int x=10;x<=17;x++) for(int z=10;z<=11;z++) {
    for(int y=34;y<=40;y++) put(x,y,z,y==36 ? BOARD : AIR);
  }
  assert(solve(origin,goal)==WALK_READY && walkRoute.count==8);
  s.p[1]=*self();s.p[1].pos=middle;s.p[1].active=1;
  s.tick+=8;
  assert(solve(origin,goal)==WALK_READY && walkRoute.count==10);
  for(int j=0;j<walkRoute.count;j++)
    assert(!actor_collision(paw_center(walkRoute.steps[j]),person,self(),NULL));
  s.p[1].active=0;
  walkRoute.state=WALK_IDLE;
  s.crit[6].pos=middle;
  assert(solve(origin,goal)==WALK_READY && walkRoute.count==10);
  // A moving farmer in a single-width passage doesn't poison its
  // connectivity cache once the farmer steps aside.
  put(13,36,11,AIR);
  assert(solve(origin,goal)==WALK_READY && walkRoute.count==8);
  s.crit[6].pos=v(13.5f,37,14.5f);
  assert(solve(origin,goal)==WALK_READY && walkRoute.count==8);
  puts("PASS guided detour for a visiting player and a farmer, single-file waiting and release");
}
// Begin at the landing with offset cuts in the salt. Exercise both
// directions with real stick and use commands, no movement shortcuts.
static void hollow_pilot(int i) {
  Player *p=self();
  tracking=HOLLOW_ROUTE+i;
  assert(chart_destination()==task_route(i,SALT));
  follow_path(test_goal(chart_destination()));
  Hit h=look_at(v(shore_x(i,64,100)+.5f,10.5f,shore_z(i,64,100)+.5f));
  assert(h.k==shore_cell(i,64,10,100) && world[h.k]==LENS);
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(moon_ready(&s,i*3));
  for(int id=i*3;id<i*3+3;id++) {
    assert(tracking==HOLLOW_ROUTE+i && next_floor(i)==id);
    WalkGoal goal=test_goal(chart_destination());
    assert(goal.y==6 && goal.x==shore_x(i,moon_center(id),113) &&
           goal.z==shore_z(i,moon_center(id),113));
    follow_path(goal);
    assert(near_moon(p->pos)==id);
    freeze=0;button(3);assert(page==MOON_BOARD);
    for(int m=0;m<moonMaps[id].par;m++) {
      button(3);button(0);
      assert(next.op==MOON_PLAY);
      act_tick(next);next=(Cmd){.slot=-1};
      for(int j=0;j<MOON_SLIDE_TICKS;j++) act_tick((Cmd){.slot=-1});
    }
    assert(s.hollow.game[id].best==moonMaps[id].par);
    button(2);assert(page==PLAY);
  }
  assert(wings(&s)==i+1 && tracking==TRACK_PLACE+CAMP);
  follow_path(boarding_goal(p->pos));
  assert(!p->deaths && p->hp==10 && can_call_ferry(p));
  tracking=0;
}
static void outer_isles(void) {
  for(int n=0;n<GEOLOGIES;n++) {
    fresh_path(10495+hash(n)%100000);
    assert(expand_world(1+n,0));
    Player *p=self();
    for(int i=0;i<SHORES;i++) {
      act_tick((Cmd){.slot=-1,.op=FERRY,.item=i+1});
      V q=p->pos;
      assert(coast_at(q)==i && near_port(q));
      for(int t=0;t<TASKS;t++) assert(solve(q,test_goal(task_route(i,t)))==WALK_READY);
      assert(solve(q,test_goal(LOCAL_FISH+FISH_ROUTE+coast_kind(1+n,i)))==WALK_READY);
      for(int d=86;d<=93;d+=7) {
        WalkGoal wall=test_goal(task_route(i,SALT));
        assert(wall.x==shore_x(i,64,d) && wall.z==shore_z(i,64,d));
        assert(solve(q,wall)==WALK_READY);
        int y=20-(d-72)/2;
        // Vary the opening as well as the physical orientation of the shore.
        for(int h=0;h<3;h++) put(shore_x(i,63+i,d),y+h,shore_z(i,63+i,d),AIR);
      }
      WalkGoal lens=test_goal(task_route(i,SALT));
      assert(lens.x==shore_x(i,64,100) && lens.z==shore_z(i,64,100));
      assert(solve(q,lens)==WALK_READY);
      hollow_pilot(i);
      if(!n) follow_path(test_goal(task_route(i,CLIMB)));
      if(!n) follow_path(test_goal(task_route(i,TOWER)));
    }
  }
  puts("PASS 54 gold floors using actual route lights, 18 lens pickups, each offset salt tunnel climbed back to the ferry");
  puts("PASS all six layouts, three orientations, upper spiral, open and sealed mines, shore casts and docks");
}
// Follow each transition as a player would. A direct needle is only a
// cue to interact: the actual use ray and inventory still decide success.
static void approach_court(int i,int k) {
  Player *p=self();
  for(int t=0;t<560;t++) {
    prepare_hud();
    assert(needle.focus==k+1);
    if(!needle.guided) {
      if(!p->ground && get(p->pos)!=SEA) { act_tick((Cmd){.slot=-1}); continue; }
      if(needle.arriving) return;
      if(i==PEARL && k==bell(i,1) && hypotf(p->pos.x-px[i]-.5f,p->pos.z-pz[i]-3.5f)<.64f) return;
      if(walkRoute.state==WALK_SEARCH) continue;
      printf("Court %d stopped: %s at %.2f %.2f %.2f state %d\n",i,needle.line,p->pos.x,p->pos.y,p->pos.z,walkRoute.state);
      assert(0);
    }
    act_tick((Cmd){.slot=-1,.dx=sinf(needle.angle),.dz=cosf(needle.angle)});
    assert(!blocked(p->pos));
  }
  assert(0);
}
static void trail_courts(void) {
  int tunes=0,passes=0;
  for(int run=0;run<36 && (run<4 || tunes!=63);run++) {
    int i=run<4 ? run : ECHO;
    fresh_path((run ? hash(run) : 1701)%1000000);
    Player *p=self();
    int motif=(note_x(s.seed,1)/3+1)*2+(note_x(s.seed,3)>note_x(s.seed,2));
    if(i==ECHO) tunes|=1<<motif;
    follow_road(i,pz[i]-outward(i)*2);
    await_ground();
    tracking=TRACK_PLACE+WEST_TOWN;prepare_hud();
    assert(!needle.focus && strstr(needle.line,"VILLAGE"));
    tracking=TRACK_PLACE+i;
    if(i==WEIR) {
      for(int z=6;z>=4;z--) {
        int k=court_cell(i,0,-2,z);
        approach_court(i,k);
        assert(world[k]==TILES);
        furnish(px[i],s.court[i]-1,pz[i]+z,BOARD,trail_point(k));
        assert(deck_count()==7-z);
      }
      prepare_hud();
      assert(strstr(needle.line,"RING THE BELL"));
    }
    for(int j=1;j<=(i==ECHO ? 3 : 1);j++) {
      int b=bell(i,j);
      approach_court(i,b);
      if(i==PEARL) {
        court_walk(i,0,6);
        for(int t=0;t<26;t++) act_tick((Cmd){.slot=-1,.bits=DOWN});
        prepare_hud();
        assert(get(eyes(p))==SEA && needle.focus==b+1);
      }
      assert(look_at(center_of(b)).k==b);
      if(run<4 && j==1) {
        paint();grab(basepath,((const char*[]){"frost","echo","pearl","weir"})[i]);
      }
      act_tick((Cmd){.slot=-1,.bits=USE});
      assert(world[b]==AWAKENED);
      if(i==PEARL) {
        prepare_hud();assert(strstr(needle.line,"SURFACE"));
        for(int t=0;t<34;t++) act_tick((Cmd){.slot=-1,.bits=JUMP});
        court_walk(i,0,3);
      }
    }
    int seal=court_cell(i,0,0,0);
    assert(!locked_court(i));
    approach_court(i,seal);
    assert(look_at(center_of(seal)).k==seal);
    act_tick((Cmd){.slot=-1,.bits=USE});
    assert(boon(i) && s.seals==1 && !p->deaths);
    passes++;
  }
  assert(tunes==63);
  printf("PASS %d guided court completions, all six note orders, three planks, dive, climb and return to seal\n",passes);
}
static void shifted_tap(void) {
  fresh_path(95147);
  Player *p=self();
  int x=px[WEIR],z=pz[WEIR],h=s.court[WEIR];
  int far=court_cell(WEIR,0,-2,6);
  p->pos=v(x+.5f,h+.21f,z+1.77f);
  p->ground=0;p->vy=-.18f;
  V q=add(trail_point(far),mul(eyes(p),-1));
  q.z-=.30f; // The near edge of the far tile, still inside its top face.
  p->yaw=PI;p->pitch=atan2f(q.y,q.z);
  assert(aim(p).k==far);
  int count=p->inv[BOARD];
  Cmd tap={.slot=-1,.bits=USE};
  quote_use(p,&tap);
  assert(tap.surface>>28==PLACE_TAP);
  act_tick(tap);
  assert(aim(p).k!=far && p->inv[BOARD]==count && !deck_count() && strstr(p->note,"TARGET CHANGED"));
  for(int n=0;n<16 && !p->ground;n++) act_tick((Cmd){.slot=-1});
  court_walk(WEIR,0,3);
  assert(look_at(trail_point(far)).k==far);
  quote_use(p,&tap);
  act_tick(tap);
  assert(world[far+W*W]==BOARD && p->inv[BOARD]==count-1 && deck_count()==1);
  int mid=court_cell(WEIR,0,-2,5);
  assert(look_at(trail_point(mid)).k==mid);
  quote_use(p,&tap);
  int rock=p->inv[ROCK];
  tap.slot=2;
  act_tick(tap);
  assert(p->slot==2 && p->inv[ROCK]==rock && world[mid+W*W]==AIR && deck_count()==1);
  puts("PASS falling one tick across an edge and switching materials reject a stale L2 placement without spending");
}
static void guide_ui(void) {
  fresh_path(1701);
  FILE *old;char path[680];optionspath(path);
  old=fopen(path,"w");assert(old && fputs("1 34 5 7 0 0 2 0 1 0 0 0 1 1\n",old)>0 && !fclose(old));
  hideLights=true;prefs(false);assert(!hideLights && hudStyle==HUD_QUIET);
  tracking=TRACK_PLACE+FROST;button(4);
  assert(page==MAP && !cur && selectedPlace==FROST);
  for(int i=0;i<12;i++) paint();
  grab(basepath,"route-atlas");
  assert(walkRoute.state==WALK_READY && walkRoute.count>24);
  key(SDL_SCANCODE_T);
  assert(hideLights && !(next.bits&DIG));hideLights=false;prefs(false);assert(hideLights);
  freeze=0;button(1);assert(page==PLAY);
  paint();assert(!needle.guided && needle.active);
  freeze=0;button(4);freeze=0;trigger_edge(1);assert(!hideLights);
  freeze=0;button(1);
  Player *p=self();p->yaw=-PI/2;p->pitch=-.22f;
  paint();assert(needle.guided);grab(basepath,"route-bend");
  Lens l=lens(p);
  memset(depth,0,sizeof depth);
  D sum=digest((const U*)pixels,sizeof pixels);
  walk_lights(l,.3f);
  assert(sum==digest((const U*)pixels,sizeof pixels));
  for(int z=0;z<SH;z++)for(int x=0;x<SW;x++)depth[z][x]=100;
  walk_lights(l,.3f);
  assert(sum!=digest((const U*)pixels,sizeof pixels));
  D other=digest((const U*)pixels,sizeof pixels);
  walk_lights(l,.95f);assert(other!=digest((const U*)pixels,sizeof pixels));
  p->fly=1;prepare_hud();assert(!needle.guided && needle.active);p->fly=0;
  assert(expand_world(2,0));
  tracking=TRACK_PLACE+task_route(2,PRISMS);
  prepare_hud();assert(strstr(needle.line,"FERRY TO SOUTH"));
  freeze=0;button(4);button(7);
  assert(page==CROSSINGS && ticket==3 && cur==PRISMS && carryRoute==tracking);
  button(2);assert(page==PLAY);act_tick(next);next=(Cmd){.slot=-1};
  assert(coast_at(p->pos)==2 && tracking==TRACK_PLACE+task_route(2,PRISMS));
  freeze=0;button(4);button(8);paint();assert(chartZoom);
  assert(solve(p->pos,test_goal(task_route(2,PRISMS)))==WALK_READY);
  paint();grab(basepath,"route-prism");
  freeze=0;button(1);
  tracking=TRACK_PLACE+WEST_TOWN;prepare_hud();
  assert(strstr(needle.line,"FERRY TO HOME"));
  freeze=0;button(4);button(7);
  assert(page==CROSSINGS && ticket==0 && carryRoute==tracking);
  button(2);act_tick(next);next=(Cmd){.slot=-1};
  assert(coast_at(p->pos)==-1 && tracking==TRACK_PLACE+WEST_TOWN);
  puts("PASS settings migration and restore, T and R2, occluded lights, free flight, zoom, outward and home ferry tracking");
}
int main(int argc,char **argv) {
  assert(argc==2 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();front();
  narrow_passage();pass_an_actor();guide_ui();shifted_tap();trail_courts();places_and_pilot();outer_isles();
}
