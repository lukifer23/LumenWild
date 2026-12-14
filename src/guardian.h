#pragma once
// Hazards and their preview share one locked origin and target. Once the
// warning starts there is no further tracking, even when the target flees.
static const int charge_time[]={42,39,44,40},cast_time[]={36,11,13,12};
static const float ray_width=.72f,ray_length=15,ice_step=.37f,ice_edge=.42f,
                   pool_size=1.85f,root_width=.78f,root_reach=5;
static float pulse_size(const Hunt *h) {
  return (cast_time[FROST]-h->timer+1)*ice_step;
}
static V owl_aim(const Hunt *h) {
  V u=add(h->mark,mul(h->origin,-1));
  u.y=0;
  float f=sqrtf(dot(u,u));
  return f<.01f ? v(0,0,-1) : mul(u,1/f);
}
static bool inside_cast(const Hunt *h,V q) {
  int i=h->area-1;
  V r=add(q,mul(i<=ECHO ? h->origin : h->mark,-1));
  float x=fabsf(r.x),z=fabsf(r.z);
  switch (i) {
  case FROST:
    return q.y<=s.court[FROST]+.62f && q.y+person.high>=s.court[FROST] &&
        fabsf(sqrtf(x*x+z*z)-pulse_size(h))<=ice_edge;
  case ECHO: {
    V u=owl_aim(h);
    return fabsf(r.y+.9f)<1.35f && dot(r,u)>=0 && dot(r,u)<=ray_length &&
           fabsf(r.x*u.z-r.z*u.x)<=ray_width;
  }
  case PEARL: return r.y<=2.7f && r.y>=-1.5f && x*x+z*z<=pool_size*pool_size;
  default: return r.y<=2.5f && r.y>=-1.5f && fminf(x,z)<=root_width && fmaxf(x,z)<=root_reach;
  }
}
static bool exposed_to_cast(const Hunt *h,V q) {
  if (!inside_cast(h,q)) return false;
  // A solid wall or a pillar between the guardian and a traveller is
  // reliable cover, including a block placed after the warning appeared.
  V d=add(add(q,v(0,.86f,0)),mul(h->origin,-1));
  return trace(h->origin,d,1,BODY_RAY).k<0;
}
static int hunt_target(const Hunt *h) {
  int pick=0,count=0;
  for(int i=0;i<N;i++) count+=(h->party>>i)&1;
  int turn=h->round%count;
  for(int i=0;i<N;i++) if (h->party&(1<<i)) {
    pick=i;
    if (!turn--) break;
  }
  return pick;
}
static void hunt_move(Mob *m,V target,bool quick) {
  Hunt *h=&s.hunt;
  V d=add(target,mul(m->pos,-1));
  d.y=0;
  float r=sqrtf(dot(d,d));
  if (r<.01f) return;
  d=mul(d,1/r);
  m->a=atan2f(d.x,-d.z);
  float radial=limit((r-2.6f)*.055f,-.043f,quick ? .131f : .108f);
  float across=(h->round&1 ? 1 : -1)*(r<4 ? .043f : .021f);
  V move=v(d.x*radial-d.z*across,0,d.z*radial+d.x*across);
  float height=limit(target.y+.13f,s.court[h->area-1]+.09f,s.court[h->area-1]+2);
  V q=m->pos;
  // Slide along solid faces. Rise over one-block stairs only when
  // headroom and both the intermediate and final positions are free.
  bool stopped=false;
  for (int side=0;side<2;side++) {
    V next=q;
    if (!side) next.x+=move.x;
    else next.z+=move.z;
    if (mob_blocked(m,next)) {
      next.y+=1;
      if (terrain_overlap(add(q,side ? v(0,0,move.z) : v(move.x,0,0)),guardianBody) &&
          !mob_blocked(m,next)) stopped=true;
    } else q=next;
  }
  V up=q;
  up.y+=stopped ? .105f : limit(height-q.y,-.10f,.10f);
  if (!mob_blocked(m,up)) q=up;
  if (dist(q,altar(h->area-1))<=13) m->pos=q;
}
static void hunt_tick(void) {
  Hunt *h=&s.hunt;
  Mob *m=s.crit+GUARDIAN;
  int i=h->area-1;
  if (++h->age>=HUNT_LIMIT) {
    for (int j=0;j<N;j++) if (challenging(j)) msg(s.p+j,"TIME UP   TRY THE COURT AGAIN");
    hunt_end();
    return;
  }
  for (int j=0;j<N;j++) if (challenging(j) && !in_arena(s.p+j)) {
    leave_hunt(j,down(j) ? NULL : "LEFT THE COURT   CHALLENGE ENDED");
    if (!h->area) return;
  }
  if (m->wait>0) m->wait--;
  bool quick=5*m->hp<=2*h->capacity;
  if (h->phase==ROAMING) {
    Player *p=s.p+hunt_target(h);
    hunt_move(m,p->pos,quick);
    if (!--h->timer) {
      h->phase=WINDUP;
      h->timer=charge_time[i];
      h->struck=0;
      h->origin=add(m->pos,v(0,.92f,0));
      h->mark=p->pos;
    }
  } else if (h->phase==WINDUP) {
    if (!--h->timer) {
      h->phase=RELEASING;
      h->timer=cast_time[i];
    }
  } else if (h->phase==RELEASING) {
    for (int j=0;j<N;j++) if (challenging(j) && !(h->struck&(1<<j))) {
      Player *p=s.p+j;
      if (!exposed_to_cast(h,p->pos)) continue;
      h->struck|=1<<j;
      if (peaceful_hunt()) {
        if (repel(p)) continue;
        if (!--h->vitality[j]) {
          leave_hunt(j,"OUT OF CHANCES   TRY AGAIN");
          if (!h->area) return;
        } else msg(p,h->vitality[j]>1 ? "2 CHANCES LEFT" : "LAST CHANCE");
      } else damage(p,quick ? 3 : 2,GUARDIAN_HIT);
      if (down(j)) {
        leave_hunt(j,NULL);
        if (!h->area) return;
      }
    }
    if (!--h->timer) { h->phase=WEAK; h->timer=40; }
  } else if (!--h->timer) {
    h->phase=ROAMING;
    h->round++;
    h->timer=quick ? 20 : 35;
  }
}
