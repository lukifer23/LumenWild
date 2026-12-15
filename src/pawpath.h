#pragma once
#include <limits.h>
// A follower walks in the same world as the player. Route nodes are
// standing positions, not surface heights. A tunnel under a bridge and
// the road on top of it must be different places.
static bool paw_free(Mob *m,V q) {
  if (mob_blocked(m,q)) return false;
  Body b=body(m);
  for(int z=fl(q.z-b.radius);z<=last_cell(q.z+b.radius);z++)
    for(int x=fl(q.x-b.radius);x<=last_cell(q.x+b.radius);x++)
      for(int y=fl(q.y);y<=last_cell(q.y+b.high);y++)
        if (at(x,y,z)==SEA) return false;
  return true;
}
static D paw_neighbor(Mob *m,V a,int dx,int dz) {
  int x=fl(a.x)+dx,z=fl(a.z)+dz,y=fl(a.y);
  if (solid(at(x,y,z))) y++;
  else if (!solid(at(x,y-1,z))) y--;
  D tile=paw_tile(x,y,z);
  if (!tile || !solid(at(x,y-1,z))) return 0;
  V q=paw_center(tile);
  if (!paw_free(m,q)) return 0;
  // Clear the high end on both sides of the step. Movement always
  // climbs before crossing and crosses before descending.
  if (q.y>a.y && !paw_free(m,v(a.x,q.y,a.z))) return 0;
  if (q.y<a.y && !paw_free(m,v(q.x,a.y,q.z))) return 0;
  return tile;
}
static bool beside(V here,V leader) {
  if (dist(here,leader)>2.19f) return false;
  V off=add(leader,mul(here,-1));
  return trace(add(here,v(0,.67f,0)),off,1,BODY_RAY).k<0;
}
static D paw_under(V q) { return paw_tile(fl(q.x),fl(q.y+.08f),fl(q.z)); }
static bool on_paws(Mob *m) {
  return terrain_overlap(add(m->pos,v(0,-.045f,0)),body(m));
}
// Feet can straddle two different levels. On adoption and after
// stepping aside, start at a block that is actually bearing weight.
// The centre alone can be above a lower step, open air or the sea.
static D paw_anchor(Mob *m,bool beach) {
  V q=m->pos;
  float r=beach ? 1 : body(m).radius;
  int y=fl(q.y+.08f);
  D result=0;
  float best=2;
  for(int z=fl(q.z-r);z<=last_cell(q.z+r);z++)
    for(int x=fl(q.x-r);x<=last_cell(q.x+r);x++) {
      D tile=paw_tile(x,y,z);
      if (!tile || !solid(paw_floor(tile))) continue;
      V goal=paw_center(tile);
      float d=dist(q,goal);
      if (d>=best || !paw_free(m,goal)) continue;
      if (beach && !paw_free(m,mul(add(goal,q),.5f))) continue;
      best=d; result=tile;
    }
  if (result) return result;
  // A second animal may be sharing the corner we stand on. In
  // that case step off onto a clear tile next to it. Check the
  // entire crossing at shoulder height before settling down.
  for(int dz=-1;dz<=1;dz++) for(int dx=-1;dx<=1;dx++) {
    if (dx && dz) continue;
    int x=fl(q.x)+dx,z=fl(q.z)+dz;
    int land=y-!solid(at(x,y-1,z));
    D tile=paw_tile(x,land,z);
    if (!tile || !solid(paw_floor(tile))) continue;
    V goal=paw_center(tile);
    float d=dist(q,goal);
    if (d>=best || !paw_free(m,goal)) continue;
    goal.y=q.y;
    V stride=mul(add(goal,mul(q,-1)),.125f);
    bool clear=true;
    for(int n=1;n<=8;n++)
      if (!paw_free(m,add(q,mul(stride,n)))) { clear=false; break; }
    if (clear) { result=tile; best=d; }
  }
  return result;
}
enum { PAW_BUDGET=240, PAW_SEEN=512 };
typedef struct { D tile,first; int cost,priority; } PawNode;
// A bounded best-first walk is shared by following, going home and
// finding new dig sites. Store only the first leg. Replan at its end,
// so a newly built wall invalidates at most one step. An unreachable
// goal just leaves the animal on its side of the obstruction.
static D paw_route(Mob *m,int order,V goal,bool sniff) {
  D start=paw_anchor(m,false);
  if (!start || !on_paws(m)) return 0;
  V o=paw_center(start);
  if (dist(m->pos,o)>.06f && !sniff) return start;
  static const int dx[]={1,0,-1,0},dz[]={0,1,0,-1};
  D seen[PAW_SEEN]={0};
  PawNode nodes[PAW_BUDGET];
  int n=1;
  nodes[0]=(PawNode){start,0,0,0};
  int turn=sniff ? hash(s.seed+start+s.herd[m-s.crit].finds*177u)%4 : 0;
  for (;;) {
    int j=-1,best=INT_MAX;
    for (int i=0;i<n;i++) if(nodes[i].priority<best) {
      best=nodes[i].priority; j=i;
    }
    if(j<0) return 0;
    PawNode a=nodes[j];
    nodes[j].priority=INT_MAX;
    V from=paw_center(a.tile);
    if (sniff) {
      if (dist(from,o)>=4 && natural_floor(paw_floor(a.tile)) &&
          get(from)==AIR && !hearth_shelter(from)) return a.tile;
      if (a.cost>=90) continue;
    } else if (order==LEADING ? beside(from,goal) : a.tile==paw_under(goal)) return a.first;
    for(int j=0;j<4 && n<PAW_BUDGET;j++) {
      int dir=(j+turn)%4;
      D tile=paw_neighbor(m,from,dx[dir],dz[dir]);
      if (!tile || tile==start) continue;
      int slot=hash(tile)&(PAW_SEEN-1);
      while(seen[slot] && seen[slot]!=tile) slot=(slot+1)&(PAW_SEEN-1);
      if (seen[slot]) continue;
      seen[slot]=tile;
      V q=paw_center(tile);
      int cost=a.cost+(q.y==from.y ? 10 : 13);
      int score=cost;
      if (!sniff) score+=(int)(12*(fabsf(q.x-goal.x)+fabsf(q.z-goal.z))+7*fabsf(q.y-goal.y));
      nodes[n++]=(PawNode){tile,a.first ? a.first : tile,cost,score};
    }
  }
}
static void settle_order(Bond *b,int order,int keeper) {
  b->order=order;
  b->keeper=keeper;
  b->leg=b->scent=0;
  b->retry=0;
}
static void paw_turn(Mob *m,V q) {
  float a=atan2f(q.x-m->pos.x,m->pos.z-q.z);
  m->a+=limit(remainderf(a-m->a,2*PI),-.39f,.39f);
  if (fabsf(m->a)>2*PI) m->a=remainderf(m->a,2*PI);
}
static void paw_stride(Bond *b,float travel) {
  b->gait+=min(60,(int)(travel*186));
  b->stride=5;
  if (b->order==LEADING && b->walked<TRAIL_FULL) {
    b->walked=min(TRAIL_FULL,b->walked+(int)(travel*128+.5f));
    if (b->walked==TRAIL_FULL && b->keeper) {
      Player *p=s.p+b->keeper-1;
      char line[44];
      snprintf(line,sizeof line,"%s   SCENT READY   Y SEARCH",b->name);
      msg(p,line);
      b->joy=42;
    }
  }
}
static void paw_move(Mob *m,Bond *b,float speed) {
  V goal=paw_center(b->leg);
  V q=m->pos;
  float dx=goal.x-q.x,dz=goal.z-q.z,len=sqrtf(dx*dx+dz*dz);
  float travel=0;
  if (!solid(paw_floor(b->leg))) { b->leg=0; return; }
  if (len>.0005f) paw_turn(m,goal);
  if(q.y<goal.y) q.y=fminf(q.y+.205f,goal.y);
  else if (len>.0005f) {
    travel=fminf(len,speed);
    q.x+=dx*(travel/len); q.z+=dz*(travel/len);
  } else q.y=fmaxf(q.y-.21f,goal.y);
  if (!paw_free(m,q)) {
    // Recentring may graze the corner of another actor even when
    // both ends are clear. Slide on one axis, exactly as a player
    // does, without adding distance or squeezing through a solid.
    V slide=m->pos;
    if (travel && dx && dz) {
      slide.x=q.x;
      if (!paw_free(m,slide)) {
        slide.x=m->pos.x;
        slide.z=q.z;
        if (!paw_free(m,slide)) slide=m->pos;
      }
    }
    travel=dist(slide,m->pos);
    if (travel<.0001f) {
      b->leg=0;
      b->retry=5;
      return;
    }
    q=slide;
  }
  m->pos=q;
  if (travel) paw_stride(b,travel);
  if (dist(q,goal)<.002f && paw_free(m,goal)) { m->pos=goal; b->leg=0; }
}
// Do not let a fall balance the animal forever on a player's head.
// A blocked landing can slide towards nearby dry footing. Recheck
// every fraction of a step. The involuntary slide earns no scent and
// must never displace a saved route or cancel a standing order.
static void paw_land(Mob *m,float fall) {
  V q=add(m->pos,v(0,-fall,0));
  if (terrain_overlap(q,body(m))) q.y=fl(m->pos.y);
  if (q.y>=m->pos.y) return;
  if (paw_free(m,q)) { m->pos=q; return; }
  Bond slip={.order=STAYING,.leg=paw_anchor(m,true)};
  if (slip.leg) paw_move(m,&slip,.105f);
}
static void grazer_step(int id) {
  Bond *b=s.herd+id;
  Mob *m=s.crit+id;
  if (m->wait>0) m->wait--;
  if (b->joy) b->joy--;
  if (b->stride) b->stride--;
  if (b->home && paw_floor(b->home)!=WOOL) {
    b->home=0;
    if (b->order==AT_HOME) settle_order(b,STAYING,0);
  }
  if (b->scent && (!natural_floor(paw_floor(b->scent)) || get(paw_center(b->scent))!=AIR))
    settle_order(b,LEADING,b->keeper);
  Player *p=b->keeper ? s.p+b->keeper-1 : NULL;
  bool free=on_paws(m);
  if (free && b->order!=POINTING) {
    // Let a walking player pass, including while waiting in a doorway.
    for(int j=0;j<N;j++) if (present_player(j) &&
        (dist(s.p[j].pos,m->pos)<1.55f || grazer_over_step(m,s.p+j)) &&
        yield_path(m,id,s.p+j,in[j].dx,in[j].dz)) {
      b->leg=0; b->stride=5; b->gait+=15;
      return;
    }
  }
  if (!b->leg && !free) {
    paw_land(m,.16f);
    return;
  }
  // Park on a safe footing if a seat disconnects, preserving an
  // unfinished search for rejoin. A present crew member may take over.
  if (p && !p->active && !b->leg) return;
  if (b->retry) { b->retry--; return; }
  if (b->order==STAYING || b->order==POINTING) return;
  V goal=b->order==AT_HOME ? paw_center(b->home) :
         b->order==SEARCHING ? paw_center(b->scent) : p->pos;
  float d=dist(goal,m->pos);
  // Stop short of the camera even when the player approaches while
  // we are midway through a level stride. Finish vertical steps first.
  if (b->order==LEADING && free && (!b->leg || paw_center(b->leg).y==m->pos.y)) {
    if (down(b->keeper-1) || aloft(b->keeper-1) || s.far.sailing[b->keeper-1]) return;
    if (beside(m->pos,goal)) { paw_turn(m,goal); return; }
  }
  if (!b->leg) {
    if (b->order==AT_HOME && d<.08f) return;
    if (b->order==SEARCHING && d<.08f) {
      b->order=POINTING; b->joy=60;
      msg(p,"FOUND A CACHE   L2 AT YOUR GRAZER");
      milestone=true;
      return;
    }
    if (d>24) return;
    b->leg=paw_route(m,b->order,goal,false);
    if (!b->leg) {
      b->retry=22+id;
      if (b->order==SEARCHING) {
        settle_order(b,LEADING,b->keeper);
        msg(p,"PATH BLOCKED   TRY ANOTHER SEARCH");
      }
      return;
    }
  }
  float speed=b->order==LEADING ? (d>4 ? .25f : .176f) : .123f;
  paw_move(m,b,speed);
}
