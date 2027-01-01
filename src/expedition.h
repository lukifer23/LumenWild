#pragma once
#ifdef LW_HANDOFF
// Export the same snapshot used by savegame, without rotating the slot.
// Only the test build writes these extra files in a fresh lifecycle run.
static void handoff(const char *base,const char *name) {
  char path[672];
  snprintf(path,sizeof path,"%s/before-%s.lw",base,name);
  int bytes=snapshot(0);
  FILE *f=fopen(path,"wbx");
  assert(f && bytes>0 && fwrite(packet,1,bytes,f)==(size_t)bytes);
  assert(!fclose(f));
}
#endif
// Use the same menu events, simulation commands, collisions and raycasts as play.
static void choose_row(int row) {
  for(int i=0;i<entries() && cur!=row;i++) button(12);
  assert(cur==row);
  button(0);
}
static void make_recipe(int id) {
  button(12);
  assert(page==BOOK);
  choose_row(id);
  button(1);
}
static void resume_island(void) {
  button(0);
  assert(page==CREATE && occupied==1);
  choose_row(entries()-1);
  assert(page==PLAY && !badmain);
}
static void checkpoint(void) {
  D hashBefore=digest(world,SZ),tick=s.tick;
  button(6);
  choose_row(6);
  assert(page==TITLE);
  resume_island();
  assert(s.tick==tick && digest(world,SZ)==hashBefore);
}
static void recall_camp(void) {
  button(6);
  choose_row(4);
  assert(page==PLAY && next.op==RECALL);
  act_tick(next);
  next=(Cmd){.slot=-1};
  await_ground();
  assert(fl(self()->pos.x)==64 && fl(self()->pos.z)==66);
}
static void complete_island(const char *base) {
  Player *p=self();
  button(4); button(13); if (tracking!=3) button(2);
  assert(page==MAP && cur==3 && tracking==3);
  paint(); grab(base,"guide"); button(1);
  approach_cave();
  cabin_view(base,"descent");
  walk_to(68.5f,50.5f);
  walk_to(68.5f,43.5f);
  await_ground();
  for(int x=58;x<=78;x+=20) {
    walk_to(x+.5f,43.5f);
    walk_to(x+.5f,44.8f);
    for(int u=x-1;u<=x+1;u++) harvest(u,7,46,.5f);
    if(x==58) make_recipe(4);
    assert(p->inv[PICK]);
    walk_to(x+.5f,42.2f);
    harvest(x,8,40,.5f);
    harvest(x,7,40,.5f);
    walk_to(x+.5f,43.5f);
    walk_to(68.5f,43.5f);
  }
  look_at(v(68,7.6f,41.5f));
  cabin_view(base,"fork");
  harvest(67,7,41,.5f);
  harvest(68,7,41,.5f);
  assert(p->inv[COPPER]==4 && p->inv[STAR]==3);
  make_recipe(15);
  make_recipe(8);
  assert(p->inv[CORE] && p->inv[CHEST] && !p->inv[COPPER]);
  checkpoint();
  assert(p->inv[CORE] && p->inv[CHEST] && p->inv[PICK]);
  puts("PASS fresh survival island, both mines, drill, core, vault and cave save");
  walk_to(68.5f,53.5f);
  walk_to(68.5f,64.5f);
  walk_to(81.5f,64.5f);
  for(int z=65;z<=69;z+=2) {
    walk_to(80.5f,z-.5f);
    assert(look_at(v(80.5f,18.5f,z+.5f)).k==idx(80,18,z));
    use_shape(SINGLE,1);
    act_tick((Cmd){.slot=6});
    look_at(v(80.5f,17.99f,z+.5f));
    use_shape(SINGLE,1);
    assert(at(80,18,z)==SPROUT);
  }
  assert(s.deeds[1]==3);
  walk_to(84.5f,69.5f);
  act_tick((Cmd){.slot=0});
  look_at(v(84.5f,17.99f,66.5f));
  use_shape(WALL,6);
  stack_on(83,18,67,LAMP);
  stack_on(85,18,67,LAMP);
  stack_on(84,18,67,CHEST);
  assert(s.deeds[0]==12 && s.deeds[4]);
  button(2); button(13);
  assert(page==VAULT);
  choose_row(FRUIT-1);
  assert(s.vault[FRUIT]==9 && !p->inv[FRUIT]);
  button(1);
  checkpoint();
  assert(at(84,18,67)==CHEST && s.vault[FRUIT]==9);
  button(2); button(13);
  choose_row(FRUIT-1);
  button(1);
  assert(!s.vault[FRUIT] && p->inv[FRUIT]==9);
  walk_to(84.5f,71.5f);
  await_ground();
  look_at(v(84.5f,19,67));
  cabin_view(base,"storehouse");
  puts("PASS harvest, replant, wall, lighting and vault transfer across restart");
  recall_camp();
  for(int i=0;i<3;i++) {
    act_tick((Cmd){.slot=0,.bits=ACT});
    if (!i) {
      button(4); button(13); if (tracking!=3) button(2); button(1);
      assert(page==PLAY && tracking==3);
    }
    visit_shrine(i);
    assert(s.seals==i+1);
    if (!i) cabin_view(base,"seal");
    recall_camp();
  }
  assert(!p->deaths && !s.won && badges()==5);
  look_at(v(64.5f,18.5f,64.5f));
#ifdef LW_HANDOFF
  handoff(base,"beacon");
#endif
  use_shape(SINGLE,1);
  assert(s.won && badges()==6 && !p->inv[CORE] && at(64,18,64)==BEAM);
  int score=p->score;
  button(4); button(13);
  assert(page==MAP && cur==3);
  paint(); grab(base,"record"); button(1);
  cabin_view(base,"dawn");
  checkpoint();
  assert(s.won && badges()==6 && score==p->score && at(64,18,64)==BEAM);
  for(int i=0;i<130;i++) act_tick((Cmd){.slot=-1});
  act_tick((Cmd){.slot=-1,.bits=FLY});
  assert(p->fly && !s.victoryTicks);
  for(int i=0;i<24;i++) act_tick((Cmd){.slot=-1,.bits=JUMP,.dz=-1});
  assert(p->pos.y>20);
  look_at(v(64.5f,20,64.5f));
  cabin_view(base,"keeper");
  button(6); button(2);
  assert(page==PLAY && third);
  cabin_view(base,"flight");
  button(6); button(2);
  assert(page==PLAY && !third);
  printf("PASS 3 seals, dawn, 6 deeds, reload and flight at tick %u, score %d, deaths %d\n",s.tick,score,p->deaths);
  button(6); choose_row(6);
  assert(page==TITLE);
}
static void expedition(const char *base) {
  assert(strlen(base)<sizeof basepath);
  strcpy(basepath,base);
  textures();
  hd=1;
  front();
  button(0);
  button(10);
  assert(page==CREATE && slot==10 && !occupied);
  paint(); grab(base,"new-world");
  choose_row(entries()-1);
  assert(page==PLAY && !s.mode && s.seed==1701 && !s.seals && !badges());
  complete_island(base);
  button(0); button(2);
  assert(page==COPY_SLOT && destination==11);
  button(0);
  assert(slot==11 && info.won && occupied==1);
  button(9); assert(slot==2 && !occupied);
  button(1);
  assert(page==TITLE);
}
