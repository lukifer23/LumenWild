// End-to-end Far Shores adventure. After world creation, every position
// and puzzle change comes from ordinary walking, tools or menu actions.
#define main lumenwild_entry
#include "main.c"
#undef main
static int island;
static void vista(const char *id) {
  if (island) return;
  paint(); grab(basepath,id); assert(!done);
}
static void road(int u,int d) {
  int x=shore_x(island,u,d),z=shore_z(island,u,d);
  for(int n=0;n<20;n++) {
    V a=self()->pos;
    float dx=x+.5f-a.x,dz=z+.5f-a.z,l=hypotf(dx,dz);
    if (l<.02f) break;
    float f=fminf(1,12/l);
    walk_to(a.x+dx*f,a.z+dz*f);
  }
  for(int k=0;k<12;k++) act_tick((Cmd){.slot=-1});
  assert(fabsf(self()->pos.x-x-.5f)<.05f && fabsf(self()->pos.z-z-.5f)<.05f);
  assert(!blocked(self()->pos));
}
static void point_at(int u,int y,int d) {
  int x=shore_x(island,u,d),z=shore_z(island,u,d);
  Hit h=look_at(v(x+.5f,y+.5f,z+.5f));
  if (h.k!=idx(x,y,z))
    printf("Miss %d %d %d hit %d %d %d from %.2f %.2f %.2f\n",x,y,z,h.k%W,h.k/(W*W),h.k/W%W,
           self()->pos.x,self()->pos.y,self()->pos.z);
  assert(h.k==idx(x,y,z));
}
static void use_target(void) {
  act_tick((Cmd){.bits=USE,.slot=-1});
  assert(valid(&s));
}
static void climb_steps(void) {
  road(60,61);road(60,64);road(36,64);road(36,60);
  point_at(33,20,62);vista("steps");
  road(32,60);
  road(32,68);
  road(24,68);
  road(24,60);
  road(31,60);
  road(30,62);
  point_at(28,36,64);vista("lens");
  use_target();
  assert(s.far.trials[island]==1 && world[shore_cell(island,28,36,64)]==SOCKET);
  int score=self()->score;
  use_target();
  assert(self()->score==score);
  // Descend the same way a player without boots can.
  road(31,60);
  road(24,60);road(24,68);road(32,68);road(32,60);
  road(36,60);road(36,64);road(60,64);
}
static void relaunch(void) {
  D seed=s.seed,sum=digest(world,SZ);
  Voyage remote=s.far;
  V saved=self()->pos;
  leave_island();button(6);button(0);
  assert(page==PLAY && W==256 && s.seed==seed && sum==digest(world,SZ));
  assert(dist(saved,self()->pos)<.01f && !memcmp(&s.far,&remote,sizeof remote));
}
static void prism_trial(void) {
  road(60,61);road(68,61);road(68,64);road(92,64);road(96,61);road(100,61);
  int bits=s.far.drums[island],key=0;
  if ((bits^prism_mask(0))==7) key=1;
  point_at(97+key*3,21,64);vista("prisms");
  use_target();
  assert(s.far.drums[island]==(bits^prism_mask(key)));
  relaunch();
  button(4);button(7);assert(page==CROSSINGS && cur==PRISMS);
  button(3);vista("hint");button(0);assert(page==PLAY);
  for(int n=0;n<3;n++) {
    int j=prism_hint(s.far.drums[island]);
    if (j<0) break;
    point_at(97+j*3,21,64);use_target();
  }
  assert(s.far.trials[island]==3 && s.far.drums[island]==7);
  use_target();
  assert(s.far.drums[island]==7);
  for(int j=0;j<3;j++) assert(world[shore_cell(island,97+j*3,21,64)]==GLEAM);
  road(96,61);road(92,64);road(68,64);road(68,67);road(64,67);
}
static void salt_trial(void) {
  road(64,78);
  for(int d=86;d<=93;d+=7) {
    road(64,d-2);
    int foot=20-(d-72)/2;
    for(int j=2;j>=0;j--) {
      point_at(64,foot+j,d);
      if (d==86 && j==2) vista("salt");
      int k=shore_cell(island,64,foot+j,d);
      assert(world[k]==VEIN);
      for(int n=0;n<30 && world[k];n++) act_tick((Cmd){.slot=-1,.bits=DIG});
      assert(world[k]==AIR);
    }
    road(64,d+1);
  }
  road(64,97);point_at(64,10,100);vista("mine");
  use_target();
  assert(s.far.trials[island]==7 && s.far.lights==(1<<island)-1);
  road(64,77);road(64,67);
}
static void complete_trip(void) {
  button(4);button(7);
  assert(page==CROSSINGS);
  while(ticket!=island+1) button(14);
  vista("crossings");
  button(2);
  assert(page==PLAY && coast_at(self()->pos)==island && near_port(self()->pos));
  assert(s.far.visits&(1<<island));
  vista("port");
  road(64,45);
  look_at(v(shore_x(island,64,64)+.5f,26,shore_z(island,64,64)+.5f));
  vista("tower");
  road(64,61);
  point_at(64,21,64);use_target();
  assert(!(s.far.lights&(1<<island)));
  climb_steps();
  prism_trial();
  salt_trial();
  point_at(64,21,64);use_target();
  assert(s.far.lights==(1<<(island+1))-1 && valid(&s));
  assert(can_glide()==(island>=1) && free_flight()==(island==2));
  for(int y=34;y<=37;y++) assert(world[shore_cell(island,64,y,64)]==SUNLIT);
  vista("lit");
  int score=self()->score;use_target();assert(self()->score==score);
  relaunch();
  printf("PASS pier, road, spiral, prisms, two salt walls, tower, saves and shared unlock on %s\n",
         coasts[coast_kind(s.far.layout,island)].name);
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);setbuf(stdout,NULL);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();front();seed=9324;
  button(10);button(14);choose_row(entries()-1);
  assert(s.mode==1 && s.far.layout==1);
  for(island=0;island<3;island++) complete_trip();
  button(4);button(7);while (ticket) button(14);
  island=0;
  vista("victory");
  button(2);
  assert(coast_at(self()->pos)==-1 && near_port(self()->pos) && !self()->deaths);
  act_tick((Cmd){.bits=FLY,.slot=-1});assert(self()->fly);
  leave_island();
  puts("PASS all nine trials by gameplay commands, no teleport fixtures, no deaths, return flight unlocked");
}
