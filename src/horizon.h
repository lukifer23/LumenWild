#pragma once
// For each octant store the nearest column reaching each new height.
// A strictly increasing list needs at most H entries. The eye can move
// within one column or change altitude without resurveying the island.
typedef struct { float start,top; } Ridge;
typedef struct { float start,end,top; } Band;
typedef struct {
  int count;
  Ridge rises[H];
  float slope;
  int bands;
  Band layer[32];
} Horizon;
static Horizon horizonMap[8];
static float slopes[8];
static SDL_atomic_t nextRow;
static SDL_Thread *worker;
static void sky_bounds(V o) {
  static int oldX=-1,oldZ,oldY;
  static D revision;
  int x0=fl(o.x),z0=fl(o.z),y0=fl(16*o.y);
  if (oldX!=x0 || oldZ!=z0 || revision!=skyRevision) {
    oldX=x0; oldZ=z0; oldY=-10000; revision=skyRevision;
    U high[8][WIDE_SIDE]={{0}};
    x0=max(0,min(x0,W-1)); z0=max(0,min(z0,W-1));
    // A ray at the maximum view distance travels fewer than 81 cells
    // horizontally. Bound the survey independently of map size.
    int east=min(W-1,x0+83),south=min(W-1,z0+83);
    for (int z=max(0,z0-83);z<=south;z++) for (int x=max(0,x0-83);x<=east;x++) {
      int dx=abs(x-x0),dz=abs(z-z0),r=max(dx,dz);
      int h=skyline[x+z*W];
      // Both cells have width one, so overlap octants at the diagonal
      // and include both signs when a coordinate matches the eye.
      for (int q=0;q<4;q++) {
        if ((q&1 ? x>x0 : x<x0) || (q&2 ? z>z0 : z<z0)) continue;
        if (dx+2>=dz && h>high[q][r]) high[q][r]=h;
        if (dz+2>=dx && h>high[q+4][r]) high[q+4][r]=h;
      }
    }
    for (int i=0;i<8;i++) {
      Horizon *a=horizonMap+i;
      a->count=0;
      int roof=0;
      for (int r=0;r<=83;r++) if (high[i][r]>roof) {
        roof=high[i][r];
        a->rises[a->count++]=(Ridge){r-1.01f,roof+.01f};
      }
      // Keep the first six columns separate. When looking down a cliff,
      // the column underfoot may be much higher than the distant ground.
      // The furthest possible ray at range 56 ends within 81 cells
      // horizontally. Include the overlapping origin and last column.
      a->bands=0;
      for (int r=0;r<=82;) {
        int end=r+(r<6 ? 1 : r<18 ? 3 : 6);
        int top=0;
        for (int j=r;j<end;j++) top=max(top,high[i][j]);
        if (top) {
          Band *b=a->bands ? a->layer+a->bands-1 : NULL;
          if (b && b->top==top+.01f) b->end=end+.01f;
          else a->layer[a->bands++]=(Band){(r-1.01f)*(1.f/1.44f),end+.01f,top+.01f};
        }
        r=end;
      }
    }
  }
  if (oldY==y0) return;
  oldY=y0;
  for (int i=0;i<8;i++) {
    Horizon *a=horizonMap+i;
    slopes[i]=0;
    for (int j=0;j<a->count;j++) {
      Ridge r=a->rises[j];
      float rise=r.top-y0*.0625f;
      if (rise<=0) continue;
      float bound=r.start<=0 ? 1e6f : rise/r.start;
      if (bound>slopes[i]) slopes[i]=bound;
    }
  }
}
static inline int sector(V d) {
  return (d.x<0)+2*(d.z<0)+4*(fabsf(d.z)>fabsf(d.x));
}
static inline bool above_horizon(V d) {
  if (d.y<=0 || !worker) return false;
  float x=fabsf(d.x),z=fabsf(d.z),slope=slopes[sector(d)];
  return slope<1e6f && d.y>slope*(x>z ? x : z);
}
// Ray vectors share their Y component across a row. |d| is at most
// sqrt(1+(160/195)^2+(120/195)^2) < 1.44. Before reaching a column
// and descending to its top, a ray cannot meet a block in that column.
typedef struct { float start[8]; bool any; } AirRow;
static inline AirRow clear_air(V o,RayRow row,float far,float speed) {
  AirRow a={0};
  if (!worker || row.sy>0 || row.wet) return a;
  for (int i=0;i<8;i++) {
    Horizon *h=horizonMap+i;
    float t=far;
    for (int j=0;j<h->bands;j++) {
      Band r=h->layer[j];
      if (r.start>=t) break;
      float top=(o.y-r.top)*row.b;
      // If even the slowest ray has already left this band by the
      // time it descends to the highest block, disregard this band.
      if (top*speed>r.end) continue;
      if (r.start>=top) { t=r.start; break; }
      if (top<t) t=top;
      if (t<4) break;
    }
    if (t>=4) { a.start[i]=t; a.any=true; }
  }
  return a;
}
static inline Hit render_hit(V o,V d,float far,RayRow row,AirRow *a) {
  float skip=a->any ? a->start[sector(d)] : 0;
  if (skip>=far || above_horizon(d)) return (Hit){-1,-1,0,far};
  return trace_row(o,d,far,VISUAL_RAY,row,skip);
}
