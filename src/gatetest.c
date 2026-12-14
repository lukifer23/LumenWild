// Build linked gates with normal menu choices on a Creative island.
// Faults and alternate exits below then exercise live changes by another player.
#define main lumenwild_entry
#include "main.c"
#undef main
static void photo(const char *name) { paint(); grab(basepath,name); assert(!done); }
static void use_gate(int k) {
  Hit h=aim(self());
  Cmd c={.slot=-1,.bits=USE|DOWN};
  assert(!gate_use(self(),h,&c,-1) && page==PLAY);
  c.bits=USE;
  assert(gate_use(self(),h,&c,aimed_mob(self(),h)) && !(c.bits&USE));
  assert(page==WAYGATES && gateSource==k);
}
static int build_frame(int x,int z,int turns) {
  Player *p=self();
  Hit h=look_at(v(x+.5f,p->pos.y-.08f,z+.5f));
  int y=fl(p->pos.y),k=idx(x,y,z);
  assert(h.prev==k);
  Plan b=facing_plan(p,h,WAYGATE,turns);
  if (b.error) fprintf(stderr,"gate plan failed %s\n",b.error);
  assert(!b.error && b.n==10);
  act_tick((Cmd){.slot=-1,.bits=USE|plan_bits(WAYGATE,turns)});
  assert(nc==b.n && world[k]==STAR && gate_stride(k));
  for(int i=0;i<b.n;i++) assert(gate_for(b.cells[i])==k);
  return k;
}
static void arrived(int k) {
  assert(dist(self()->pos,threshold(k))<.02f);
  assert(!blocked(self()->pos) && !self()->vy && strstr(self()->note,"WAYGATE "));
}
static void denied(Player *p,int k) {
  V q=p->pos; int hp=p->hp;
  command(p,WAY_TRIP,k);
  assert(!dist(p->pos,q) && p->hp==hp);
}
static void circuit(void) {
  new_mode(2);
  Player *p=self();
  button(6); button(9);
  assert(page==PLANS);
  for(int i=WAYGATE;i<PLAN_COUNT;i++) { cur=i; photo(shapes[i]); }
  cur=WAYGATE;
  button(0);
  assert(pattern==WAYGATE && p->belt[p->slot]==BOARD);
  int first=build_frame(64,69,0);
  assert(gateCount==1);
  look_at(v(64.5f,18.5f,69.5f));
  use_gate(first); photo("alone");
  button(0); assert(page==WAYGATES);
  button(1);
  // The other sites are a flat hilltop and a mine with clear paths.
  for (int z=52;z<=66;z++) for(int x=74;x<98;x++) for(int y=29;y<H;y++)
    put(x,y,z,y==29 ? GRASS : AIR);
  refresh_sky();
  p->pos=v(79.5f,30,62.5f);
  int b=build_frame(79,58,1);
  p->pos=v(91.5f,30,62.5f);
  int c=build_frame(91,58,0);
  assert(gateCount==3 && gate_stride(b)==W && gate_stride(c)==1);
  p->pos=v(64.5f,18,65.5f);
  look_at(v(64.5f,19.26f,69.5f));
  photo("gate");
  use_gate(first); button(1);
  look_at(v(63.5f,19.7f,69.5f));
  use_gate(first); photo("routes");
  assert(gateDestination==b);
  button(14); assert(gateDestination==c);
  button(14); assert(gateDestination==b);
  button(2);
  assert(page==PLAY && tracking==TRACK_PLACE+MY_PIN && s.waypoint[0]==b%(W*W)+1);
  use_gate(first);
  int axis=gate_stride(b),cap=b+3*W*W;
  nc=0;
  assert(change(cap,AIR) && gateCount==2 && !gate_stride(b));
  photo("changed");
  button(0);
  assert(page==WAYGATES && gateDestination==c && notice[0]);
  button(1);
  denied(p,b);
  assert(change(cap,BLOCK) && gateCount==3 && gate_stride(b)==axis);
  assert(change(b+W*W,SEA)); use_gate(first); button(0);
  assert(page==WAYGATES && strstr(notice,"BLOCKED")); photo("flood");
  button(1);
  denied(p,b);
  assert(change(b+W*W,AIR));
  // A creature, another player, water or a solid ceiling blocks arrival.
  Mob mob=s.crit[0];
  s.crit[0].pos=threshold(b);
  denied(p,b);
  s.crit[0]=mob;
  Player other=s.p[1];
  s.p[1].pos=threshold(b); s.p[1].active=1;
  denied(p,b);
  s.p[1]=other;
  assert(change(b+2*W*W,GLASS)); denied(p,b);
  assert(change(b+2*W*W,AIR));
  assert(change(b+W*W-1,BOARD) && change(b+W*W+1,BOARD));
  denied(p,b);
  assert(change(b+W*W+1,AIR));
  denied(p,-1); denied(p,SZ); denied(p,first); denied(p,0x7fffffff);
  s.anglers[0].timer=5; denied(p,c); s.anglers[0].timer=0;
  V old=p->pos;
  p->pos=v(64.5f,18,61.5f); denied(p,b);
  p->pos=old;
  int home=p->homeX,hp=p->hp;
  use_gate(first); button(0);
  assert(page==PLAY && p->homeX==home && p->hp==hp && p->yaw>1.5f && p->yaw<1.6f);
  arrived(b);
  assert(gate_feedback(true) && !gate_feedback(true));
  photo("arrival");
  act_tick((Cmd){.slot=-1,.dz=1});
  walk_to(82.5f,58.5f);
  look_at(v(79.5f,30.5f,58.5f));
  assert(gate_for(aim(p).k)==b);
  int id=slot;
  assert(savegame()); closeworld(); front();
  assert(!gateCount && openworld(basepath,id,0,0)==1);
  assert(!badmain && gateCount==3 && gate_for(aim(p).k)==b && p->homeX==home);
  // One guest command merged by the host while the owner's position stays fixed.
  s.p[1]=*p;
  V stay=p->pos;
  p->pos=v(86.5f,30,62.5f);
  Peer remote={.id=1};
  Cmd trip={.slot=-1,.op=WAY_TRIP,.item=first};
  assert(handle(&remote,2,(U*)&trip,sizeof trip));
  step();
  assert(dist(s.p[1].pos,threshold(first))<.03f && p->pos.x==86.5f);
  s.p[1]=other;
  p->pos=stay;
  assert(expand_world(2,0) && W==256 && gateCount==3);
  assert(gate_for(aim(p).k)==idx(79,30,58));
  assert(waystones[0]==idx(64,18,69));
  openpage(PLAY);
  use_gate(idx(79,30,58)); photo("wide"); button(0);
  arrived(idx(91,30,58));
  closeworld();
  puts("PASS waygates, all frame pieces, live changes, blocked and occupied exits, safe arrival, pin, save, guest travel and 256 expansion");
}
static void handmade(void) {
  generate(7811,2);
  for(int i=0;i<23;i++) {
    int x=10+4*i;
    int k=idx(x,39,11);
    Blueprint frame=blueprint(WAYGATE);
    for(int j=frame.n-1;j>=0;j--) {
      nc=0;
      assert(change(k+frame.parts[j].x+frame.parts[j].y*W*W,frame.parts[j].block));
    }
    assert(gateCount==i+1 && waystones[i]==k);
  }
  refresh_sky();
  assert(gateCount==23);
  nc=0;
  for(int i=22;i>=0;i--) {
    assert(change(waystones[i]+i%4*W*W+1,AIR));
    assert(gateCount==i);
  }
  assert(!gate_stride(-1) && !gate_stride(SZ) && !gate_stride(idx(0,0,0)));
  puts("PASS handmade reverse-order frames, cache growth, rebuild, post, light and foundation damage");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  strcpy(basepath,argv[1]); textures(); front();
  circuit(); handmade();
}
