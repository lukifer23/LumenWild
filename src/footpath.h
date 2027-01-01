#pragma once
// Routes belong to the local viewer. A node is a place to put both
// feet, so the deck of a bridge and the tunnel below it remain separate.
// Search a bounded number of nodes per draw. Only the game thread reads
// the map or edits this scratch space. No input, clocks or RNG are spent.
enum { WALK_IDLE, WALK_SEARCH, WALK_READY, WALK_BLOCKED };
enum { WALK_NODES=8192, WALK_INDEX=WALK_NODES*2, WALK_LENGTH=1024,
       WALK_PLAY=72, WALK_ATLAS=512, WALK_CAST=8 };
typedef struct { int x,y,z,reach; } WalkGoal;
typedef struct {
  D tile,cost,priority;
  uint16_t parent,heap;
} WalkNode;
static struct {
  WalkNode node[WALK_NODES+1];
  uint16_t seen[WALK_INDEX],heap[WALK_NODES+1];
  int size,open;
} walkSearch;
static struct {
  D seed,revision,origin,checkedAt;
  WalkGoal goal;
  int width,state,count,at,checked;
  D steps[WALK_LENGTH];
} walkRoute;
// A moving character is a temporary cost, never a wall that permanently
// strands the player. Snapshot the same bodies used by collision at the
// beginning of a search instead of scanning all actors on every edge.
enum { WALK_PEOPLE=1024 };
_Static_assert((N+M+SHORES)*2*2*4<WALK_PEOPLE/2,"room for every standing body");
static D occupiedFeet[WALK_PEOPLE];
static D *walk_slot(D tile) {
  unsigned i=hash(tile)&(WALK_PEOPLE-1);
  while(occupiedFeet[i] && occupiedFeet[i]!=tile) i=(i+1)&(WALK_PEOPLE-1);
  return occupiedFeet+i;
}
static void walk_body(V pos,Body shape) {
  for(int z=fl(pos.z)-1;z<=fl(pos.z)+1;z++) for(int x=fl(pos.x)-1;x<=fl(pos.x)+1;x++) {
    if(fabsf(x+.5f-pos.x)>=shape.radius+person.radius ||
       fabsf(z+.5f-pos.z)>=shape.radius+person.radius) continue;
    for(int y=fl(pos.y)-1;y<=fl(pos.y)+2;y++) {
      D tile=paw_tile(x,y,z);
      if(tile && overlaps(paw_center(tile),person,pos,shape)) *walk_slot(tile)=tile;
    }
  }
}
static void walk_company(void) {
  memset(occupiedFeet,0,sizeof occupiedFeet);
  for(int i=0;i<N;i++) if(i!=me && present_player(i)) walk_body(s.p[i].pos,traveler(i));
  for(int j=0;j<M;j++) if(visible_mob(s.crit+j)) walk_body(s.crit[j].pos,body(s.crit+j));
  if(new_land()) walk_body(warden_spot(s.land.style),wardenBody);
  if(harbors()) for(int j=0;j<SHORES;j++) walk_body(s.cloud.guide[j].pos,body(s.cloud.guide+j));
}
static bool walk_congested(void) {
  if(s.tick-walkRoute.checkedAt<8) return false;
  walkRoute.checkedAt=s.tick;
  for(int i=walkRoute.at+1;i<walkRoute.count && i<=walkRoute.at+3;i++) {
    D tile=walkRoute.steps[i];
    if(!*walk_slot(tile) && actor_collision(paw_center(tile),person,self(),NULL)) return true;
  }
  return false;
}
static bool walk_open(int a) { return a!=SEA && a!=STEPS && !solid(a); }
static bool can_stand(int x,int y,int z) {
  return (unsigned)x<(unsigned)W && (unsigned)z<(unsigned)W && y>0 && y<=H-2 &&
         solid(at(x,y-1,z)) && at(x,y-1,z)!=MAGMA && walk_open(at(x,y,z)) && walk_open(at(x,y+1,z));
}
static D walk_origin(V q) {
  int x=fl(q.x),z=fl(q.z),y=fl(q.y+.06f);
  if(can_stand(x,y,z)) return paw_id(x,y,z);
  if(can_stand(x,y+1,z) && q.y>y+.01f) return paw_id(x,y+1,z);
  // A runner can pass the lip of the next stair before landing on
  // the first. Look down only through open air, never through a deck.
  for(int d=1;d<=3 && y>d;d++) {
    if(!walk_open(at(x,y-d+2,z))) break;
    if(can_stand(x,y-d,z)) return paw_id(x,y-d,z);
  }
  return 0;
}
// The ordinary auto-step first lifts the player on the low side and
// only then moves over the riser. Require clearance in both columns.
static D walk_neighbor(D from,int dx,int dz) {
  int u=from&255,v=(from>>8)&255,y=from>>16;
  int x=u+dx,z=v+dz;
  if((unsigned)x>=(unsigned)W || (unsigned)z>=(unsigned)W) return 0;
  if(solid(at(x,y,z))) {
    if(!walk_open(at(u,y+2,v))) return 0;
    y++;
  } else if(!solid(at(x,y-1,z))) {
    if(!walk_open(at(x,y+1,z))) return 0;
    y--;
  }
  return can_stand(x,y,z) ? paw_id(x,y,z) : 0;
}
static bool walk_same(WalkGoal a,WalkGoal b) {
  return a.x==b.x && a.y==b.y && a.z==b.z && a.reach==b.reach;
}
static int walk_gap(D tile,WalkGoal b) {
  return abs((int)(tile&255)-b.x)+abs((int)(tile>>8&255)-b.z);
}
static bool walk_arrived(D tile,WalkGoal goal) {
  if(walk_gap(tile,goal)>goal.reach) return false;
  if(goal.reach==WALK_CAST) {
    // Only suggest a fishing bank from which the actual cast ray can
    // hit the selected pool. A wall or a low bridge can cut it off.
    V eye=add(paw_center(tile),v(0,1.57f,0));
    V ray=add(v(goal.x+.5f,goal.y-.03f,goal.z+.5f),mul(eye,-1));
    if(dot(ray,ray)>35 || ray.y>=0) return false;
    Hit h=trace(eye,ray,1.01f,false);
    return h.k==idx(goal.x,goal.y-1,goal.z) && h.side==1 && fishing_water(h.k);
  }
  return !goal.y || abs((int)(tile>>16)-goal.y)<=1;
}
// Prefer the causeways, decks and one-block stairs. Walking over a
// table, railing or flower bed is possible but less attractive.
static int walk_cost(D from,D to) {
  int floor=paw_floor(to);
  int cost=(floor==BLOCK || floor==BOARD || floor==TILES) ? 7 :
           natural_floor(floor) || floor==ROSE || floor==ICE ? 12 : 19;
  return cost+((from>>16)!=(to>>16) ? 3 : 0);
}
static bool walk_bend(D a,D b,D c) {
  // Ignore height. A run of stairs is still a straight.
  return (uint16_t)(b-a)!=(uint16_t)(c-b);
}
static bool walk_first(int a,int b) {
  const WalkNode *p=walkSearch.node+a,*q=walkSearch.node+b;
  if(p->priority!=q->priority) return p->priority<q->priority;
  if(p->cost!=q->cost) return p->cost>q->cost;
  return a<b;
}
static void walk_bin(int place,int id) {
  walkSearch.heap[place]=id;
  walkSearch.node[id].heap=place;
}
static void walk_push(int parent,D tile,D cost) {
  unsigned slot=hash(tile)&(WALK_INDEX-1);
  while(walkSearch.seen[slot] && walkSearch.node[walkSearch.seen[slot]].tile!=tile)
    slot=(slot+1)&(WALK_INDEX-1);
  int id=walkSearch.seen[slot];
  if(id) {
    if(!walkSearch.node[id].heap || walkSearch.node[id].cost<=cost) return;
  } else {
    if(walkSearch.size==WALK_NODES) return;
    walkSearch.seen[slot]=id=++walkSearch.size;
    walkSearch.node[id].heap=++walkSearch.open;
  }
  WalkNode *p=walkSearch.node+id;
  p->tile=tile;
  p->cost=cost;
  p->parent=parent;
  WalkGoal g=walkRoute.goal;
  p->priority=cost+8*walk_gap(tile,g)+(g.y ? 2*abs(g.y-(int)(tile>>16)) : 0);
  int pos=p->heap;
  while(pos>1 && walk_first(id,walkSearch.heap[pos/2])) {
    walk_bin(pos,walkSearch.heap[pos/2]);
    pos/=2;
  }
  walk_bin(pos,id);
}
static int walk_pop(void) {
  int id=walkSearch.heap[1],last=walkSearch.heap[walkSearch.open--];
  walkSearch.node[id].heap=0;
  int k=1;
  while(k*2<=walkSearch.open) {
    int child=k*2;
    if(child<walkSearch.open && walk_first(walkSearch.heap[child+1],walkSearch.heap[child])) child++;
    if(!walk_first(walkSearch.heap[child],last)) break;
    walk_bin(k,walkSearch.heap[child]);
    k=child;
  }
  if(walkSearch.open) walk_bin(k,last);
  return id;
}
static void walk_begin(D origin,WalkGoal goal) {
  walk_company();
  walkRoute.checkedAt=s.tick;
  walkRoute.seed=s.seed;walkRoute.width=W;
  walkRoute.goal=goal;
  walkRoute.origin=origin;
  walkRoute.revision=terrainRevision;
  walkRoute.at=walkRoute.checked=walkRoute.count=0;
  walkRoute.state=WALK_SEARCH;
  walkSearch.size=walkSearch.open=0;
  memset(walkSearch.seen,0,sizeof walkSearch.seen);
  walk_push(0,origin,0);
}
static void walk_expand(int budget) {
  static const int x[]={1,0,-1,0},z[]={0,1,0,-1};
  while(budget-->0 && walkSearch.open) {
    int index=walk_pop();
    const WalkNode *p=walkSearch.node+index;
    if(walk_arrived(p->tile,walkRoute.goal)) {
      int n=0;
      for(int j=index;j;j=walkSearch.node[j].parent) n++;
      if(n>WALK_LENGTH) { walkRoute.state=WALK_BLOCKED;return; }
      walkRoute.count=n;
      for(int j=index;j;j=walkSearch.node[j].parent) walkRoute.steps[--n]=walkSearch.node[j].tile;
      walkRoute.state=WALK_READY;
      return;
    }
    for(int a=0;a<4;a++) {
      D q=walk_neighbor(p->tile,x[a],z[a]);
      if(!q) continue;
      bool bend=p->parent && walk_bend(walkSearch.node[p->parent].tile,p->tile,q);
      int traffic=*walk_slot(q) ? 40 : 0;
      walk_push(index,q,p->cost+walk_cost(p->tile,q)+(bend ? 5 : 0)+traffic);
    }
  }
  if(!walkSearch.open) walkRoute.state=WALK_BLOCKED;
}
// Recheck remaining legs when blocks change. Harvesting a distant crop
// should never make the guide disappear or trigger a new search.
static bool walk_intact(void) {
  for(int i=walkRoute.at+1;i<walkRoute.count;i++) {
    D a=walkRoute.steps[i-1],b=walkRoute.steps[i];
    int dx=(int)(b&255)-(int)(a&255),dz=(int)(b>>8&255)-(int)(a>>8&255);
    if(walk_neighbor(a,dx,dz)!=b) return false;
  }
  walkRoute.checked=walkRoute.at;
  return walk_arrived(walkRoute.steps[walkRoute.count-1],walkRoute.goal);
}
static bool walk_align(D feet) {
  if(walkRoute.steps[walkRoute.at]==feet) return true;
  for(int i=max(0,walkRoute.at-5);i<walkRoute.count && i<=walkRoute.at+10;i++)
    if(walkRoute.steps[i]==feet) { walkRoute.at=i;return true; }
  return false;
}
static int walk_query(V from,WalkGoal goal,int budget) {
  D start=walk_origin(from);
  if(!start || !inside(goal.x,goal.y,goal.z)) return WALK_IDLE;
  if(!walkRoute.state || walkRoute.seed!=s.seed || walkRoute.width!=W || !walk_same(goal,walkRoute.goal) ||
     (walkRoute.state==WALK_BLOCKED && (walkRoute.revision!=terrainRevision || walkRoute.origin!=start)) ||
     (walkRoute.state==WALK_READY && (!walk_align(start) || walk_congested() ||
       ((walkRoute.revision!=terrainRevision || walkRoute.at<walkRoute.checked) && !walk_intact()))))
    walk_begin(start,goal);
  if(walkRoute.state==WALK_SEARCH) {
    walk_expand(budget);
    if(walkRoute.state==WALK_READY && (!walk_align(start) || walk_congested() ||
       ((walkRoute.revision!=terrainRevision || walkRoute.at<walkRoute.checked) && !walk_intact())))
      walk_begin(start,goal);
    else if(walkRoute.state==WALK_BLOCKED && walkRoute.revision!=terrainRevision)
      walk_begin(start,goal);
  }
  if(walkRoute.state==WALK_READY) walkRoute.revision=terrainRevision;
  return walkRoute.state;
}
// The turn needle follows the longest straight ahead up to a few
// blocks. At a bend finish centering the player's collision box before
// turning into the new lane, even with one-block doorways on both sides.
static V walk_aim(V pos) {
  int i=walkRoute.at,last=walkRoute.count-1;
  V a=paw_center(walkRoute.steps[i]);
  if(i==last) return a;
  V b=paw_center(walkRoute.steps[i+1]);
  if((a.x==b.x ? fabsf(a.x-pos.x) : fabsf(a.z-pos.z))>.17f) return a;
  for(int j=i+2;j<=min(i+5,last);j++) {
    V c=paw_center(walkRoute.steps[j]);
    if(c.x!=a.x && c.z!=a.z) break;
    b=c;
  }
  return b;
}
static int walk_length(V from,V to) {
  int end=walkRoute.count-1;
  V a=paw_center(walkRoute.steps[walkRoute.at]),b=paw_center(walkRoute.steps[end]);
  float tail=hypotf(to.x-b.x,to.z-b.z);
  if(end==walkRoute.at) return (int)hypotf(to.x-from.x,to.z-from.z);
  V next=paw_center(walkRoute.steps[walkRoute.at+1]);
  return end-walkRoute.at+(int)floorf(.5f+tail+(a.x-from.x)*(next.x-a.x)+(a.z-from.z)*(next.z-a.z));
}
