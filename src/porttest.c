// Finish each port as a walker with the initial Expedition inventory.
// All moves use real simulation commands, including boarding and returning.
#define main lumenwild_entry
#include "main.c"
#undef main
static Tile center;
static int island,kind;
static V local(float x,float y,float z) {
  return v(center.x+x+.5f,y,center.z+z+.5f);
}
static CloudRun *run(void) { return s.cloud.run; }
static void hold(int n,int bits) {
  for(int j=0;j<n;j++) act_tick((Cmd){.slot=-1,.bits=bits});
}
static void deck(float x,float z) {
  walk_to(center.x+x+.5f,center.z+z+.5f);
}
static void photo(const char *scene) {
  char file[72];
  snprintf(file,sizeof file,"%d-%s",kind,scene);
  paint(); grab(basepath,file);
  assert(!done);
}
static void resume(void) {
  assert(valid(&s) && !blocked(self()->pos));
  CloudRun record=*run();
  V q=self()->pos;
  D digestBefore=digest(world,SZ);
  assert(savegame() && s.hollow.built && committedHeader.magic==MOON_MAGIC);
  assert(openworld(basepath,slot,0,0)==1 && !memcmp(&record,run(),sizeof record));
  assert(!movedOnLoad && dist(self()->pos,q)==0 && digestBefore==digest(world,SZ));
}
static void mirrors(void) {
  for(int j=0;j<3;j++) {
    Tile q=ports[kind].mark[j];
    if (!j) deck(-5,9);
    else {
      if (j==1) deck(-5,0);
      deck(q.x>0 ? 5 : -5,q.z+3);
    }
    Hit h=look_at(local(q.x,37.5f,q.z));
    assert(h.k>=0 && world[h.k]==MIRROR && sun_focus(self(),center)==j);
    if (!j) photo("focus");
    int f=0;
    while(!(run()->marks&(1<<j))) {
      assert(++f<=3);
      hold(1,USE);
    }
    if(!j) resume();
  }
}
static void hop(int x,int z) {
  Player *p=self();
  V a=local(x,36,z);
  for(int i=0;i<38;i++) {
    float dx=a.x-p->pos.x,dz=a.z-p->pos.z;
    if (p->ground && hypotf(dx,dz)<.05f) return;
    float s=fmaxf(.1965f,hypotf(dx,dz));
    float a=cosf(p->yaw),b=sinf(p->yaw);
    act_tick((Cmd){.slot=-1,.dx=(a*dx+b*dz)/s,.dz=(b*dx-a*dz)/s,.bits=SPRINT|(!i ? JUMP : 0)});
    if(run()->finished) return;
  }
  printf("Missed lily %d %d at %.2f %.2f %.2f marks %d\n",x,z,p->pos.x-center.x,p->pos.y,p->pos.z-center.z,run()->marks);
  assert(0);
}
static void lilies(void) {
  const Tile path[]={{-4,9},{-8,9},{-8,5},{-8,1},{-8,-3},{-8,-7},{-4,-7},{0,-7},{4,-7},{8,-7},{8,-3}};
  for (int i=0;i<LEN(path);i++) {
    hop(path[i].x,path[i].z);
    if (i==2) { resume(); photo("lilies"); }
  }
}
static void skid(void) {
  static const char *solutions[]={"WNSENWNW","ENSWNENE","ENESWSWNE","NEWNENWSWS",
                                  "NESWSESEN","ENWESWNWN","NWSNESENES","WNSENWNW"};
  _Static_assert(LEN(solutions)==LEN(ice_layouts),"cover every stop pattern");
  const char *path=solutions[ice_layout(s.seed)];
  for(int j=0;path[j];j++) {
    const char *directions="NESW";
    int u=strchr(directions,path[j])-directions;
    Tile q=cardinal[u];
    act_tick((Cmd){.slot=-1,.dx=q.x,.dz=-q.z});
    if(j==1) { assert(run()->slide); resume(); }
    for(int i=0;run()->slide;i++) {
      assert(i<78 && !blocked(self()->pos));
      hold(1,0);
    }
    if(j==2) photo("glacier");
  }
}
// Route with a body on the actual generated floor. Diagonal cracks
// cannot shortcut a corner.
static void maze_path(Tile q) {
  int queue[729],prev[729]={0};
  int start=fl(self()->pos.x)-center.x+13+(fl(self()->pos.z)-center.z+13)*27;
  int goal=q.x+13+(q.z+13)*27;
  int head=0,tail=0;
  queue[tail++]=start;
  prev[start]=-1;
  while(head<tail && !prev[goal]) {
    int k=queue[head++],x=k%27-13,z=k/27-13;
    for(int j=0;j<4;j++) {
      int a=x+cardinal[j].x,b=z+cardinal[j].z,m=a+13+(b+13)*27;
      if(abs(a)>12 || abs(b)>12 || prev[m] || blocked(local(a,36,b))) continue;
      prev[m]=k;
      queue[tail++]=m;
    }
  }
  assert(prev[goal]);
  int n=0;
  for(int k=goal;k!=start;k=prev[k]) queue[n++]=k;
  while(n && !run()->finished) {
    int k=queue[--n];
    V q=local(k%27-13,36,k/27-13);
    for(int s=0;!run()->finished && dist(q,self()->pos)>.01f;s++) {
      assert(s<10);
      V d=add(q,mul(self()->pos,-1));
      float scale=fmaxf(.131f,hypotf(d.x,d.z));
      act_tick((Cmd){.slot=-1,.dx=d.x/scale,.dz=-d.z/scale});
    }
  }
}
static void hedge(void) {
  for(int j=0;j<3;j++) if(!(run()->marks&(1<<j))) {
    maze_path(ports[kind].mark[j]);
    if (!j) { assert(run()->marks&1); resume(); photo("path"); }
  }
}
static void kiln(void) {
  for(int j=0;j<3;j++) {
    Tile q=ports[kind].mark[j];
    if(j==2) deck(7,-5);
    deck(q.x,q.z);
    for(int k=0;!(run()->marks&(1<<j));k++) { assert(k<170); hold(1,0); }
    if(!j) { resume(); photo("forge"); }
  }
}
static void swim(int x,int z) {
  V a=local(x,33,z);
  Player *p=self();
  for(int i=0;i<190;i++) {
    float dx=a.x-p->pos.x,dz=a.z-p->pos.z;
    if ((hypotf(dx,dz)<.01f && p->pos.y<33.45f) || run()->finished) return;
    float s=fmaxf(.131f,hypotf(dx,dz));
    act_tick((Cmd){.slot=-1,.dx=dx/s,.dz=-dz/s,.bits=DOWN});
  }
  printf("Stuck diving to %d %d at %.2f %.2f %.2f\n",x,z,p->pos.x-center.x,p->pos.y,p->pos.z-center.z);
  assert(0);
}
static void pool(void) {
  swim(0,4); swim(-8,4); resume(); photo("reef");
  hold(43,JUMP);
  swim(-8,4); swim(0,4); swim(0,-8);
  hold(43,JUMP);
  swim(0,-8); swim(0,4); hold(43,JUMP);
  swim(0,4); swim(8,4);
  assert(!run()->strikes);
}
static void tour(void) {
  int score=self()->score;
  act_tick((Cmd){.slot=-1,.op=FERRY,.item=island+1});
  assert(coast_at(self()->pos)==island);
  Mob *guide=s.cloud.guide+island;
  look_at(add(guide->pos,v(0,1.3f,0)));
  assert(guide_aim(self())==island);
  kind=port_kind(island);
  center=cloud_center(island);
  photo("guide");
  act_tick((Cmd){.slot=-1,.op=SKY_TRIP,.item=island+1});
  assert(aloft(0) && valid(&s));
  photo("deck");
  switch(kind) {
    case SAFFRON: mirrors(); break;
    case FEN: lilies(); break;
    case GLACIER: skid(); break;
    case JADE_HILLS: hedge(); break;
    case CINDER_RIFT: kiln(); break;
    case REEF: pool(); break;
  }
  printf("%s marks %d time %.2f s penalties %u\n",ports[kind].name,run()->marks,course_time(run())/30.,run()->strikes);
  assert(run()->finished && run()->marks==7 && course_time(run())==s.cloud.best[island] &&
         self()->score==score+250 && !self()->deaths && valid(&s));
  photo("win");
  resume();
  act_tick((Cmd){.slot=-1,.op=SKY_TRIP});
  assert(!aloft(0) && near_port(self()->pos) && coast_at(self()->pos)==island);
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<495 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures(); front();
  for(slot=1;slot<=2;slot++) {
    assert(!openworld(basepath,slot,0,4117+slot));
    assert(expand_world(slot,FAIR_SKIES) && valid(&s));
    openpage(PLAY);
    for(island=0;island<3;island++) tour();
    assert(ports_won()==3 && savegame());
    closeworld();
  }
  puts("PASS six ports, initial Expedition gear, all movement, controls, clear, saves, records and return to dock");
}
