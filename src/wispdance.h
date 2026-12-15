#pragma once
// A Bell sweep leaves only its lead target in the player's hit marker.
// Compare two nearby snapshots to animate every real loss of HP. The
// presentation state is local, never part of a save or network update.
typedef struct {
  V from,to;
  float start,yaw;
  D seed,tick,struck;
  int hp,loss;
  bool seen;
} WispPose;
static WispPose wispPoses[M];
static unsigned watch_wisps(bool live) {
  unsigned secondary=0;
  for(int j=0;j<M;j++) {
    Mob *m=s.crit+j;
    WispPose *g=wispPoses+j;
    if (!live || m->kind!=2 || guardian_id(j) || (!m->hp && !g->seen)) {
      g->seen=false;
      continue;
    }
    D dt=s.tick-g->tick;
    bool same=g->seen && g->seed==s.seed && dt<=3 && g->hp>=m->hp;
    int loss=same ? g->hp-m->hp : 0;
    if (loss && (m->hp || m->wait>1290)) {
      bool confirmed=false,lead=false;
      for(int i=0;i<N;i++) {
        Impact h=s.impact[i];
        if (!h.target || s.tick-h.hitTick>dt) continue;
        if (h.target==j+1) lead=true;
        confirmed=true;
      }
      if (confirmed) {
        g->loss=loss;
        g->struck=s.tick;
        if (!lead) secondary|=1u<<j;
      }
    }
    if (!visible_mob(m)) { g->seen=false;continue; }
    if (!same || (!loss && dist(g->to,m->pos)>.16f*dt+.001f)) {
      *g=(WispPose){m->pos,m->pos,m->a,m->a,s.seed,s.tick,0,m->hp,0,true};
    } else if (dt || loss) {
      // Knockback snaps to the resolved position. Never slide back
      // through a corner or let the hit response get a tick behind.
      g->from=loss ? m->pos : g->to;
      g->start=loss ? m->a : g->yaw;
      g->to=m->pos;
      g->yaw=m->a;
      g->hp=m->hp;
      g->tick=s.tick;
      if (s.tick-g->struck>8) g->loss=0;
    }
  }
  return secondary;
}
static float wisp_pose(Lens l,Mob *m,int id) {
  WispPose *g=wispPoses+id;
  if (!g->seen || g->seed!=s.seed || g->tick!=s.tick || dist(g->to,m->pos)>.001f) return 0;
  float f=1-poseFraction;
  if (f>0) {
    V q=add(m->pos,mul(add(g->from,mul(m->pos,-1)),f));
    Body b=body(m);
    // Keep the displayed silhouette on the same side of the aim ray.
    if (!terrain_overlap(q,b) && (body_range(l.eye,l.forward,q,b,SPARK_RANGE)<0)==
          (target_range(l.eye,l.forward,m,SPARK_RANGE)<0)) m->pos=q;
    m->a+=remainderf(g->start-g->yaw,2*PI)*f;
  }
  if (!g->loss || s.tick-g->struck>=8) return 0;
  return limit(1-(s.tick-g->struck+poseFraction-1)/8.f,0,1);
}
