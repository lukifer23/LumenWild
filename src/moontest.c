// Exercise the real room geometry, input selector, simulation and saves.
#define LW_BEFORE_UNDERWAY true
#define main lumenwild_entry
#include "main.c"
#undef main
static void moon_shot(const char *name) {
  paint();grab(basepath,name);assert(!done);
}
static void paths(void) {
  int reachable=0,mirrored=0,n=0;
  for(int id=0;id<MOON_BOARDS;id++) {
    const MoonMap *a=moonMaps+id;
    assert(strlen(a->floor)==49 && a->floor[a->start]=='P' && a->floor[a->nest]=='N');
    U depth[MOON_NODES];
    MoonHint h=moon_route(a,a->start,0,depth);
    assert(h.remaining==a->par);
    for(int q=0;q<MOON_NODES;q++) if(depth[q]!=255) {
      int c=q%49,p=q/49;
      U route[MOON_NODES];
      MoonHint next=moon_route(a,c,p,route);
      assert(next.remaining!=255 && moon_playable(id,c,p,depth[q]));
      reachable++;
      for(int m=0;m<4;m++) {
        int origin=moon_local(c,m);
        assert(moon_cell(id,moon_u(id,origin%7),112+origin/7)==origin);
        int remain=next.remaining,k=c,flowers=p;
        while(remain) {
          MoonHint hint=moon_route(a,k,flowers,route);
          assert(hint.remaining==remain && hint.direction>=0);
          int d=moon_direction(hint.direction,m);
          int at=moon_local(k,m),u=at%7,z=at/7,all=flowers;
          int dx=(int[]){0,1,0,-1}[d],dz=(int[]){1,0,-1,0}[d];
          while((unsigned)(u+dx)<7 && (unsigned)(z+dz)<7) {
            int j=moon_local(u+dx+7*(z+dz),m);
            if(a->floor[j]=='#') break;
            if(a->floor[j]=='1') all|=1;
            if(a->floor[j]=='2') all|=2;
            u+=dx;z+=dz;
          }
          int final=moon_step(a,k,hint.direction,&flowers);
          assert(k!=final && moon_local(final,m)==u+7*z && all==flowers);
          k=final;remain--;n++;
        }
        assert(k==a->nest && flowers==a->flowers);
        mirrored++;
      }
    }
  }
  printf("PASS 9 floors, %d reachable positions, %d mirrored solutions, %d slides with independent direction and flower checks\n",reachable,mirrored,n);
}
static void stand_at(int i,int u,int y,int d) {
  Player *p=self();
  p->pos=v(shore_x(i,u,d)+.5f,y,shore_z(i,u,d)+.5f);
  p->yaw=i ? PI : PI*.5f;
  p->pitch=-.46f;
  assert(!blocked(p->pos));
  p->ttl=0;
}
static void claim(int i) {
  assert(!(s.far.trials[i]&4));
  stand_at(i,64,9,98);
  Hit h=look_at(v(shore_x(i,64,100)+.5f,10.5f,shore_z(i,64,100)+.5f));
  assert(h.k==shore_cell(i,64,10,100) && world[h.k]==LENS);
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(world[h.k]==SOCKET && (s.far.trials[i]&4));
}
static void enter_floor(int id) {
  int i=id/3;
  stand_at(i,moon_center(id),6,111);
  assert(near_moon(self()->pos)==id && moon_focus(self(),aim(self()))==id);
  freeze=0;
  next=(Cmd){.slot=-1};
  button(3);assert(page==MOON_BOARD && moonDesk.id==id);
}
static void execute_order(void) {
  assert(next.op==MOON_PLAY && valid_moon_order(next));
  int id=next.item/8;
  MoonGame *b=s.hollow.game+id;
  D old=b->revision;
  act_tick(next);next=(Cmd){.slot=-1};
  assert(b->revision==old+1 && moon_moving(b) && valid_moons(&s));
  if(!id && !b->best && b->action<=4) {
    // Both paints happen before the next tick. A previous camera pose
    // must never leave the stone stuck on the same interpolation value.
    bool effects=liveEffects;
    float render=renderFraction,pose=poseFraction;
    liveEffects=true;
    float before=0;
    for(int j=1;j<8;j++) {
      renderFraction=j/8.f;paint();
      float position=moon_progress(*b,poseFraction);
      assert(poseFraction==renderFraction && position>before);before=position;
    }
    liveEffects=effects;renderFraction=render;poseFraction=pose;
  }
  for(int i=0;i<MOON_SLIDE_TICKS;i++) {
    assert(board_live());
    act_tick((Cmd){.slot=-1});
  }
  assert(!board_live());
}
static void gold(int id) {
  const MoonMap *a=moonMaps+id;
  MoonGame *b=s.hollow.game+id;
  if(page==PLAY) enter_floor(id);
  assert(page==MOON_BOARD);
  for(int j=0;j<a->par;j++) {
    button(3);assert(moonDesk.hint>=0 && moonDesk.left==a->par-j);
    if(id==1 && !j) moon_shot("d-hint");
    button(0);execute_order();
  }
  assert(b->best==a->par && moon_done(a,*b) && valid(&s));
  if(id==2) moon_shot("e-gold");
  if(id==8) moon_shot("f-colony");
  button(1);assert(page==PLAY);
}
static void walk_local(int i,int u,int d) {
  walk_to(shore_x(i,u,d)+.5f,shore_z(i,u,d)+.5f);
  for(int n=0;n<9;n++) act_tick((Cmd){.slot=-1});
  assert(!blocked(self()->pos));
}
static void walk_floors(int i) {
  Player *p=self();
  stand_at(i,63,9,101);
  int life=p->hp;
  walk_local(i,64,102);
  walk_local(i,64,110);
  assert(fabsf(p->pos.y-6)<.05f);
  for(int r=0;r<3;r++) {
    int id=i*3+r,u=moon_center(id);
    walk_local(i,u,110);
    walk_local(i,u,112);
    assert(near_moon(p->pos)==id && moon_ready(&s,id));
    if(!r) {
      look_at(add(moon_point(id,45),v(0,2,0)));
      if(!i) moon_shot("g-roost");
    }
    walk_local(i,u,118);
    assert(fabsf(p->pos.y-6)<.05f && p->hp==life);
    walk_local(i,u,110);
  }
  walk_local(i,64,110);
  walk_local(i,64,103);
  assert(p->hp==life && fabsf(p->pos.y-9)<.05f && near_moon(p->pos)<0);
}
static void action_test(int id) {
  int i=id/3;
  const MoonMap *a=moonMaps+id;
  MoonGame *b=s.hollow.game+id;
  Player *p=self();
  U distance[MOON_NODES];
  MoonHint hint=moon_route(a,b->cell,b->petals,distance);
  int heading=moon_direction(hint.direction,moon_mirror(&s,id));
  stand_at(i,moon_center(id),6,115);
  int z=115+2*moonZ[heading],u=moon_center(id)+moon_hand(i)*2*moonX[heading];
  Hit h=look_at(v(shore_x(i,u,z)+.5f,5.95f,shore_z(i,u,z)+.5f));
  assert(near_moon(p->pos)==id && moon_heading(p,id)==heading && moon_focus(p,h)==id);
  Cmd stale=moon_order(id,heading+1);
  int old=b->cell;
  D stock=digest((U*)p->inv,sizeof p->inv);
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(b->cell!=old && b->slides==1 && b->action==hint.direction+1 && moon_moving(b));
  MoonGame after=*b;
  for(int j=0;j<MOON_SLIDE_TICKS+1;j++) act_tick(j==3 ? stale : (Cmd){.slot=-1,.bits=DIG});
  assert(!moon_moving(b) && !memcmp(&after,b,sizeof after) && stock==digest((U*)p->inv,sizeof p->inv));
  act_tick(stale);assert(!memcmp(&after,b,sizeof after));
  assert(valid_moons(&s));
  act_tick(moon_order(id,MOON_UNDO));
  assert(b->cell==old && !b->slides && valid_moons(&s));
  for(int j=0;j<MOON_SLIDE_TICKS;j++) act_tick((Cmd){.slot=-1});
}
static void upgrade(void) {
  front();slot=2;
  assert(!open_snapshot(basepath,2,1,31217,0,0,true) && expand_world_kind(4,0,true,false));
  put(63,11,63,BRICK);
  claim(1);
  assert(savegame() && !s.hollow.built && committedHeader.magic!=MAGIC);
  D sum=committedHeader.sum,before=digest(world,SZ);
  State t=s;
  closeworld();
  openpage(CREATE);
  assert(occupied==PRIMARY && !info.hollow.built && info.far.layout);
  button(2);
  assert(page==COPY_SLOT && !copyHollows);
  freeze=0;
  trigger_edge(0);
  assert(copyHollows && !copyHalls);
  destination=3;
  moon_shot("h-copy");
  button(0);
  assert(slot==3 && page==CREATE && info.hollow.built);
  assert(openworld(basepath,slot,1,0)==1 && !movedOnLoad && s.hollow.built && committedHeader.magic==MOON_MAGIC);
  assert(at(63,11,63)==BRICK && s.far.trials[1]==t.far.trials[1] && moon_ready(&s,3) && valid_hollows(&s,world));
  State joined=s;
  joined.hollow=t.hollow;
  assert(!memcmp(&joined,&t,sizeof t));
  closeworld();
  assert(openworld(basepath,2,1,0)==1 && committedHeader.sum==sum && !s.hollow.built && digest(world,SZ)==before);
  int k=moon_index(2,72,7,115);
  assert(change(k,GLASS) && savegame());
  sum=committedHeader.sum;
  closeworld();
  const char *err=copy_projects(basepath,2,4,PRIMARY,sum,0,false,ADD_HOLLOWS);
  assert(err && strstr(err,"HOLLOW SITE") && empty_slot(basepath,4));
  assert(openworld(basepath,2,1,0)==1 && world[k]==GLASS && committedHeader.sum==sum);
  closeworld();
  puts("PASS old wide island to separate new slot, salt lens kept, player edit cancels, both original checksums untouched");
}
static void generation(void) {
  for(int layout=1;layout<=GEOLOGIES;layout++) for(int n=0;n<3;n++) {
    generate(4901+layout*17+n,n%3);
    assert(expand_world_kind(layout,0,true,false));
    s.far.trials[1]|=4;
    State t=s;
    memcpy(work,world,SZ);
    assert(!restore_hollows(&t,work) && valid_hollows(&t,work));
    int count=0;
    for(int k=0;k<SZ;k++) if(work[k]!=world[k]) { assert(inside_hollow(&t,k)); count++; }
    assert(count>3300);
    for(int y=14;y<H;y++) assert(!memcmp(work+y*W*W,world+y*W*W,W*W));
    s.p[2].pos=v(shore_x(2,64,115)+.5f,8,shore_z(2,64,115)+.5f);
    assert(survey_hollows(&s,world));
  }
  puts("PASS 18 old mines across six archipelagos, unchanged surface, all edits within the shell, offline seats protected");
}
static void solve_mines(void) {
  slot=1;
  assert(!open_snapshot(basepath,1,1,1701,0,0,true));
  assert(expand_world(1,FAIR_SKIES) && valid(&s) && valid_hollows(&s,world));
  openpage(PLAY);
  s.tick=3600;
  stand_at(0,63,9,100);
  moon_shot("a-arch");
  enter_floor(0);button(0);assert(!next.op);button(1);
  for(int i=0;i<3;i++) {
    claim(i);walk_floors(i);action_test(3*i);
    for(int j=0;j<3;j++) {
      int id=i*3+j;
      enter_floor(id);
      if(id==0) {
        button(1);moon_shot("b-floor");enter_floor(id);
        moon_shot("c-map");
        button(3);button(0);execute_order();
        assert(s.hollow.game[0].slides==1);
        button(2);execute_order();
        assert(!s.hollow.game[0].slides && s.hollow.game[0].cell==moonMaps[0].start);
        button(2);assert(!next.op);
        button(6);assert(moonDesk.confirm);button(1);
        assert(page==MOON_BOARD && !moonDesk.confirm);
      }
      gold(id);
    }
    assert(wings(&s)==i+1);
    assert(savegame() && committedHeader.magic==MOON_MAGIC);
    Hollows old=s.hollow;
    closeworld();
    assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && !memcmp(&old,&s.hollow,sizeof old));
    openpage(PLAY);
  }
  printf("PASS all nine gold floors, undo, cancel, three rescued colonies, save and reopen after every island\n");
}
#include "moonlink.h"
#include "moonstress.h"
#include "wingchecks.h"
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<500 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) {peers[j].fd=-1;in[j]=(Cmd){.slot=-1};}
  textures();front();paths();solve_mines();moon_link();save_boundary();floor_checks();wing_cues();scout_checks();closeworld();upgrade();generation();
  return 0;
}
