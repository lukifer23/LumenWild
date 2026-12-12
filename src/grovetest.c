// Exercise the same terrain, movement, interaction and snapshot paths as co-op.
#define main lumenwild_entry
#include "main.c"
#undef main

static void shared_grove(void) {
  generate(1701,1);
  Mob *m=s.crit+FERN;
  for(int j=0;j<2;j++) {
    Player *p=s.p+j;
    p->active=1;
    p->pos=v(54.5f,21,43.5f);
    p->pitch=-.31f;
    p->slot=5;
    assert(victim(p,4)==FERN);
    in[j]=(Cmd){.slot=5,.bits=USE};
  }
  step();
  assert(m->hp==LEADING_FERN && s.p[0].inv[BUSH]==3 && s.p[1].inv[BUSH]==4);
  assert(s.p[0].inv[WOOL]==1 && s.p[1].inv[WOOL]==0);
  // A block above the path, then a missing floor. Both must stop Fern.
  int path=idx(54,21,38);
  change(path+W*W,BOARD);
  for(int i=0;i<130;i++) step();
  assert(m->pos.z>=39.42f && m->pos.z<39.47f);
  float here=m->pos.z;
  change(path+W*W,AIR);
  change(path-W*W,AIR);
  for(int i=0;i<30;i++) step();
  assert(m->pos.z==here);
  change(path-W*W,GRASS);
  int k=idx(54,21,32);
  change(k,GLASS);
  change(k-1,AIR);
  change(k-1-W*W,AIR);
  s.p[1].pos=v(52.5f,21,35.5f);
  for(int i=0;i<150;i++) step();
  assert(m->wait>0 && m->pos.z==dig_stop);
  int n=snapshot(0);
  m->hp=WAITING_FERN;
  assert(decode(packet+16,n-16,NULL,MAGIC));
  for(int i=0;i<65;i++) step();
  assert(m->hp==FOUND_ORE && world[k]==GLASS && world[k+1]==AIR);
  assert(world[k-1-W*W]==AIR && world[k+1-W*W]==COPPER);
  assert(valid(&s));
  m->hp=FOUND_ORE+1;
  assert(!valid(&s));
  m->hp=3;
  assert(!fern(FERN) && valid(&s));
  puts("PASS two feeders, blocked trail, missing floor, guest escort, dig snapshot and preserved edits");
}

static void arbor_limits(void) {
  generate(1701,1);
  Player *p=self();
  int k=idx(51,21,34);
  assert(world[k]==RIPE);
  p->inv[BUSH]=998;
  nc=0;
  pick_berries(p,k);
  assert(p->inv[BUSH]==998 && world[k]==RIPE);
  p->inv[BUSH]=997;
  pick_berries(p,k);
  pick_berries(s.p+1,k);
  assert(p->inv[BUSH]==999 && s.p[1].inv[BUSH]==4 && world[k]==CANE);
  Blueprint b=blueprint(ARBOR);
  assert(b.n==19 && b.cost[BUSH]==2 && b.cost[BOARD]==16 && b.cost[LAMP]==1);
  p->yaw=PI;
  p->pitch=-.5f;
  Hit h=aim(p);
  p->inv[BUSH]=1;
  D before=digest(world,SZ);
  use_pattern(p,h,ARBOR);
  assert(before==digest(world,SZ) && p->inv[BOARD]==16 && p->inv[BUSH]==1);
  p->inv[BUSH]=2;
  nc=0;
  use_pattern(p,h,ARBOR);
  assert(nc==19 && !p->inv[BUSH] && !p->inv[BOARD] && p->inv[LAMP]==2);
  puts("PASS berry capacity, one harvest per crop, arbor shortage and exact material charges");
}

int main(void) {
  for(int seed=1;seed<=40;seed++) {
    generate(seed,1);
    up_trail();
    look_at(v(54.5f,21.6f,40.5f));
    assert(victim(self(),4)==FERN);
    act_tick((Cmd){.slot=5,.bits=USE});
    assert(s.crit[FERN].hp==LEADING_FERN);
    for(int i=0;i<80;i++) act_tick((Cmd){.slot=-1});
    walk_to(54.5f,42.1f);
    walk_to(52.5f,42.1f);
    walk_to(52.5f,35.5f);
    for(int i=0;i<220;i++) act_tick((Cmd){.slot=-1});
    assert(s.crit[FERN].hp==FOUND_ORE && at(54,21,32)==AIR && at(54,20,32)==COPPER);
  }
  puts("PASS 40 trail approaches, guide feedings and copper digs");
  shared_grove();
  arbor_limits();
  return 0;
}
