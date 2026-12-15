#pragma once
static V gift_center(int k) { return v(k%W+.5f,k/(W*W)+.5f,k/W%W+.5f); }
static void gift_site(int shape,int turns) {
  generate(1701,1);
  openpage(PLAY);
  s.trust[0]=4;
  s.cook[0]=(Cook){.served=4,.best={1,1,1,1}};
  int d=shape-MOSS_MILL;
  bool lake=shape==REEF_GALLERY;
  for(int z=61;z<76;z++) for(int x=58;x<=70;x++)
    for(int y=29;y<H;y++) put(x,y,z,y==29 ? lake && z<72 ? SEA : ROCK : AIR);
  refresh_sky();
  Player *p=self();
  p->pos=v(64.5f,30,73.5f);p->yaw=0;p->pitch=-atan2f(1.57f,5.f);p->ground=1;
  p->slot=0;p->belt[0]=required_material(shape);
  Hit h=build_hit(p,aim(p),shape);
  Blueprint b=blueprint(shape);
  int materials=0;
  for(int j=1;j<ITEMS;j++) {
    p->inv[j]=b.cost[j];
    materials+=b.cost[j]>0;
  }
  assert(materials<=4 && !unlocked(shape) && !s.favors);
  nc=0;
  build_or_use(p,h,shape,turns);
  assert(!nc && !unlocked(shape));
  s.favors=1u<<d;
  assert(unlocked(shape) && valid(&s));
  Plan plan=facing_plan(p,h,shape,turns);
  assert(!plan.error && plan.n==b.n);
  build_or_use(p,h,shape,turns);
  assert(nc==plan.n);
  for(int j=1;j<ITEMS;j++) assert(!p->inv[j]);
  int water=-1,clock=-1,crop=-1,ovenCount=0,musicBox=-1,shop=-1,tanks=0;
  for(int i=0;i<plan.n;i++) assert(world[plan.cells[i]]==plan.blocks[i]);
  for(int i=0;i<plan.n;i++) {
    int k=plan.cells[i];
    if(world[k]==SEA) water=k;
    if(world[k]==CLOCK_BLOCK) clock=k;
    if(plan.blocks[i]==SPROUT) {
      assert(self_sown(k) && fast_crop(k) && watered(k));
      assert(change(k,FRUIT));
      crop=k;
      int before=p->inv[FRUIT];
      p->inv[BEAN]=999;
      build_or_use(p,(Hit){.k=k},SINGLE,0);
      assert(!strcmp(p->note,"MOSS MILL   +3 SUNFRUIT   REPLANTED"));
      assert(world[k]==SPROUT && p->inv[FRUIT]==before+3 && p->inv[BEAN]==999);
      int band=(SZ+179)/180;
      s.tick=180+k/band;
      tend_world();assert(world[k]==BLOOM);
      s.tick+=180;
      tend_world();assert(world[k]==FRUIT);
    }
    if(world[k]==OVEN) { ovenCount++;assert(pie_yield(k)==3); }
    if(world[k]==CHEST) shop=k;
    if(world[k]==MUSIC_BOX) musicBox=k;
    if (lake && world[k]==GLASS) { assert(tank_glass(k));tanks++; }
  }
  if(shape==MOSS_MILL) {
    assert(clock>0 && water>0 && crop>0 && mill_facing(water%W,30,water/W%W)>=0);
    Hit hit={.k=crop};
    D planned=use_quote(p,hit);
    assert(change(clock,AIR) && !self_sown(crop) && planned!=use_quote(p,hit));
    assert(!check_use(p,hit,(Cmd){.bits=USE|QUOTED_USE,.surface=planned}));
    assert(strstr(p->note,"TARGET CHANGED") && world[crop]==FRUIT);
    assert(change(clock,CLOCK_BLOCK) && self_sown(crop));
    assert(change(water+2*W*W,GLASS) && !self_sown(crop));
    assert(change(water+2*W*W,AIR) && self_sown(crop));
    p->inv[FRUIT]=997;
    build_or_use(p,hit,SINGLE,0);
    assert(world[crop]==FRUIT && p->inv[FRUIT]==997);
  }
  if(shape==PIE_SHOP) {
    assert(shop>0 && ovenCount==2);
    assert(shop_facing(shop%W,30,shop/W%W)>=0);
    assert(change(shop+W*W,AIR) && shop_facing(shop%W,30,shop/W%W)<0);
    assert(change(shop+W*W,SHELF));
  }
  if(lake) {
    assert(tanks==5);
    V floor=v(0,0,0);
    for(int i=0;i<plan.n;i++) if(plan.blocks[i]==BOARD && plan.cells[i]/(W*W)==30)
      floor=add(floor,mul(gift_center(plan.cells[i]),1/9.f));
    p->pos=v(floor.x,31,floor.z);
    assert(!blocked(p->pos) && get(p->pos)==AIR && at(fl(floor.x),29,fl(floor.z))==SEA);
    keep_fish(0,SUNFIN,5);
    for(int i=0;i<plan.n;i++) {
      int k=plan.cells[i];
      if(world[k]!=GLASS) continue;
      V target=gift_center(k);
      // Aim at the exposed quarter of the front pane. The exact
      // diagonal goes through the neighbor's shared corner instead.
      if(turns%2) target.x+=.28f*(floor.x-target.x);
      else target.z+=.28f*(floor.z-target.z);
      point(target);
      assert(aim(p).k==k && can_tend(p,aim(p)));
      command(p,TEND_TANK,k|(SUNFIN+1)<<TANK_SHIFT);
      assert(tank_fish(k)==SUNFIN);
    }
    assert(!s.anglers[0].fish && valid_tanks(&s,world));
  }
  if(shape==MOON_STAGE) {
    int k=musicBox;
    assert(k>0 && stage_facing(k%W,32,k/W%W)>=0);
    int j=stage_facing(k%W,32,k/W%W);
    p->pos=v(k%W+.5f-backX[j],31,k/W%W+.5f-backZ[j]);
    point(gift_center(k));
    assert(!blocked(p->pos) && aim(p).k==k && house_song(p,ISLES)==ISLES);
    build_or_use(p,aim(p),SINGLE,0);
    assert(world[k]==MUSIC_ON && house_song(p,ISLES)==FESTIVAL);
    assert(change(k-W*W,AIR) && house_song(p,ISLES)==CARILLON);
    assert(change(k-W*W,GLASS) && house_song(p,ISLES)==FESTIVAL);
    build_or_use(p,aim(p),SINGLE,0);
    assert(world[k]==MUSIC_BOX && house_song(p,ISLES)==ISLES);
  }
  assert(valid(&s));
}
static void gift_plans(void) {
  for(int i=MOSS_MILL;i<PLAN_COUNT;i++) for(int t=0;t<4;t++) gift_site(i,t);
  puts("PASS all rotations, 16 mill replants, stale harvest, 8 glazed ovens, 20 waterfront tanks and festival rebuild");
}
// Compare poses between ticks without ever touching the simulation
// coordinates. Weather, errands and the fair send the pair both ways.
static void neighbors_walk(void) {
  generate(1701,1);
  openpage(PLAY);
  s.trust[0]=s.trust[1]=4;
  Player *p=self();p->pos=v(64.5f,18,66.5f);
  watch_neighbors(true,false);
  int frames=0,walked=0,arrivals=0;
  float worst=0;
  for(int j=0;j<DAY;j++) {
    s.tick++;nc=0;
    for(int i=0;i<4;i++) {
      Mob *m=s.crit+6+i;
      workday(m,6+i,p,dist(p->pos,m->pos));
    }
    watch_neighbors(true,true);
    for(int i=0;i<4;i++) {
      Mob real=s.crit[6+i];
      WorkerGait g=workerGaits[i];
      assert(g.valid && g.tick==s.tick);
      if(dist(g.to.pos,g.from.pos)>.001f) walked++;
      if(g.from.pace>0 && !g.to.pace) arrivals++;
      Mob last=real;
      float end=0;
      for(int n=0;n<=3;n++) {
        poseFraction=n/3.f;
        Mob frame=real;
        float kick=worker_pose(&frame,6+i);
        assert(isfinite(kick) && fabsf(kick)<=.541f);
        float delta=fabsf(remainderf(frame.a-last.a,2*PI));
        if(n) {
          worst=fmaxf(worst,delta);
          assert(delta<.128f && dist(frame.pos,last.pos)<.015f);
        }
        assert(!terrain_overlap(frame.pos,body(&frame)));
        if (!n) assert(dist(frame.pos,g.from.pos)<.0001f);
        end=kick;last=frame;frames++;
      }
      if(!g.to.pace) assert(!end);
      assert(!memcmp(&real,s.crit+6+i,sizeof real));
      assert(dist(last.pos,real.pos)<.0001f);
    }
  }
  assert(walked>1000 && arrivals>50);
  s.tick+=1800;
  watch_neighbors(true,true);
  for(int i=0;i<4;i++) assert(!workerGaits[i].to.pace && !dist(workerGaits[i].from.pos,s.crit[6+i].pos));
  watch_neighbors(false,true);
  assert(!workerGaits[0].valid);
  printf("PASS %d worker poses, %d walking ticks, %d stops, %.3f rad largest turn per third tick, no simulation edits\n",
         frames,walked,arrivals,worst);
}
