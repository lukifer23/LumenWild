#pragma once
// Survey only the carved floor and the original stairs. This is a local
// aid. Buried veins outside the tunnels stay hidden and no path is saved.
enum {
  MINE_X=MOUTH-15, MINE_Z=FORK_Z-5, MINE_W=31, MINE_H=23,
  MINE_N=MINE_W*MINE_H, WANT_COPPER=1, WANT_STAR=2, WANT_EXIT=4,
  WANT_WEST=8, WANT_EAST=16, WANT_DEPOT=32, WANT_MOTHS=WANT_WEST|WANT_EAST
};
typedef struct {
  int start, wants, ore, count, roost;
  D revision;
  short path[MINE_N];
  U open[MINE_N], deposit[MINE_N];
} MinePlan;
static int beacon_recipe(Player *p) {
  if (s.won || p->inv[CORE] || s.loss) return -1;
  if (craft_batches(p,MAKE_CORE,false)) return MAKE_CORE;
  if (p->inv[PICK]) return -1;
  if (craft_batches(p,MAKE_DRILL,false)) return MAKE_DRILL;
  if (p->inv[BOARD]<4 && craft_batches(p,MAKE_BOARD,false)) return MAKE_BOARD;
  return -1;
}
static int bench_focus(Player *p) {
  if (pinnedRecipe>=0) return pinnedRecipe;
  if(kitPin.kit.count) {
    Bill bill=kit_bill(p,kitPin.kit,&kitPin.copy.form);
    bool oven=nearby(p,OVEN);
    int first=-1;
    for(int i=0;i<LEN(recipes);i++) if(bill.batches[i]) {
      if(first<0) first=i;
      if(craft_batches(p,i,oven)) return i;
    }
    if(first>=0) return first;
    for(int t=1;t<ITEMS;t++) if(bill.direct[t]) {
      int i=kit_recipe(kitPin.kit,t);
      if(i>=0) return i;
    }
  }
  if (outing_route(tracking)) return max(0,trip_recipe(tracked_trip(),p));
  return tracking==3 ? max(0,beacon_recipe(p)) : 0;
}
static int mine_cell(int x,int z) {
  if ((unsigned)(x-MINE_X)>=MINE_W || (unsigned)(z-MINE_Z)>=MINE_H) return -1;
  int dx=abs(x-MOUTH),dz=z-FORK_Z;
  // The two exposed deposits in the north wall of the junction sit
  // one tile beyond the corridor. Include their faces even in older
  // worlds. A sparse pair of roosts has only two other sunstones.
  if ((dz==-2 && (x==MOUTH || x==MOUTH-1)) ||
      (dx<=1 && dz>=0) || (dx<=10 && abs(dz)<=1) ||
      (dx-10)*(dx-10)+dz*dz<=24)
    return x-MINE_X+(z-MINE_Z)*MINE_W;
  return -1;
}
static int mine_x(int n) { return n%MINE_W+MINE_X; }
static int mine_z(int n) { return n/MINE_W+MINE_Z; }
static int mine_y(int n) {
  return abs(mine_x(n)-MOUTH)<=1 ? max(FLOOR_Y,min(18,mine_z(n)-40)) : FLOOR_Y;
}
static V mine_pos(int n) { return v(mine_x(n)+.5f,mine_y(n)+.05f,mine_z(n)+.5f); }
static int mine_here(Player *p) {
  if (!glowdeep()) return -1;
  int c=mine_cell(fl(p->pos.x),fl(p->pos.z));
  return c>=0 && fabsf(p->pos.y-mine_y(c))<2.9f ? c : -1;
}
static int mine_needs(Player *p) {
  if (s.won || p->inv[CORE]) return WANT_EXIT;
  if (beacon_recipe(p)>=0) return 0;
  if (!p->inv[PICK] && p->inv[BOARD]<4) return WANT_EXIT;
  return (p->inv[COPPER]<3 ? WANT_COPPER : 0) |
         (p->inv[PICK] && p->inv[STAR]<3 ? WANT_STAR : 0);
}
static bool at_mine_exit(Player *p) {
  return p->pos.y>=17.9f && p->pos.z>=58;
}
static V ore_center(int k) { return v(k%W+.5f,k/(W*W)+.5f,k/W%W+.5f); }
// Use the same ray as mining. A lamp above a crystal can hide it at
// a steep angle, and a new glass wall must interrupt a route.
static bool ore_visible(V eye,int k) {
  V d=add(ore_center(k),mul(eye,-1));
  return trace(eye,d,1.01f,USE_RAY).k==k;
}
static MinePlan *mine_plan(int start,int wants) {
  static MinePlan m={.start=-2};
  if (m.start==start && m.wants==wants && m.revision==terrainRevision) return &m;
  m=(MinePlan){.start=start,.wants=wants,.ore=-1,.revision=terrainRevision};
  short queue[MINE_N],parent[MINE_N],steps[MINE_N];
  for (int i=0;i<MINE_N;i++) {
    int x=mine_x(i),z=mine_z(i),y=mine_y(i);
    steps[i]=-1;
    if (mine_cell(x,z)<0) continue;
    m.open[i]=solid(at(x,y-1,z)) && !solid(at(x,y,z)) && !solid(at(x,y+1,z));
  }
  int head=0,tail=0;
  if (start>=0) { queue[tail++]=start; steps[start]=0; parent[start]=-1; }
  // Stay in the middle of the stairs until the cross tunnel opens.
  const int moves[]={-MINE_W,MINE_W,-1,1};
  while (head<tail) {
    int a=queue[head++];
    for (int j=0;j<4;j++) {
      int b=a+moves[j];
      if ((unsigned)b>=MINE_N || !m.open[b] || steps[b]>=0) continue;
      if (abs(mine_y(a)-mine_y(b))>1) continue;
      parent[b]=a;
      steps[b]=steps[a]+1;
      queue[tail++]=b;
    }
  }
  int best=100000,end=-1;
  if (wants==WANT_EXIT || wants==WANT_DEPOT) {
    int exit=wants==WANT_EXIT ? mine_cell(MOUTH,59) : mine_cell(LINE_X,FORK_Z-1);
    if (steps[exit]>=0) end=exit;
  }
  // Prefer a reachable approach two tiles back from each roost, with
  // enough space to turn and aim. Both branches use the same live BFS
  // as the descent. A walled-off branch cannot mask an open one.
  if (wants&WANT_MOTHS) for (int id=WEST_MOTH;id<=EAST_MOTH;id++) {
    if (!(wants&(id==WEST_MOTH ? WANT_WEST : WANT_EAST))) continue;
    int ax=roost_x(id)+(id==WEST_MOTH ? 2 : -2);
    for (int z=FORK_Z-2;z<=FORK_Z+2;z++) for(int x=roost_x(id)-2;x<=roost_x(id)+2;x++) {
      int n=mine_cell(x,z);
      if (n<0 || steps[n]<0 || !m.open[n]) continue;
      int cost=steps[n]+8*(abs(z-FORK_Z)+abs(x-ax));
      if (cost<best) { best=cost; end=n; m.roost=id; }
    }
  }
  for (int i=0;i<MINE_N;i++) {
    int x=mine_x(i),z=mine_z(i);
    if (mine_cell(x,z)<0 || z>FORK_Z+4) continue;
    int k=idx(x,FLOOR_Y,z),t=world[k];
    if (t!=COPPER && t!=STAR) continue;
    // Prefer the rich southern seams and the three northern crystals.
    // The lone spare copper near the fork is useful after a shared dig.
    bool seam=abs(abs(x-MOUTH)-10)<=1 && z==FORK_Z+3 && t==COPPER;
    bool crystal=t==STAR && ((abs(x-MOUTH)==10 && z==FORK_Z-3) ||
                              (x==MOUTH && z==FORK_Z-2));
    int extra=seam || crystal ? 0 : 60;
    for (int dz=-3;dz<=3;dz++) for (int dx=-3;dx<=3;dx++) {
      int d=dx*dx+dz*dz;
      if (!d || d>10) continue;
      int from=mine_cell(x+dx,z+dz);
      if (from<0 || !m.open[from]) continue;
      if (!ore_visible(add(mine_pos(from),v(0,1.57f,0)),k)) continue;
      m.deposit[i]=t;
      if (steps[from]<0 || !(wants&(t==STAR ? WANT_STAR : WANT_COPPER))) continue;
      int cost=steps[from]*4+extra*4+abs(d-5);
      if (cost<best) { best=cost; end=from; m.ore=k; }
    }
  }
  for (int n=end;n>=0;n=parent[n]) m.path[steps[n]]=n;
  if (end>=0) m.count=steps[end]+1;
  return &m;
}
static bool mine_in_reach(MinePlan *m,V eye) {
  return m->ore>=0 && m->count<=3 && dist(eye,ore_center(m->ore))<4.2f &&
         ore_visible(eye,m->ore);
}
static V mine_next(MinePlan *m) {
  // Look ahead along the current straight. Do not cut the corner at a
  // bend, even in a gallery the player has narrowed to one block.
  if (mine_in_reach(m,eyes(self()))) return ore_center(m->ore);
  int i=m->count>1 ? 1 : 0;
  while (i && i+1<m->count && i<6 &&
         m->path[i+1]-m->path[i]==m->path[1]-m->path[0]) i++;
  return mine_pos(m->path[i]);
}
// A marker on the tunnel floor and a pulse on the exposed face of ore.
// Always compare against the first opaque pixel, including characters.
static void mine_spark(Lens l,V pos,D color,int size,float reach) {
  V d=add(pos,mul(l.eye,-1));
  float z=dot(l.forward,d);
  if (z<.4f || z>farclip) return;
  int x=160+195*dot(l.right,d)/z,y=120-195*dot(l.up,d)/z;
  for (int j=-size;j<=size;j++) for (int i=-size;i<=size;i++) {
    int u=x+i,h=y+j,rad=abs(i)+abs(j);
    if (rad>size || (unsigned)u>=SW || (unsigned)h>=SH || z>depth[h][u]+reach) continue;
    pixels[h][u]=rad==0 ? WHITE : rad<size ? color : mix(pixels[h][u],color,105);
  }
}
static void mine_lights(Player *cam,int wants) {
  int start=mine_here(self());
  if (start<0 || !wants || (wants==WANT_EXIT && at_mine_exit(self()))) return;
  MinePlan *m=mine_plan(start,wants);
  Lens l=lens(cam);
  if (!mine_in_reach(m,eyes(self()))) for (int i=1;i<min(13,m->count);i++) {
    int phase=(s.tick/4-i)&7;
    V q=mine_pos(m->path[i]);
    q.y+=.13f+(phase==0 ? .08f : 0);
    mine_spark(l,q,phase<2 ? GOLD : TEAL,phase<2 ? 4 : 2,.01f);
  }
  if (m->ore<0 || m->count>8 || !ore_visible(l.eye,m->ore)) return;
  V c=ore_center(m->ore),d=add(c,mul(l.eye,-1));
  Hit h=trace(l.eye,d,1.01f,USE_RAY);
  V face=add(l.eye,mul(d,h.t-.015f));
  D tint=world[m->ore]==STAR ? 0x6fc5ff : 0xff9546;
  // A small four-point gleam leaves the ore texture and reticle legible.
  float a=.15f+.035f*sinf(s.tick*.25f);
  for (int j=-1;j<=1;j+=2) {
    mine_spark(l,add(face,h.side==0 ? v(0,0,j*a) : v(j*a,0,0)),tint,4,.025f);
    mine_spark(l,add(face,h.side==1 ? v(0,0,j*a) : v(0,j*a,0)),tint,4,.025f);
  }
}
static void mine_bearing(Player *p,int wants) {
  MinePlan *m=mine_plan(mine_here(p),wants);
  if (!m->count) {
    route_line(GOLD,"%s",wants&WANT_MOTHS ? "ROOST BLOCKED   CLEAR TUNNEL AT Z43" :
      wants==WANT_DEPOT ? "CLEAR A PATH TO THE LAMPS AT 70 42" :
      wants==WANT_EXIT ? "EXIT BLOCKED   CLEAR STAIRS AT X68" :
      wants==WANT_STAR ? "SEEK BLUE ORE OR DEFEAT WISPS" :
      "NO CLEAR ROUTE   CHECK MAP OR DIG");
    return;
  }
  bool ore=m->ore>=0,star=ore && world[m->ore]==STAR;
  bool feeding=m->roost && m->count<=2;
  V q=feeding ? s.crit[m->roost].pos : mine_next(m);
  float dx=q.x-p->pos.x,dz=q.z-p->pos.z;
  float angle=remainderf(atan2f(dx,-dz)-p->yaw,2*PI);
  if (dx*dx+dz*dz>.16f) route_mark(angle);
  const char *turn=fabsf(angle)<.25f ? "AHEAD" : angle<0 ? "LEFT" : "RIGHT";
  D color=!ore ? TEAL : star ? 0x86d5ff : 0xffad70;
  if (m->roost) {
    const char *wing=m->roost==WEST_MOTH ? "WEST" : "EAST";
    if (feeding) route_line(0xe3b7ff,"%s MOTH   %s",wing,p->belt[p->slot]!=BUSH ? "EQUIP BERRIES" :
      aimed_mob(p,aim(p))==m->roost ? "L2 FEED" : "FACE THE MOTH");
    else route_line(0xe3b7ff,"%s ROOST   %s   %d AWAY",wing,turn,m->count-1);
  } else if (ore) {
    const char *action=turn;
    if (mine_in_reach(m,eyes(p))) {
      float pit=atan2f(q.y-eyes(p).y,hypotf(dx,dz))-p->pitch;
      if (aim(p).k==m->ore) action="R2 MINE";
      else if (fabsf(angle)<.18f) action=fabsf(pit)<.15f ? "AIM AT GLOW" : pit<0 ? "LOOK DOWN" : "LOOK UP";
      route_line(color,"%s %d/%d   %s",names[world[m->ore]],p->inv[world[m->ore]],tracked_trip()==TRIP_HOME ? 1 : 3,action);
    } else {
      route_line(color,"%s %d/%d   %s   %d AWAY",names[world[m->ore]],p->inv[world[m->ore]],tracked_trip()==TRIP_HOME ? 1 : 3,turn,m->count);
    }
  } else if (wants==WANT_DEPOT) route_line(GOLD,"TO DEPOT   %s   %d AWAY",turn,m->count-1+FORK_Z-1-LINE_Z);
  else route_line(color,"EXIT STAIRS   %s   %d AWAY",turn,m->count-1);
}
