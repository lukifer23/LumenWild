#pragma once
// Violet wisps hunt the player. Ember wisps seek the flame unless
// intercepted or called away by a hit. Never send the beacon through
// the player simulation as a dummy second traveler.
static bool seeking_lamp(int i,float d) {
  return on_watch() && !(i&1) && guard_row(i) && !watchRun.taunt[i-FIRST_WISP] &&
         (d>=1.32f || !wisp_lane(i,self()));
}
// Both the charge trail and the strike stop at the first obstacle,
// including a traveler intercepting a rush at the foot of the lamp.
static Hit watch_ray(int i,V goal,V *delta) {
  V eye=spirit_center(s.crit+i);
  *delta=add(add(goal,v(0,.62f,0)),mul(eye,-1));
  Hit h=trace(eye,*delta,1,BODY_RAY);
  int other;
  if (h.k>=0 && light_path(-1,eye,*delta,i,1,&other)<h.t) h.k=-1;
  return h;
}
static bool watch_strike(Mob *m,int i,V goal,bool amber) {
  if (m->wait || wisp_beat(i)!=0) return false;
  V delta;
  Hit h=watch_ray(i,goal,&delta);
  if (h.k<0 || h.t*h.t*dot(delta,delta)>1.05f) return false;
  bool core=amber && h.k==idx(RING_X,RING_Y,RING_Z);
  if(!core && world[h.k]!=BOARD) return false;
  if (core) {
    if (!watchRun.health || watchRun.hit>8) return false;
    int damage=min(watchRun.health,watchRun.eclipse ? 2 : 1);
    watchRun.health-=damage;
    watchRun.lost+=damage;
    watchRun.cues|=LAMP_FALL;
    watchRun.hit=23;
  } else {
    if (!change(h.k,AIR)) return false;
    watchRun.cracks=v(h.k%W+.5f,h.k/(W*W)+.5f,h.k/W%W+.5f);
    watchRun.breach=14;
    watchRun.breaches++;
    watchRun.cues|=LAMP_BREACH;
  }
  m->wait=32;
  return true;
}
static void watch_approach(Mob *m,int i,Player *p,float d) {
  int k=i-FIRST_WISP;
  if (watchRun.taunt[k]) watchRun.taunt[k]--;
  bool amber=seeking_lamp(i,d);
  V goal=amber ? watch_center() : p->pos;
  if (amber) {
    goal.y=RING_Y;
    m->a=atan2f(goal.x-m->pos.x,m->pos.z-goal.z);
  }
  if (watch_strike(m,i,goal,amber)) return;
  if (amber) drift_wisp(m,i,goal,dist(m->pos,goal));
  else haunt(m,i,p,d);
}
