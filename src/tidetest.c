#define main lumenwild_entry
#include "main.c"
#undef main

static void tide_limits(void) {
  Player *p=self();
  Angler *a=s.anglers;
  int bait=p->inv[BEAN];
  a->fish=99;
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(!a->timer && p->inv[BEAN]==bait);
  a->fish=0;
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(a->timer>REEL_TICKS);
  for (int i=0;i<155;i++) act_tick((Cmd){.slot=-1});
  assert(!a->timer && !a->fish && p->inv[BEAN]==bait-1);
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(a->timer);
  act_tick((Cmd){.slot=0});
  assert(!a->timer && !a->fish);
  a->fish=1;
  command(p,EQUIP,BEAN);
  assert(!p->inv[BEAN] && p->belt[p->slot]==BEAN);
  p->inv[FOOD]=998;
  int boards=p->inv[BOARD];
  assert(fish_action(p,(Hit){.k=idx(63,18,79)}));
  assert(a->fish==1 && p->inv[BOARD]==boards && p->inv[FOOD]==998);
  a->timer=REEL_TICKS;
  a->cell=SZ;
  assert(!valid(&s));
  puts("PASS bait, basket capacity, missed bite, cancellation, oven capacity and invalid cast");
}

static void diving(void) {
  generate(1701,0);
  Player *p=self();
  p->pos=v(64.5f,13,87.5f);
  p->food=4;
  for (int i=0;i<AIR_TICKS;i++) act_tick((Cmd){.slot=-1});
  assert(p->hp==10 && s.anglers[0].airUsed==AIR_TICKS);
  for (int i=0;i<60;i++) act_tick((Cmd){.slot=-1});
  assert(p->hp==9);
  for (int i=0;i<45;i++) act_tick((Cmd){.slot=-1,.bits=JUMP});
  assert(!s.anglers[0].airUsed);
  puts("PASS 12 seconds of air, damage after depletion and recovery");
}

static void shared_pier(void) {
  generate(1701,0);
  pier_walk();
  s.p[1]=*self();
  for (int i=0;i<2;i++) in[i]=(Cmd){.slot=6,.bits=USE};
  step();
  assert(s.anglers[0].timer && s.anglers[1].timer);
  while (s.anglers[1].timer>REEL_TICKS) step();
  in[1].bits=USE;
  step();
  int size=snapshot(0);
  memset(s.anglers,0,sizeof s.anglers);
  assert(decode(packet+16,size-16,NULL,MAGIC));
  assert(s.anglers[0].fish==0 && s.anglers[1].fish==1);
  puts("PASS two casts, guest catch and independent baskets after snapshot");
}
int main(void) {
  for (int k=1;k<=40;k++) {
    generate(k,0);
    U heights[W*W];
    memcpy(heights,skyline,sizeof heights);
    for (int i=0;i<W*W;i++) refresh_column(i);
    assert(!memcmp(heights,skyline,sizeof heights));
    pier_walk();
    assert(cast_cell(self(),aim(self()))>=0);
  }
  puts("PASS 40 pier approaches and cast targets");
  tide_limits();
  diving();
  shared_pier();
  return 0;
}
