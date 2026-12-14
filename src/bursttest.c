// Three real building plans can fill one legacy update before player four
// gets a turn. Use generated terrain and the same command path as co-op.
#define main lumenwild_entry
#include "main.c"
#undef main
static void build_site(int i,int shape) {
  Player *p=&s.p[i];
  p->active=1;
  for(int z=15;z<110;z++) for(int x=12+30*i;x<38+30*i;x++) {
    int y=ground[x+z*W];
    p->pos=v(x+.5f,y,z+.5f);
    p->yaw=PI;
    p->pitch=-.5f;
    if(blocked(p->pos) || get(p->pos)==SEA) continue;
    Hit h=aim(p);
    if(h.prev!=idx(x,y,z+3) || victim(p,fminf(4,h.t))>=0) continue;
    int turns=shape==LOOKOUT ? i : 0;
    Plan b=facing_plan(p,h,shape,turns);
    if(b.error || !b.n) continue;
    Cmd c={.slot=-1,.bits=USE|plan_bits(shape,turns)},release={.slot=-1};
    if (i) {
      Peer sender={.id=i};
      assert(handle(&sender,2,(U *)&c,sizeof c));
      assert(handle(&sender,2,(U *)&release,sizeof release));
      assert((in[i].bits&BUILD_MASK)==plan_bits(shape,turns));
    } else in[i]=c;
    return;
  }
  assert(0);
}
static int face(Player *p,int x,int z,int block) {
  int y=ground[x+z*W];
  p->pos=v(x+.5f,y,z+2.5f);
  p->yaw=0;
  p->pitch=-.49f;
  Hit h=aim(p);
  assert(h.k==idx(x,y,z) && world[h.k]==block);
  return h.k;
}
static void run(const char *base,int id) {
  assert(openworld(base,id,2,1701)==0);
  Player *p=s.p+3;
  p->active=1;
  if(id==2) for(int i=0;i<3;i++) {
    face(p,px[i],pz[i],RELIC);
    in[3]=(Cmd){.slot=-1,.bits=USE};
    step();
    assert(s.seals==i+1);
  }
  int k=id==2 ? face(p,64,64,HEART) : face(p,px[0],pz[0],RELIC);
  if(id>=3) {
    for(int i=0;i<N;i++) build_site(i,id==3 ? GABLE : LOOKOUT);
  } else {
    build_site(0,INN);
    build_site(1,GREENHOUSE);
    build_site(2,PAVILION);
    in[3]=(Cmd){.slot=-1,.bits=USE};
  }
  static U before[MAX_CELLS];
  memcpy(before,world,SZ);
  State initial=s;
  step();
  printf("Edits %d seals %d won %d target %s\n",nc,s.seals,s.won,names[world[k]]);
  int expected=id>=3 ? RELIC : id==2 ? BEAM : LAMP;
  assert(world[k]==expected && nc==(id>=3 ? 100 : 65));
  assert(s.seals==(id>=3 ? 0 : id==2 ? 3 : 1));
  assert(s.won==(id==2));
  State after=s;
  D terrain=digest(world,SZ);
  assert(savegame());
  closeworld();
  // Transmit through a real stream and receive into the pre-tick world.
  int pair[2];
  assert(!socketpair(AF_UNIX,SOCK_STREAM,0,pair));
  listenfd=listener(0,"127.0.0.1");
  assert(listenfd>=0);
  setup(peers+1,pair[0]);
  peers[1].id=1;
  broadcast();
  netreset();
  memcpy(world,before,SZ);
  s=initial;
  client=joined=1;
  setup(peers,pair[1]);
  pump();
  assert(joined && !memcmp(&after,&s,sizeof s) && digest(world,SZ)==terrain);
  netreset();
  assert(openworld(base,id,0,0)==1 && !badmain && digest(world,SZ)==terrain);
  assert(world[k]==expected && s.won==(id==2));
  closeworld();
}
int main(int argc,char **argv) {
  assert(argc==2);
  setvbuf(stdout,NULL,_IONBF,0);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  run(argv[1],1);
  run(argv[1],2);
  run(argv[1],3);
  run(argv[1],4);
  puts("PASS four rotated lookouts and 100 stream edits with host command merging");
  puts("PASS four simultaneous gables with 100 edits");
  puts("PASS simultaneous inn, greenhouse, pavilion and quest action across stream and reload");
}
