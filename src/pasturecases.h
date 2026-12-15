#pragma once
static void countryside(void) {
  static const int samples[]={1,8,21,45,54,97,131,172,248,319,349,425,502,1701,1702,1703,
                           1704,1707,1710,1716,1721,1725,1740,1777,1810,1812,1823,1828};
  bool soak=getenv("LW_HERD_SOAK")!=NULL;
  int worlds=soak ? 1024 : LEN(samples);
  for (int j=0;j<worlds;j++) {
    int seed=soak ? j+1 : samples[j];
    generate(seed,1);openpage(PLAY);
    for(int i=0;i<3;i++) {
      Mob *m=s.crit+i;
      assert(grazer_id(i) && natural_floor(paw_floor(paw_under(m->pos))) && paw_free(m,m->pos));
      assert(dist(m->pos,self()->pos)<=17 && paw_route(m,LEADING,self()->pos,false));
    }
    for(int k=0;k<(seed>=1701 ? 90 : (seed*73)%600+1);k++) act_tick(neutral);
    State start=s;
    // Freeze other actors where they happen to be. A route that only
    // works if a neighbour steps out of the way does not count here.
    for(int i=0;i<3;i++) {
      s=start;
      Mob *m=s.crit+i;
      Bond *b=s.herd+i;
      snprintf(b->name,sizeof b->name,"%s",grazer_name(i));
      start_leading(0,i);
      for (int k=0;k<205 && !beside(m->pos,self()->pos);k++) {
        V last=m->pos;
        grazer_step(i); s.tick++;
        assert(dist(last,m->pos)<.252f && paw_free(m,m->pos) && valid_herd(&s));
      }
      if (!beside(m->pos,self()->pos)) printf("Stopped on seed %d, grazer %d\n",seed,i);
      assert(beside(m->pos,self()->pos));
    }
  }
  printf("PASS %d wild grazer starts with a dry path to camp, wandering, following and contact checks\n",worlds*3);
}
static void herd_shot(const char *file) { paint(); grab(basepath,file); }
// A complete den using a fresh pack, normal movement, care and build
// controls. Only advance the clock once the grazer is settled.
static void first_den(void) {
  front();slot=3;
  assert(!openworld(basepath,slot,1,1701));
  openpage(PLAY);
  walk_to(63.5f,65.5f);walk_to(63.5f,59.1f);
  Player *p=self();Mob *m=s.crit+1;
  act_tick((Cmd){.slot=5});
  for(int t=0;t<135;t++) act_tick(neutral);
  look_at(add(m->pos,v(0,.65f,0)));
  assert(paw_focus(p)==1);
  button(3);button(0);button(3);
  for(int j=0;j<3;j++) button(12);
  assert(pasture.op[cur]==SHOW_DEN);button(0);
  assert(page==PLANS && cur==GRAZER_DEN);
  herd_shot("den-plan");
  button(0);
  assert(page==PLAY && pattern==GRAZER_DEN);
  Hit h=look_at(v(60.5f,17.99f,59.5f));
  Plan site=plan_build(p,h,pattern);
  assert(site.n==18 && !site.error);
  act_tick((Cmd){.slot=-1,.bits=USE|plan_bits(pattern,buildTurns)});
  assert(nc==18 && p->ground && !p->inv[BOARD] && !p->inv[WOOL] && p->inv[LAMP]==2);
  assert(at(59,18,59)==WOOL && at(59,21,59)==BOARD);
  look_at(v(59.5f,19.72f,59.5f));herd_shot("den");
  walk_to(59.5f,59.5f);
  for(int j=0;j<23;j++) act_tick(neutral);
  look_at(add(m->pos,v(0,.65f,0)));
  assert(mat_here(p)==paw_tile(59,19,59) && paw_focus(p)==1);
  button(3);
  for(int j=0;j<3;j++) button(12);
  assert(pasture.op[cur]==SET_MAT);button(0);
  walk_to(56.5f,59.5f);
  for(int k=0;k<57;k++)act_tick(neutral);
  look_at(add(m->pos,v(0,.81f,0)));
  assert(paw_focus(p)==1 && sheltered_grazer(1));
  herd_shot("sheltered");
  s.tick=DAY*3/4;p->ttl=0;
  herd_shot("sleeping");
  s.tick=DAY-1;act_tick(neutral);
  button(3);assert(pasture.op[cur]==TAKE_WOOL);
  herd_shot("morning");
  button(0);assert(p->inv[WOOL]==1);
  assert(savegame() && openworld(basepath,slot,0,1)==1 && !movedOnLoad);
  assert(p->inv[WOOL]==1 && !s.herd[1].gifts && sheltered_grazer(1));
  closeworld();
  puts("PASS camp to den with a starting pack, walk up, assign mat, clear doorway, collect a dawn gift, reopen in place");
}
static void portraits(void) {
  front();
  slot=2;
  assert(!openworld(basepath,slot,1,1701));
  openpage(PLAY);pasture_field();
  Player *p=self();
  char world_name[ISLE_NAME]="ISLA";
  memcpy(s.name,world_name,ISLE_NAME);
  Bond *b=s.herd;
  button(3);
  assert(page==COMPANIONS && !pasture.remote && !companion(0));
  assert(hand_clearance(p)>.95f);
  Player back=*p; back.yaw+=PI;
  assert(!hand_clearance(&back));
  put(57,34,80,GLASS);
  assert(!hand_clearance(p));
  put(57,34,80,AIR);
  assert(hand_clearance(p)>.95f && paw_focus(p)==0);
  D sum=digest((U*)&s,sizeof s);
  herd_shot("wild");
  D still=digest((U*)pixels,sizeof pixels);
  grazer_panel(s.tick+70);
  assert(digest((U*)pixels,sizeof pixels)!=still && digest((U*)&s,sizeof s)==sum);
  button(3);herd_shot("tips");button(1);
  p->inv[BUSH]=0;button(0);
  assert(!b->order && page==COMPANIONS && notice[0]);
  p->inv[BUSH]=2;
  button(0);
  assert(b->order==LEADING && p->inv[BUSH]==1);
  button(3);button(2);assert(page==NAME_ENTRY);
  while(*entry.name) button(2);
  button(6);assert(b->name[0] && page==COMPANIONS && notice[0]);
  button(2);
  strcpy(entry.name,"FIFTEEN LETTERS");button(6);
  assert(!strcmp(b->name,"FIFTEEN LETTERS") && !strcmp(s.name,world_name));
  button(12);button(12);
  assert(pasture.op[cur]==CHANGE_COLLAR);
  button(13);assert(pasture.collar==COLLARS-1 && !b->collar);
  herd_shot("preview");button(1);assert(!b->collar);
  button(3);button(12);button(12);button(13);button(0);
  assert(b->collar==COLLARS-1 && page==PLAY);
  Cmd held={.bits=DIG,.slot=-1};
  guide_strike(p,&held,0,false,true);
  assert((held.bits&CONTACT_MASK)==CONTACT_MASK);
  p->yaw+=PI;p->pitch=-.9f;
  Hit floor=aim(p);assert(floor.k>=0);
  for(int n=0;n<16;n++) {
    held=(Cmd){.bits=DIG,.slot=-1};
    guide_strike(p,&held,-1,false,true);
    act_tick(held);
    assert(!p->mine && world[floor.k]);
  }
  held=neutral;guide_strike(p,&held,-1,false,false);
  assert(!stroke.intent);face_animal(p,0);
  button(3);
  D seen=b->finds;
  tag(p,0,WAIT_HERE,0);
  button(0);
  assert(b->order==STAYING && b->finds==seen && page==COMPANIONS && notice[0]);
  button(1);tag(p,0,LEAD,0);
  put(57,32,81,WOOL);put(60,32,78,WOOL);
  b->home=paw_tile(60,33,78);b->gifts=3;b->finds=UINT16_MAX;
  button(3);assert(pasture.count==8);button(11);assert(pasture.op[cur]==FORGET_MAT);
  herd_shot("all-actions");button(1);
  Stamp mat={.cells={idx(60,32,78)},.n=1,.after={WOOL}};
  assert(check_history(p,&mat,false));
  assert(expand_world(1,0) && valid(&s) && paw_floor(b->home)==WOOL);
  tracking=TRACK_PLACE+HERD_ROUTE;
  button(4);assert(page==MAP && selectedPlace==HERD_ROUTE);
  herd_shot("wide-atlas");
  button(8);assert(chartZoom);
  button(3);assert(page==COMPANIONS && pasture.remote);
  button(9);assert(pasture.id==2);
  button(10);assert(pasture.id==0);
  herd_shot("remote");button(1);
  assert(page==MAP && chartZoom && selectedPlace==HERD_ROUTE);
  for(int j=0;j<42;j++) {
    int before=selectedPlace;
    button(9);paint();button(10);paint();
    assert(selectedPlace==before);button(9);
  }
  selectedPlace=HERD_ROUTE;button(7);
  assert(page==CROSSINGS);button(1);
  assert(page==MAP);atlas_herd();assert(page==COMPANIONS && pasture.id==0);
  button(2);assert(page==PLAY && !tracking);
  button(4);atlas_herd();button(2);
  assert(tracking==TRACK_PLACE+HERD_ROUTE);
  assert(remember_route() && savegame());
  tracking=0;
  assert(openworld(basepath,slot,1,0)==1 && !movedOnLoad && valid(&s));
  restore_route(false);assert(tracking==TRACK_PLACE+HERD_ROUTE && paw_floor(b->home)==WOOL);
  assert(!strcmp(b->name,"FIFTEEN LETTERS") && b->gifts==3);
  herd_shot("tracked");
  closeworld();
  puts("PASS animated portraits, name separation, max choices, preview, stale orders, guarded trigger, bed undo, Atlas, expansion and marker recovery");
}
