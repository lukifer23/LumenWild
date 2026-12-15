#pragma once
// Route shared by deterministic commands and the pad replay.
static int watch_course(V *goal) {
  Player *p=self();
  V home=watch_center();
  float best=1000;
  int target=-1;
  for(int i=FIRST_WISP;guard_row(i);i++) {
    Mob *m=s.crit+i;
    if(!m->hp) continue;
    float d=dist(m->pos,p->pos);
    float priority=d+(can_reach(m,p) ? 0 : 7);
    // From rod range interrupt a charge before it reaches the lamp.
    if (watchRun.focus==STAR_ROD && !(i&1))
      priority+=dist(m->pos,home)-d-3;
    if(i%2==0 && dist(m->pos,home)<2.7f) priority-=1.25f;
    if(priority<best) { best=priority;target=i; }
  }
  V point=add(home,v(-1.82f,0,1.64f));
  int f=watchRun.focus;
  if(target>=0) {
    V at=s.crit[target].pos;
    V d=add(at,mul(home,-1));
    if(!can_reach(s.crit+target,p)) {
      // Follow a tangent round the central lamp when it blocks the shot.
      V a=add(p->pos,mul(home,-1));
      float side=(a.x*d.z-a.z*d.x)>0 ? 1 : -1;
      float r=1.7f/fmaxf(.5f,hypotf(a.x,a.z));
      point=add(home,mul(v(a.x-side*a.z,0,a.z+side*a.x),r));
    } else if(dist(p->pos,at)<2.65f || (f==STAR_ROD && dist(p->pos,home)<2.8f)) point=p->pos;
    else if(dist(at,home)>4.5f) point=add(home,mul(d,3.f/dist(at,home)));
    else point=at;
  }
  *goal=point;
  return target;
}
