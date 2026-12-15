#pragma once
// A player in the yard. All actions go through ordinary commands at
// default sensitivity. No direct aim changes, HP edits or forced kills.
static Cmd watch_walk(int id,V point,int focus) {
  Player *p=self();
  Cmd c={.slot=-1};
  V aimAt=id>=0 ? spirit_center(s.crit+id) : add(watch_center(),v(0,1,0));
  V delta=add(aimAt,mul(eyes(p),-1)),walk=add(point,mul(p->pos,-1));
  c.yaw=limit(remainderf(atan2f(delta.x,-delta.z)-p->yaw,2*PI),-.075f,.075f);
  c.pit=limit(atan2f(delta.y,hypotf(delta.x,delta.z))-p->pitch,-.06f,.06f);
  float yaw=p->yaw+c.yaw;
  float r=hypotf(walk.x,walk.z);
  if(r>.12f) {
    float speed=1/fmaxf(r,.55f);
    c.dx=limit((cosf(yaw)*walk.x+sinf(yaw)*walk.z)*speed,-1,1);
    c.dz=limit((sinf(yaw)*walk.x-cosf(yaw)*walk.z)*speed,-1,1);
  }
  if(p->hp<=7 && p->inv[BUSH]) c.bits|=ACT;
  if(id>=0) {
    Mob *m=s.crit+id;
    if(wisp_flare(id) && wisp_beat(id)>=50 && dist(m->pos,p->pos)<1.36f &&
       face_wisp(p,m) && !s.brace[0].cool) c.bits|=BRACE_TAP;
    if(attack_target(p,aim(p))>=0 && (focus!=STAR_ROD || !s.journey.charm[0].flight))
      c.bits|=DIG;
  }
  return c;
}
#include "watchcourse.h"
static void defend(void) {
  Player *p=self();
  V point;
  int target=watch_course(&point);
  int f=watchRun.focus;
  if(watchRun.eclipse && watchRun.health<=4 && p->inv[STAR]>=4 && beside_lamp()) button(2);
  else if(watchRun.delay) {
    if(watchRun.health<6 && p->inv[STAR]>=4 && beside_lamp()) button(2);
    else if(watchRun.delay<=170) button(11);
  }
  advance_watch(watch_walk(target,point,f));
}
static void defend_all(void) {
  int solved=0;
  for(int i=0;i<2*WATCH_SITES;i++) for(int j=0;j<FOCUS_COUNT;j++) {
    open_watch(i,j,false);
    assert(watch_row()==i && watchRun.eclipse==(i>=WATCH_SITES));
    assert(!terrain_overlap(self()->pos,person) && solid(get(add(self()->pos,v(0,-.1f,0)))));
    while(!watch_over()) defend();
    LanternWatch w=watchRun;
    solved+=w.won;
    printf("Watch %d %d   w%d %d ticks %d flame %d HP %d repairs %d catches %d\n",
          i,j,w.wave,w.cleared,w.elapsed,w.health,self()->hp,w.repairs,s.brace[0].catches);
    if(i==0 && j==1) photo("result");
    if(i==7 && j==2) {
      photo("eclipse-result");
      button(3);
      assert(watchRun.choosing && watchRun.eclipse && watch_row()==7);
      photo("eclipse-map");
    }
  }
  assert(solved==32);
  puts("PASS 32 combinations of four courts, four loadouts, standard and Eclipse");
}
