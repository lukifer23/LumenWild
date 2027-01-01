#define main lumenwild_entry
#include "main.c"
#undef main
static int shots;
static void picture(const char *name) { if (shots) { paint();grab(basepath,name); assert(!done); } }
static void restart(void) {
  Voyage a=s.far;
  V q=self()->pos;
  leave_island();button(6);button(0);
  assert(page==PLAY && !memcmp(&a,&s.far,sizeof a) && dist(q,self()->pos)<.001f);
}
static int course(int id,bool reload) {
  Player *p=s.p+id;
  assert(s.far.sailing[id] && s.far.time[id]==1);
  for(int j=0;j<4000 && s.far.time[id];j++) {
    int i=s.far.gate[id];
    assert(i<LEN(channel));
    if (j==4) { picture("line"); third=1;picture("board");third=0; }
    if (j==146) {picture("sprint");third=1;picture("arch");third=0;}
    if (j==405 && reload) restart();
    float dx=channel[i].x+.5f-p->pos.x,dz=channel[i].z+.5f-p->pos.z;
    float angle=limit(remainderf(atan2f(dx,-dz)-p->yaw,2*PI),-.084f,.084f);
    in[id]=(Cmd){.slot=-1,.bits=j%2 ? JUMP : 0,.yaw=angle,.dz=1};
    step();
    assert(!terrain_overlap(p->pos,boardBody) && on_water(p->pos));
    if (j==3999) printf("Stopped at %.2f %.2f going to gate %d at %d %d\n",p->pos.x,p->pos.z,i+1,channel[i].x,channel[i].z);
  }
  assert(s.far.best[id]>500 && !s.far.time[id] && !s.far.gate[id]);
  assert(valid(&s));
  return s.far.best[id];
}
static void collision_test(void) {
  generate(723,1);
  expand_world(4,0);
  Player *p=self();
  p->pos=v(132.5f,14.75f,64.5f);p->yaw=PI;
  act_tick((Cmd){.bits=FLY,.slot=-1});
  assert(s.far.sailing[0]);
  for(int x=129;x<=135;x++) put(x,15,70,GLASS);
  for(int n=0;n<50;n++) act_tick((Cmd){.bits=JUMP,.dz=1,.slot=-1});
  assert(p->pos.z>=69 && p->pos.z<=69.531f && !terrain_overlap(p->pos,boardBody));
  for(int x=129;x<=135;x++) put(x,15,70,AIR);
  Player *other=s.p+1;
  other->active=1;
  embark(other,v(132.5f,SEA_LINE+.02f,74.5f));
  for(int n=0;n<20;n++) act_tick((Cmd){.dz=1,.slot=-1});
  assert(p->pos.z>=73 && p->pos.z<=73.561f && !actor_collision(p->pos,boardBody,p,NULL));
  assert(occupied_by(132,16,74));
  act_tick((Cmd){.bits=DOWN,.slot=-1});
  assert(!s.far.sailing[0] && p->pos.y>15.1f);
  p->pos=v(132.5f,14.1f,63.5f);
  put(132,16,63,BLOCK);
  act_tick((Cmd){.bits=FLY,.slot=-1});
  assert(!s.far.sailing[0] && !blocked(p->pos));
  // Cross the original edge, turn and return. The home waterline is
  // immutable in an expanded copy, so the new sea must meet it exactly.
  int row=-1;
  for(int z=25;z<123 && row<0;z++) {
    bool open=true;
    for(int x=123;x<=134;x++) if (!board_space(p,v(x+.5f,15.02f,z+.5f))) open=false;
    if (open) row=z;
  }
  assert(row>0);
  p->pos=v(124.5f,14.6f,row+.5f);
  p->yaw=PI*.5f;
  act_tick((Cmd){.slot=-1,.bits=FLY});
  for(int n=0;n<27;n++) act_tick((Cmd){.slot=-1,.dz=1});
  assert(p->pos.x>130 && s.far.sailing[0]);
  for(int n=0;n<24;n++) act_tick((Cmd){.slot=-1,.dz=-1});
  assert(p->pos.x<127 && s.far.sailing[0]);
  puts("PASS both directions across the home/outer waterline");
  puts("PASS boosted wall, crew collision, dismount, low roof and placement");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);setbuf(stdout,NULL);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();front();seed=3426;
  button(10);button(14);choose_row(entries()-1);shots=1;
  button(4);button(7);button(13);
  assert(page==CROSSINGS && !ticket);button(3);
  int record=course(0,true);
  memset(in,0,sizeof in);
  restart();assert(s.far.best[0]==(D)record);
  button(4);button(7);while(ticket) button(14);picture("record");button(4);button(1);
  assert(page==PLAY);
  leave_island();shots=0;
  printf("PASS 14 gates in %.2f s including a reload, finish record reopened\n",record/30.f);
  collision_test();
  for(int j=1;j<=GEOLOGIES;j++) {
    memset(in,0,sizeof in);
    generate(318*j+6,1); assert(expand_world(j,0));
    for(int i=0;i<N;i++) {
      s.p[i].active=1;
      start_channel(s.p+i);
      if (!s.far.time[i]) printf("Could not start seat %d on layout %d\n",i,j);
      assert(s.far.time[i] && board_space(s.p+i,s.p[i].pos));
    }
    for(int i=0;i<N;i++) if (i!=j%N) s.p[i].active=0;
    course(j%N,false);
  }
  puts("PASS all layouts, four starting lanes and no obstacles between gates");
}
