#pragma once
// From a station or an abandoned cart, lead a walker back along the
// actual tracks. Include the shallow pools and landings beside them.
// The floor above a low tunnel is a different standing position.
enum { GUIDE_X=37, GUIDE_Z=7, GUIDE_Y=3, GUIDE_W=59, GUIDE_D=36, GUIDE_H=5,
       GUIDE_N=GUIDE_W*GUIDE_D*GUIDE_H };
typedef struct {
  D revision;
  bool exit;
  short next[GUIDE_N],steps[GUIDE_N];
} LinePath;
_Static_assert(GUIDE_N<32767,"short tunnel indices");
static int path_node(int x,int y,int z) {
  return (unsigned)(x-GUIDE_X)<GUIDE_W && (unsigned)(y-GUIDE_Y)<GUIDE_H &&
         (unsigned)(z-GUIDE_Z)<GUIDE_D ?
      x-GUIDE_X+GUIDE_W*(z-GUIDE_Z+(y-GUIDE_Y)*GUIDE_D) : -1;
}
static V path_square(int node) {
  return v(GUIDE_X+node%GUIDE_W+.5f,GUIDE_Y+node/(GUIDE_D*GUIDE_W),GUIDE_Z+node/GUIDE_W%GUIDE_D+.5f);
}
static bool by_line(Player *p) {
  if(!has_line(&s) || p->pos.y<2.5f || p->pos.y>=9 || p->pos.z>=43 || riding(me)) return false;
  RailMap m=line_map(s.seed);
  int x=fl(p->pos.x),z=fl(p->pos.z);
  if(z==FORK_Z-1) return x==LINE_X && tracking==LINE_ROUTE;
  if(z>=38) return abs(x-LINE_X)<=(z==38 ? 3 : z==39 ? 2 : 1);
  return z>=m.north-3 && x>=m.west-5 && x<=m.east+5;
}
static bool line_footing(int x,int y,int z) {
  return solid(at(x,y-1,z)) && !solid(at(x,y,z)) && !solid(at(x,y+1,z));
}
static const LinePath *line_path(bool exit) {
  static LinePath path;
  if(path.revision==terrainRevision && path.exit==exit) return &path;
  path.revision=terrainRevision;
  path.exit=exit;
  memset(path.steps,-1,sizeof path.steps);
  int y=exit ? FLOOR_Y : LINE_Y,z=exit ? FORK_Z-1 : LINE_Z;
  if(!line_footing(LINE_X,y,z)) return &path;
  int goal=path_node(LINE_X,y,z);
  short queue[GUIDE_N];
  queue[0]=goal;
  path.steps[goal]=0;
  path.next[goal]=goal;
  RailMap m=line_map(s.seed);
  for(int n=0,len=1;n<len;n++) {
    int here=queue[n];
    V p=path_square(here);
    int x=fl(p.x),z=fl(p.z),h=fl(p.y);
    bool track=h==LINE_Y && line_point(m,x,z);
    for(int i=0;i<4;i++) {
      int a=x+railX[i],b=z+railZ[i];
      if(b>=FORK_Z-1 && a!=LINE_X) continue;
      // Test clearance at both ends of a step, just as walking does.
      int v=h;
      if(solid(at(a,h,b))) {
        if(solid(at(x,h+2,z))) continue;
        v++;
      } else if(!solid(at(a,h-1,b))) {
        if(solid(at(a,h+1,b))) continue;
        v--;
      }
      int k=path_node(a,v,b);
      if(k<0 || path.steps[k]>=0 || !line_footing(a,v,b)) continue;
      // Once on the line, never direct the player off it to cut a
      // corner, even through a shortcut they dug themselves.
      if(!track && v==LINE_Y && line_point(m,a,b) &&
         !(exit && x==LINE_X && z==LINE_Z+1)) continue;
      path.steps[k]=path.steps[here]+1;
      path.next[k]=here;
      queue[len++]=k;
    }
  }
  return &path;
}
static int line_start(const LinePath *path,Player *p) {
  int x=fl(p->pos.x),z=fl(p->pos.z),y=fl(p->pos.y+.08f);
  // A step, a jump or wading through the lily pool can leave the feet
  // above the supporting block for several frames.
  for(int dy=0;dy<=2;dy++) {
    int j=path_node(x,y-dy,z);
    if(j>=0 && path->steps[j]>=0) return j;
  }
  return -1;
}
static bool line_way_out(void) { return tracking==TRACK_PLACE+CAVES; }
static void line_bearing(Player *p) {
  bool exit=line_way_out();
  const LinePath *path=line_path(exit);
  int start=line_start(path,p);
  if(start<0) { route_line(GOLD,"RETURN TO TRACK   CHECK BLOCKED STEPS");return; }
  int steps=path->steps[start];
  if(!steps) { route_line(GOLD,exit ? "GLOWDEEP JUNCTION" : "LANTERN LINE   MAIL DEPOT");return; }
  int k=path->next[start];
  while(path->steps[k] && steps-path->steps[k]<6 && path->next[k]-k==path->next[start]-start)
    k=path->next[k];
  V d=add(path_square(k),mul(p->pos,-1));
  float angle=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
  route_mark(angle);
  const char *turn=fabsf(angle)<.25f ? "AHEAD" : angle<0 ? "LEFT" : "RIGHT";
  route_line(exit ? TEAL : GOLD,"%s   %s   %d AWAY",exit ? "TO EXIT" : "TO DEPOT",turn,steps);
}
static void line_lights(Lens l) {
  const LinePath *path=line_path(line_way_out());
  int node=line_start(path,self());
  for(int i=1;node>=0 && path->steps[node] && i<=12;i++) {
    node=path->next[node];
    V q=path_square(node);
    bool bright=((s.tick/4-i)&7)<2;
    if(get(q)==SEA) q.y+=1;
    q.y+=bright ? .24f : .15f;
    mine_spark(l,q,bright ? GOLD : TEAL,bright ? 4 : 2,.01f);
  }
}
