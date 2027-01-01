#pragma once
static void new_mode(int wanted) {
  assert(page==TITLE);
  button(0);
  if (occupied) button(14);
  assert(!occupied && page==CREATE);
  button(12);
  while (mode!=wanted) button(14);
  choose_row(entries()-1);
  assert(page==PLAY && s.mode==wanted && !s.loss);
}
static void leave_island(void) {
  button(6);
  choose_row(6);
  assert(page==TITLE);
}
static void lifecycle(const char *base) {
  assert(strlen(base)<sizeof basepath);
  strcpy(basepath,base);
  textures();
  front();
  for(int i=0;i<3;i++) {
    new_mode(i);
    Player *p=self();
    if(i==2) {
      assert(p->fly);
      act_tick((Cmd){.slot=0,.bits=FLY});
      await_ground();
    }
    int stock=p->inv[BOARD];
    look_at(v(64.5f,17.99f,68.5f));
    use_shape(SINGLE,1);
    assert(p->inv[BOARD]==stock-(i!=2));
    checkpoint();
    assert(s.mode==i && at(64,18,68)==BOARD);
    pier_walk();
    walk_to(64.5f,88.5f);
    for(int j=0;j<1200 && !p->deaths;j++) act_tick((Cmd){.slot=-1,.bits=DOWN});
    if (!i) {
      assert(down(me) && s.impact[me].cause==DROWN);
      cabin_view(base,"out-of-air");
      button(0);
      act_tick(next);
      next=(Cmd){.slot=-1};
      assert(p->deaths==1 && p->hp==10 && fl(p->pos.z)==66);
      assert(p->inv[BOARD]==15);
      cabin_view(base,"respawn");
    } else {
      assert(!p->deaths && get(eyes(p))==SEA && p->food==10 && p->hp==10);
      recall_camp();
    }
    checkpoint();
    assert(p->deaths==(i==0) && p->inv[BOARD]==stock-(i!=2));
    leave_island();
  }
  puts("PASS three modes, placed stock, drowning, respawn, unlimited dives and reloaded packs");
  new_mode(3);
  D seedBefore=s.seed;
  int result=slot;
  while (s.tick<3*DAY-30 && !s.loss) {
    if (s.tick==7800) cabin_view(base,"shelter");
    act_tick((Cmd){.slot=-1,.op=down(0) ? RESPAWN : 0,.bits=self()->food<5 && self()->inv[BUSH] ? ACT : 0});
    if (s.tick==DAY) assert(!self()->deaths && self()->hp==10);
  }
  assert(!s.loss && s.tick==3*DAY-30);
  checkpoint();
  cabin_view(base,"deadline");
#ifdef LW_HANDOFF
  handoff(base,"deadline");
#endif
  for(int j=0;j<30;j++) act_tick((Cmd){.slot=-1});
  assert(s.loss && !s.won && milestone);
  cabin_view(base,"result");
  button(6);
  assert(page==TITLE);
  resume_island();
  assert(s.loss && s.tick==3*DAY);
  button(2);
  assert(page==CREATE && slot!=result && !occupied && mode==3 && seed==seedBefore && cur==entries()-1);
  paint(); grab(base,"retry");
  button(0);
  assert(page==PLAY && s.mode==3 && s.seed==seedBefore && !s.loss && s.days==0 && !self()->deaths);
  complete_island(base);
  resume_island();
  while(s.tick<3*DAY && !s.loss) act_tick((Cmd){.slot=-1,.op=down(0) ? RESPAWN : 0});
  assert(!s.loss && s.won && s.days==3);
  checkpoint();
  assert(!s.loss && s.won && s.days==3);
  leave_island();
  button(0); button(13);
  assert(slot==result && occupied==1 && info.loss && !info.won);
  puts("PASS Dusk Rush expiry, saved loss, same-seed retry, victory, day four and intact result");
}
