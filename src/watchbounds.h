#pragma once
static void watch_warning(void) {
  open_watch(0,GALE_BELL,false);
  int early=90,late=0;
  for(int phase=0;phase<54;phase++) {
    s.tick=6600+phase;
    Player *p=self();
    p->pos=watch_gate(0,8,0);
    p->hp=10;p->hurt=0;p->yaw=0;
    watchRun.spawned=0;
    for(int i=FIRST_WISP;guard_row(i);i++) s.crit[i].hp=0;
    watch_plan(1);
    watch_arrive();
    int flashes=0,t=0;
    while(p->hp==10 && t<72) {
      if(wisp_flare(FIRST_WISP+1)) flashes++;
      t++;s.tick++;
      mobs();
    }
    assert(p->hp==8 && t>=16 && flashes>=14);
    early=min(early,t);late=max(late,t);
  }
  printf("PASS gate warning in all 54 phases, first hit at %d to %d ticks after arrival, at least 14 ticks of warning\n",early,late);
}
static void watch_controls(void) {
  open_watch(0,GALE_BELL,false);
  Player *p=self();
  p->pos=watch_gate(2,2,0);
  watchRun.health=3;p->inv[STAR]=4;
  button(2);button(9);escapePlay();
  assert(arena.paused && !watchRun.mend && !watchRun.look);
  button(6);
  advance_watch((Cmd){.slot=-1});
  assert(p->inv[STAR]==4 && !watchRun.repairs && watchRun.health==3);
  p->pos=watch_center();p->pos.y=RING_Y+2.01f;
  button(9);
  for(int t=0;t<40 && watchRun.look;t++) advance_watch((Cmd){.slot=-1});
  assert(!watchRun.look && p->pitch< -1.52f);
  button(11);
  for(int t=0;t<12;t++) advance_watch((Cmd){.slot=-1});
  assert(watchRun.draw==8 && !watchRun.delay);
  Cmd c={.bits=USE,.slot=-1};
  assert(watch_input(&c));
  for(int t=0;t<9;t++) advance_watch((Cmd){.slot=-1});
  assert(!watchRun.draw);
  for(int t=0;t<10;t++) advance_watch((Cmd){.slot=-1});
  assert(watchRun.draw==8);
  button(6);button(3);escapePlay();
  assert(watchRun.choosing && arena.paused);
  button(0);
  assert(watchRun.choosing && !arena.paused);
  puts("PASS focus loss cancels queued mend and turn, looking straight down, draw after placement, pause from map");
}
static void watch_entries(void) {
  int spawns=0,guarded=0;
  for(int site=0;site<2*WATCH_SITES;site++) {
    open_watch(site,GALE_BELL,false);
    assert(watch_row()==site);
    Player *p=self();
    for(int wind=0;wind<4;wind++) for(int row=8;row<=9;row++) for(int z=-1;z<=1;z++) {
      V q=watch_gate(wind,row,z);
      int base=idx(fl(q.x),RING_Y,fl(q.z));
      assert(!terrain_overlap(q,person) && solid(world[base-W*W]));
      Plan plan=place_against(p,(Hit){.k=base-W*W,.prev=base,.side=1},SINGLE,0,false);
      assert(plan.error && !plan.n && world[base]==AIR);
      guarded++;
    }
    for(int wave=1;wave<=3;wave++) for(int gate=0;gate<4;gate++)
    for(int row=0;row<3;row++) for(int off=-2;off<=2;off++) {
      V q=watch_gate(gate,9,0);
      q.x-=(row*gateX[gate]+off*gateZ[gate])*.5f;
      q.z-=(row*gateZ[gate]-off*gateX[gate])*.5f;
      p->pos=q;
      assert(!terrain_overlap(p->pos,person));
      for(int i=FIRST_WISP;guard_row(i);i++) s.crit[i].hp=0;
      watchRun.spawned=0;
      watch_plan(wave);
      for(int k=0;k<WATCH_SLOTS;k++) if(watchRun.gates[k])
        for(int j=k+1;j<WATCH_SLOTS;j++) if(watchRun.gates[j])
          assert(dist(watch_marker(k),watch_marker(j))>1.9f);
      watch_arrive();
      assert(watchRun.alive==wave+1+watchRun.eclipse && watchRun.spawned==watchRun.alive);
      for(int i=FIRST_WISP;guard_row(i);i++) {
        Mob *m=s.crit+i;
        if(!m->hp) continue;
        assert(!mob_blocked(m,m->pos) && m->wait>14 && !overlaps(q,person,m->pos,body(m)));
        spawns++;
      }
    }
  }
  printf("PASS %d arrivals and %d protected tiles with travelers on occupied gates and seams, all waves including double entries\n",spawns,guarded);
}
static void watch_walls(void) {
  for(int side=0;side<4;side++) {
    open_watch(0,PLAIN,false);
    int j=FIRST_WISP+1;
    Player *p=self();
    Mob *m=s.crit+j;
    *m=(Mob){.kind=2,.hp=3,.pos=watch_gate(side,2,0)};
    p->pos=watch_gate((side+2)%4,3,0);
    V q=watch_gate(side,1,0),center=watch_center();
    int k=idx(fl(q.x),RING_Y,fl(q.z));
    s.tick+=(54-wisp_beat(j))%54;
    assert(!wisp_beat(j));
    for(int i=0;i<2;i++) {
      put(fl(q.x),RING_Y,fl(q.z),i ? GLASS : ROCK);
      assert(!watch_strike(m,j,center,true) && watchRun.health==6 && !watchRun.breaches);
    }
    put(fl(q.x),RING_Y,fl(q.z),BOARD);
    assert(watch_strike(m,j,center,true) && watchRun.health==6 && watchRun.breaches==1);
    assert(world[k]==AIR && m->wait==32);
    m->pos=watch_gate(side,1,0);
    assert(!watch_strike(m,j,center,true));
    m->wait=0;
    assert(watch_strike(m,j,center,true) && watchRun.health==5);
    unsigned before=emitted;
    watch_feedback();assert(emitted==before+31);
    watch_feedback();assert(emitted==before+31);
    watchRun.hit=0;watchRun.health=2;
    p->inv[STAR]=8;
    watch_repair();assert(watchRun.health==2 && p->inv[STAR]==8);
    p->pos=watch_gate((side+2)%4,2,0);
    V block=watch_gate((side+2)%4,1,0);
    put(fl(block.x),RING_Y+1,fl(block.z),GLASS);
    watch_repair();assert(watchRun.health==2 && p->inv[STAR]==8);
    put(fl(block.x),RING_Y+1,fl(block.z),AIR);
    p->inv[STAR]=3;
    watch_repair();assert(watchRun.health==2 && p->inv[STAR]==3);
    p->inv[STAR]=8;
    button(2);button(2);
    Cmd c={.slot=-1,.bits=ACT|DIG|USE|(DIG<<TAP_SHIFT)};
    assert(watch_input(&c) && !c.bits && watchRun.health==4 && p->inv[STAR]==4);
    for(int n=0;n<15;n++) assert(watch_input(&c));
    assert(watchRun.health==4 && p->inv[STAR]==4);
    button(2);assert(watch_input(&c) && watchRun.health==6 && !p->inv[STAR]);
    p->inv[STAR]=4;button(2);
    assert(watch_input(&c) && watchRun.health==6 && p->inv[STAR]==4);
    button(9);assert(watchRun.look==-1);
    c.yaw=.011f;assert(watch_input(&c) && !watchRun.look && c.yaw==.011f);
    watchRun.elapsed=WATCH_LIMIT-1;
    advance_watch((Cmd){.slot=-1});
    assert(watch_over() && !watchRun.won && watchRun.elapsed==WATCH_LIMIT);
    button(0);assert(!watch_over() && !watchRun.elapsed && !watchRun.lost && !watchRun.cues);
  }
  puts("PASS opposing sides of the lamp, stone and glass, broken planks, no remote or double charge, timeout, stick override, retry");
}
