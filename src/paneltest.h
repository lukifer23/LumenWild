#pragma once
// Exercise the same menu actions as the handheld, using a disposable camp.
static void panel_test(const char *base) {
  textures();
  build_camp(base);
  Player *p=self();
  openpage(BAG);
  button(4);
  assert(filtered && stocked(cur+1));
  for (int i=0;i<ITEMS;i++) {
    button(12);
    assert(stocked(cur+1));
  }
  cur=BOARD-1;
  button(10);
  button(0);
  assert(p->slot==1 && p->belt[1]==BOARD);
  paint(); grab(base,"belt");
  button(13);
  assert(page==VAULT && !filtered);
  button(4);
  assert(filtered && cur==BOARD-1);
  button(9);
  button(9);
  assert(p->inv[BOARD]==5 && s.vault[BOARD]==2);
  paint(); grab(base,"storage");
  button(10);
  assert(p->inv[BOARD]==6 && s.vault[BOARD]==1);
  button(0);
  assert(!p->inv[BOARD] && s.vault[BOARD]==7);
  button(3);
  assert(p->inv[BOARD]==7 && !s.vault[BOARD]);
  assert(savegame() && openworld(base,2,0,1)==1);
  assert(p->inv[BOARD]==7 && !s.vault[BOARD] && p->belt[1]==BOARD);
  button(13);
  assert(page==BOOK);
  button(4);
  assert(cur==2 && filtered && craft_batches(p,cur,false)==3);
  paint(); grab(base,"batches");
  button(3);
  assert(p->inv[BOARD]==1 && p->inv[STEPS]==18);
  paint();
  assert(cur==12);
  button(3);
  assert(!inventory_move(0));
  int score=p->score;
  button(0); button(3);
  assert(p->score==score);
  button(4);
  assert(!filtered && inventory_move(0));
  p->inv[BOARD]=999;
  s.vault[BOARD]=1;
  command(p,TAKE_ONE,BOARD);
  assert(p->inv[BOARD]==999 && s.vault[BOARD]==1);
  s.vault[BOARD]=999;
  command(p,STORE_ONE,BOARD);
  assert(p->inv[BOARD]==999 && s.vault[BOARD]==999);
  p->pos=v(64.5f,18,60.5f);
  s.vault[BOARD]=1;
  command(p,STORE_ONE,BOARD);
  assert(p->inv[BOARD]==999 && s.vault[BOARD]==1);
  closeworld();
  snprintf(basepath,sizeof basepath,"%s",base);
  slot=2;
  openpage(CREATE);
  assert(occupied==1);
  paint(); grab(base,"resume");
  // Aiming seeds at the submerged cache triggers a planting warning.
  // It must stay below the oxygen gauge, including after a reload.
  assert(openworld(base,1,0,1701)==0);
  pier_walk();
  walk_to(64.5f,88.5f);
  for (int i=0;i<22;i++) act_tick((Cmd){.slot=-1,.bits=DOWN});
  look_at(v(64.5f,14.8f,92));
  for (int i=0;i<20;i++) act_tick((Cmd){.slot=-1});
  assert(savegame() && openworld(base,1,0,1)==1 && s.anglers[0].airUsed);
  openpage(PLAY);
  assert(plan_build(p,aim(p),SINGLE).error);
  paint();
  int warning=0;
  for (int y=53;y<60;y++) for (int x=0;x<SW;x++) warning+=pixels[y][x]==PINK;
  assert(warning && pixels[36][136]==TEAL);
  grab(base,"air");
  closeworld();
  assert(!done);
  puts("PASS stocked rows, belt persistence, vault singles and stacks, capacity, range, batches and empty filter");
}
