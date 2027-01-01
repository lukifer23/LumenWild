#define main lumenwild_entry
#include "main.c"
#undef main

static void shot(const char *file) { paint(); grab(basepath,file); assert(!done); }
static void start_trade(int j) {
  look_at(add(s.crit[j].pos,v(0,1,0)));
  assert(resident_contact(self(),aim(self()))==j);
  button(3);
  assert(page==TALK && !talkTips && speaker==j && dealCount);
}
static void village_help(void) {
  seed=1701;
  button(10); button(14); choose_row(entries()-1);
  assert(page==PLAY && s.mode==1);
  Player *p=self();
  walk_to(65.5f,66.5f);
  walk_to(65.5f,63.5f);
  start_trade(10);
  shot("pip");
  button(2);
  assert(tracking==TRACK_PLACE+PARCELS);
  button(3); assert(talkTips);
  shot("pip-tips");
  button(1);
  while(cur<dealCount-1 && ((deals[cur]>>5)&63)!=BUSH) button(12);
  button(0);
  assert(p->inv[SAND]==3 && p->inv[BUSH]==2);
  button(1);
  walk_to(65.5f,64.5f);
  walk_to(85.5f,64.5f);
  for (int z=65;z<=71;z++) {
    walk_to(85.5f,z+.5f);
    harvest(84,17,z,.5f);
    harvest(84,16,z,.5f);
  }
  assert(p->inv[ROCK]==7);
  walk_to(85.5f,64.5f);
  while (s.tick<2200) act_tick((Cmd){.slot=-1});
  walk_to(83.5f,64.5f);
  start_trade(8);
  shot("ivy");
  assert(s.trust[1]==0 && deals[0]==deal_id(8,projects[0].deal));
  button(2); assert(tracking==2);
  button(3); assert(talkTips);
  shot("ivy-tips");
  D tick=s.tick;
  button(0); assert(page==BOOK && recipes[cur].out==BLOCK && !p->inv[BLOCK]);
  shot("recipe");
  button(0); button(0); button(1);
  assert(page==TALK && speaker==8 && !talkTips && !cur && s.tick==tick && p->inv[BLOCK]==8);
  button(0); assert(s.trust[1]==1 && p->inv[BLOCK]==4 && p->inv[FRUIT]==6);
  shot("ivy-reward");
  button(1);
  walk_to(85.5f,64.5f);
  look_at(add(s.crit[9].pos,v(0,1,0)));
  shot("follow");
  walk_to(87.5f,64.5f);
  start_trade(9);
  shot("kio");
  button(3);
  shot("kio-tips");
  button(0); assert(page==BOOK && recipes[cur].out==GLASS);
  button(0); button(1); button(0);
  assert(s.trust[1]==2 && p->inv[WOOL]==2 && p->inv[GLASS]==3);
  button(1); leave_island(); button(6); button(0);
  assert(page==PLAY && tracking==2 && !s.trust[0] && s.trust[1]==2);
  assert(p->inv[WOOL]==2 && p->inv[GLASS]==3);
  leave_island();
  puts("PASS three conversations, two ingredient recipes, stay on offer, earn two rewards, resume route");
}
static void guest_offer(void) {
  generate(1701,1);
  Player *p=self();
  for (int i=6;i<=10;i++) {
    p->pos=add(s.crit[i].pos,v(0,0,2.42f));
    p->pitch=-.21f; p->yaw=0; p->ttl=0;
    openpage(PLAY); button(3);
    assert(page==TALK && speaker==i);
    State original=s;
    for (int j=0;j<128;j+=3) conversation(j);
    assert(!memcmp(&s,&original,sizeof s));
    shot(resident(i));
  }
  speaker=6;
  openpage(TALK); list_deals();
  button(3); button(0);
  assert(page==BOOK && recipes[cur].out==BLOCK);
  // Another player completed the same request before we returned.
  s.trust[0]=1;
  button(1);
  assert(page==TALK && !cur && !talkTips && strstr(p->note,"OFFER CHANGED"));
  assert(s.trust[0]==1 && !p->inv[FRUIT]);
  puts("PASS all five animated portraits leave simulation unchanged, stale offer return is safe");
}
static void go(Mob *m,int lane,int dest) {
  for (int i=0;i<400;i++) {
    V start=m->pos;
    walk_lane(m,lane,dest);
    assert(!mob_blocked(m,m->pos) && dist(start,m->pos)<.044f);
  }
}
static void lanes(void) {
  generate(1701,1);
  for (int i=6;i<=9;i++) {
    Mob *m=s.crit+i,*other=s.crit;
    int lane=lane_x(i);
    for (int x=lane-2;x<=lane+2;x++) for(int z=62;z<=71;z++) {
      put(x,17,z,BOARD);
      put(x,18,z,AIR);
      put(x,19,z,AIR);
    }
    m->pos=v(lane+.5f,18,62.5f);
    other->pos=v(lane+.5f,18,66.5f);
    go(m,lane,70);
    assert(fabsf(m->pos.z-70.5f)<.01f);
    other->pos=v(lane+1.5f,18,63.5f);
    for (int x=lane-2;x<=lane+2;x++) {
      put(x,18,66,x==lane ? DOOR : ROCK);
      put(x,19,66,x==lane ? DOOR_TOP : ROCK);
    }
    go(m,lane,62);
    assert(m->pos.z>67);
    put(lane,18,66,OPEN_DOOR); put(lane,19,66,OPEN_TOP);
    go(m,lane,62);
    assert(fabsf(m->pos.z-62.5f)<.01f);
    put(lane,17,66,AIR);
    go(m,lane,70);
    assert(m->pos.z<66);
  }
  puts("PASS four residents reroute around grazers, wait at doors, pass after opening and avoid missing floors");
}
static void first_conversation(void) {
  for (int layout=0;layout<=GEOLOGIES;layout++) {
    generate(1701+layout*731,0);
    if (layout) assert(expand_world(layout,0));
    openpage(PLAY);
    Player *p=self();
    assert(resident_contact(self(),aim(self()))==10 && aimed_mob(p,aim(p))<0 && attack_target(p,aim(p))<0);
    if (!layout) shot("arrival");
    p->food=6;
    button(3);
    assert(page==TALK && speaker==10 && !(next.bits&ACT));
    int id=deal_id(10,offer(s.crit+10,BUSH));
    while(cur<dealCount-1 && deals[cur]!=id) button(12);
    assert(deals[cur]==id);
    put(64,19,63,GLASS);
    assert(resident_contact(self(),aim(self()))==-1);
    button(0);
    assert(p->inv[SAND]==0 && p->inv[BUSH]==4);
    put(64,19,63,AIR);
    s.p[1].active=true; s.p[1].pos=v(64.5f,18,63.5f);
    assert(resident_contact(self(),aim(self()))==-1);
    command(p,BARTER,id);
    assert(p->inv[SAND]==0 && p->inv[BUSH]==4);
    s.p[1].active=false;
    assert(resident_contact(self(),aim(self()))==10);
    button(0);
    assert(p->inv[SAND]==3 && p->inv[BUSH]==2 && p->food==6);
    button(1);
    p->pos.z+=1;
    assert(resident_contact(self(),aim(self()))==-1);
    p->yaw=PI;
    button(3);
    assert(page==PLAY && (next.bits&ACT));
    next.bits=0;
  }
  puts("PASS Y talks to Pip from arrival across all charts, closed trade behind glass or a player, aiming away keeps snack");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for (int i=0;i<N;i++) peers[i].fd=-1;
  textures(); front();
  village_help();
  guest_offer();
  lanes();
  first_conversation();
}
