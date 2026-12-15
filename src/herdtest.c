// Controller-independent routes. Worlds, terrain changes, peer state and
// every write are confined to the disposable directory passed by test.sh.
#define main lumenwild_entry
#include "main.c"
#undef main
static const Cmd neutral={.slot=-1};
#include "pasturetest.h"
static void bond_animal(void) {
  Player *p=self();
  Bond *b=s.herd;
  assert(!companion(0));
  int request=care_request(0,BEFRIEND,0);
  int berries=p->inv[BUSH];
  p->inv[BUSH]=0;
  command(p,CARE,request);
  assert(!companion(0));
  p->inv[BUSH]=berries;
  command(p,CARE,request);
  assert(b->order==LEADING && b->keeper==1 && p->inv[BUSH]==berries-1);
  assert(b->walked==TRAIL_FULL && b->name[0] && !fight_target(0));
  command(p,CARE,request);
  assert(p->inv[BUSH]==berries-1 && valid(&s));
  land_blow(p,0,7,4,0);
  assert(s.crit[0].hp==3);
  act_tick((Cmd){.slot=-1,.bits=DIG});
  assert(s.crit[0].hp==3 && !p->mine && !p->cool);
}
static void area(void) {
  generate(1701,1);
  for(int j=0;j<N;j++) in[j]=neutral;
  openpage(PLAY);
  pasture_field();
  bond_animal();
}
static void move_check(void) {
  Mob *m=s.crit;
  V a=m->pos;
  act_tick(neutral);
  assert(dist(m->pos,a)<=.251f);
  if(terrain_overlap(m->pos,body(m)) || get(m->pos)==SEA)
    printf("Unsafe t%u %.3f,%.3f,%.3f -> %.3f,%.3f,%.3f leg %u\n",
      s.tick,a.x,a.y,a.z,m->pos.x,m->pos.y,m->pos.z,s.herd[0].leg);
  assert(!terrain_overlap(m->pos,body(m)) && get(m->pos)!=SEA);
  assert(!actor_collision(m->pos,body(m),NULL,m));
  assert(valid_herd(&s));
}
static void reach_player(void) {
  for(int t=0;t<320;t++) {
    if (beside(s.crit[0].pos,self()->pos)) return;
    move_check();
  }
  V q=s.crit[0].pos;
  printf("Route stopped at %.3f %.3f %.3f mode %d retry %d leg %u\n",
         q.x,q.y,q.z,s.herd[0].order,s.herd[0].retry,s.herd[0].leg);
  assert(false);
}
static void fences(void) {
  area();
  Player *p=self();Mob *m=s.crit;
  // A three-sided pen. Reach the exit behind the animal and come
  // around the outside, even though every first step gets farther away.
  for(int y=33;y<=34;y++) {
    for(int z=76;z<=82;z++) put(59,y,z,BOARD);
    for(int x=55;x<59;x++) { put(x,y,76,BOARD);put(x,y,82,GLASS); }
  }
  p->pos=v(63.5f,33,79.5f);
  reach_player();
  assert(m->pos.x>60);
  // One dry tile across a ravine. A shut door and then a passing
  // player must stop the animal without it dropping from the bridge.
  area();
  for(int z=64;z<99;z++) for(int x=59;x<=62;x++) if (z!=79) put(x,32,z,AIR);
  for(int z=64;z<99;z++) if(z!=79) put(60,32,z,SEA);
  put(61,33,79,DOOR);put(61,34,79,DOOR_TOP);
  p->pos=v(65.5f,33,79.5f);
  for(int t=0;t<80;t++) { move_check();assert(m->pos.x<60.61f); }
  put(61,33,79,OPEN_DOOR);put(61,34,79,OPEN_TOP);
  s.p[1].active=1;s.p[1].pos=v(61.5f,33,79.5f);
  for(int t=0;t<80;t++) { move_check();assert(m->pos.x<60.85f); }
  s.p[1].active=0;
  reach_player();
  puts("PASS grazers detour around a pen, respect both door states, a drop, water and another player on a narrow bridge");
}
static void stairs(void) {
  area();
  for(int x=40;x<75;x++) for(int y=33;y<=36;y++) {
    put(x,y,78,ROCK);put(x,y,80,ROCK);
  }
  Mob *m=s.crit;
  self()->pos=v(66.5f,33,79.5f);
  put(59,33,79,ROCK);
  put(58,35,79,BOARD);
  for(int n=0;n<60;n++) { move_check();assert(m->pos.x<58.61f && m->pos.y==33); }
  put(58,35,79,AIR);
  bool rose=false,changed=false;
  for(int n=0;n<160;n++) {
    move_check();
    if(m->pos.y>33.99f) rose=true;
    if(!changed && m->pos.x>60.1f) {
      put(62,33,79,GLASS);put(62,34,79,GLASS);
      changed=true;
    }
    assert(m->pos.x<61.61f);
  }
  assert(rose && changed && m->pos.y==33);
  put(62,33,79,AIR);put(62,34,79,AIR);
  reach_player();
  puts("PASS low roof stops a one-block lift, vertical steps clear the edge, a new wall stops the same route and removal permits it");
}
static void tag(Player *p,int i,int action,int value) {
  face_animal(p,i);
  assert(paw_focus(p)==i);
  command(p,CARE,care_request(i,action,value));
}
static void approach(int i,int side) {
  Player *p=s.p+side;
  p->active=1;
  p->pos=add(s.crit[i].pos,side ? v(-1.85f,0,0) : v(0,0,1.85f));
  p->vy=0;p->ground=1;
  face_animal(p,i);
  assert(paw_focus(p)==i);
}
static void find_cache(void) {
  tag(self(),0,SEEK_CACHE,0);
  Bond *b=s.herd;
  assert(b->order==SEARCHING && b->scent);
  for(int j=0;j<180 && b->order!=POINTING;j++) move_check();
  assert(b->order==POINTING && dist(s.crit[0].pos,paw_center(b->scent))<.1f);
  approach(0,0);
}
static void treasure(void) {
  front();
  assert(!openworld(basepath,1,1,1701));
  openpage(PLAY);pasture_field();
  assert(savegame() && committedHeader.magic==SKY_MAGIC);
  D original=committedHeader.sum;
  bond_animal();
  Player *p=self();
  tag(p,0,SEEK_CACHE,0);
  Bond *b=s.herd;
  assert(b->order==SEARCHING);
  for(int i=0;i<3;i++) move_check();
  assert(b->leg && valid(&s));
  Bond prior=*b;
  Mob prev=s.crit[0];
  assert(savegame() && committedHeader.magic==HERD_MAGIC);
  assert(openworld(basepath,1,1,0)==1 && !memcmp(b,&prior,sizeof prior) &&
         !memcmp(s.crit,&prev,sizeof prev));
  for(int i=0;i<130 && b->order!=POINTING;i++) move_check();
  assert(b->order==POINTING);
  approach(0,0);
  int op=care_request(0,OPEN_CACHE,0);
  p->inv[COPPER]=998;
  command(p,CARE,op);
  assert(!b->finds && b->order==POINTING && p->inv[COPPER]==998);
  p->inv[COPPER]=0;
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(b->finds==1 && b->order==LEADING && p->inv[COPPER]==2 && !b->walked);
  command(p,CARE,op);
  assert(b->finds==1 && p->inv[COPPER]==2);
  tag(p,0,SEEK_CACHE,0);
  assert(!b->scent && b->order==LEADING);
  for(int i=0;i<3;i++) {
    p->pos.x=i%2 ? 46.5f : 68.5f;
    reach_player();
  }
  assert(b->walked==TRAIL_FULL);
  approach(0,0);
  find_cache();
  assert(buried_gift(0).item==FRUIT);
  int fruit=p->inv[FRUIT];
  tag(p,0,OPEN_CACHE,0);
  assert(p->inv[FRUIT]==fruit+3 && b->finds==2);
  b->walked=TRAIL_FULL;
  find_cache();
  tag(p,0,OPEN_CACHE,0);
  assert(grazer_rank(b)==3);
  b->walked=TRAIL_FULL;
  find_cache();
  assert(buried_gift(0).amount==6);
  tag(p,0,OPEN_CACHE,0);
  tag(p,0,CHANGE_COLLAR,COLLARS-1);
  char name[ISLE_NAME]="HONEY CAKE";
  assert(name_grazer(p,0,b->name,name));
  assert(savegame() && openworld(basepath,1,1,0)==1 && !strcmp(b->name,name));
  assert(b->finds==4 && b->collar==COLLARS-1 && grazer_rank(b)==3);
  char path[710];
  snprintf(path,sizeof path,"%s.pre38-%08x",savefile,original);
  State t;
  assert(loadfile(path,&t)==1 && !t.herd[0].name[0] && t.p[0].inv[BUSH]==4);
  closeworld();
  puts("PASS search in motion survives a save, blocked award, one claim, 16-block recharge, terrain gifts, double finds, name and earlier archive");
}
static void barn(void) {
  area();Player *p=self();
  Bond *b=s.herd;
  tag(p,0,SET_MAT,0);assert(!b->home);
  put(57,32,81,WOOL);
  tag(p,0,SET_MAT,0);
  assert(b->home==paw_tile(57,33,81) && b->order==AT_HOME);
  assert(dig_limit(p,idx(57,32,81)));
  p->pos.x=59.5f;
  for(int i=0;i<70;i++) move_check();
  assert(dist(s.crit[0].pos,paw_center(b->home))<.05f && !sheltered_grazer(0));
  s.tick=DAY-1;move_check();assert(!b->gifts);
  put(57,35,81,GLASS);
  assert(sheltered_grazer(0));
  for(int day=2;day<=6;day++) { s.tick=DAY*day-1; move_check(); }
  assert(b->gifts==3);
  p->inv[WOOL]=997;
  tag(p,0,TAKE_WOOL,0);
  assert(b->gifts==3 && p->inv[WOOL]==997);
  p->inv[WOOL]=15;
  tag(p,0,TAKE_WOOL,0);tag(p,0,TAKE_WOOL,0);
  assert(!b->gifts && p->inv[WOOL]==18);
  tag(p,0,LEAD,0);
  p->pos.x+=9;
  reach_player();
  tag(p,0,GO_HOME,0);
  for(int i=0;i<210;i++) move_check();
  assert(sheltered_grazer(0));
  approach(0,0);
  tag(p,0,FORGET_MAT,0);
  assert(!b->home && b->order==STAYING);
  puts("PASS home mat, shelter and dawn, cap, full pack, exact collection and return on foot");
}
static void co_op(void) {
  area();
  memset(s.herd,0,sizeof s.herd);s.crit[0].wait=0;
  Player *host=self(),*guest=s.p+1;
  approach(0,0);approach(0,1);
  int cost=guest->inv[BUSH],h=host->inv[BUSH];
  Cmd adopt={.op=CARE,.slot=-1,.item=care_request(0,BEFRIEND,0)};
  Peer peer={.id=1};
  assert(handle(&peer,2,(U*)&adopt,BASIC_CMD));
  act_tick(adopt);
  Bond *b=s.herd;
  assert(host->inv[BUSH]==h-1 && guest->inv[BUSH]==cost && b->keeper==1);
  tag(guest,0,LEAD,0);assert(b->keeper==1);
  tag(host,0,WAIT_HERE,0);
  tag(guest,0,LEAD,0);assert(b->keeper==2);
  U payload[1+ISLE_NAME*2]={0};
  memcpy(payload+1,b->name,ISLE_NAME);
  memcpy(payload+1+ISLE_NAME,"TARO",4);
  assert(!handle(&peer,PET_NAME_PACKET,payload,sizeof payload-1));
  payload[1+ISLE_NAME]='?';
  assert(!handle(&peer,PET_NAME_PACKET,payload,sizeof payload));
  payload[1+ISLE_NAME]='T';
  assert(handle(&peer,PET_NAME_PACKET,payload,sizeof payload) && !strcmp(b->name,"TARO"));
  payload[1+ISLE_NAME]='B';
  assert(handle(&peer,PET_NAME_PACKET,payload,sizeof payload) && !strcmp(b->name,"TARO"));
  State copy=s;
  switch_owner(&copy,1);
  assert(copy.herd[0].keeper==1 && b->keeper==2 && valid(&copy));
  copy.herd[0].home=0xffffff;assert(!valid(&copy));copy=s;
  copy.herd[0].order=POINTING;assert(!valid(&copy));copy=s;
  copy.herd[0].walked=TRAIL_FULL+1;assert(!valid(&copy));copy=s;
  copy.herd[1]=*b;assert(!valid(&copy));copy=s;
  copy.herd[0].name[0]=' ';assert(!valid(&copy));copy=s;
  copy.herd[FERN]=*b;copy.herd[0]=(Bond){0};assert(!valid(&copy));
  tag(guest,0,WAIT_HERE,0);
  guest->active=0;
  find_cache();
  approach(0,1);
  Cmd claim={.slot=-1,.op=CARE,.item=care_request(0,OPEN_CACHE,0)};
  int before=guest->inv[COPPER]+host->inv[COPPER];
  assert(handle(&peer,2,(U*)&claim,BASIC_CMD));
  act_tick(claim);
  assert(b->finds==1 && guest->inv[COPPER]+host->inv[COPPER]==before+2);
  puts("PASS competing adoption, lead, rename, stale and invalid packets, copy owner, record validation and one award for a simultaneous claim");
}
#include "pasturecases.h"
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<530 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures();front();fences();stairs();treasure();barn();co_op();first_den();portraits();countryside();
  return 0;
}
