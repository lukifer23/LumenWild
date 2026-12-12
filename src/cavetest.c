// Exercise auto-step and feeding through the authoritative player loop.
#define main lumenwild_entry
#include "main.c"
#undef main

static void shared_feeding(void) {
  generate(1701,0);
  Mob *m=s.crit+WEST_MOTH;
  s.p[1].active=1;
  for (int j=0;j<2;j++) {
    Player *p=s.p+j;
    p->pos=v(roost_x(WEST_MOTH)+.5f+(j ? 2 : -2),FLOOR_Y,FORK_Z+.5f);
    p->yaw=j ? -PI/2 : PI/2;
    p->pitch=-.16f;
    in[j]=(Cmd){.slot=5,.bits=USE};
    assert(victim(p,4)==WEST_MOTH);
  }
  step();
  assert(bonded(m) && glow_rank()==1);
  assert(s.p[0].inv[BUSH]==3 && s.p[1].inv[BUSH]==4);
  // A snapshot must restore the same shared reward and inventories.
  int n=snapshot(0);
  m->hp=3;
  assert(decode(packet+16,n-16,NULL,MAGIC));
  assert(glow_rank()==1 && s.p[0].inv[BUSH]==3 && s.p[1].inv[BUSH]==4);
  puts("PASS simultaneous feeding, one berry charged and shared bond restored");
}

int main(void) {
  for (int seed=1;seed<=40;seed++) {
    for(int i=0;i<4;i++) {
      generate(seed,0);
      visit_shrine(i);
      assert(s.seals==1 && !self()->deaths);
    }
    generate(seed,0);
    Player *p=self();
    approach_cave();
    walk_to(68.5f,53.5f);
    walk_to(68.5f,43.5f);
    await_ground();
    assert(fl(p->pos.y)==FLOOR_Y);
    walk_to(58.5f,43.5f);
    walk_to(68.5f,43.5f);
    walk_to(78.5f,43.5f);
    walk_to(68.5f,43.5f);
    walk_to(68.5f,53.5f);
    walk_to(68.5f,61.5f);
    assert(fl(p->pos.y)==18);
  }
  puts("PASS 160 shrine walks, 40 cave routes, both roosts and return to camp");
  shared_feeding();
  return 0;
}
