#pragma once
// For each octant store the nearest column reaching each new height.
// A strictly increasing list needs at most H entries. The eye can move
// within one column or change altitude without resurveying the island.
typedef struct { float start,top; } Ridge;
typedef struct { float start,end,top; } Band;
typedef struct {
  int count;
  Ridge rises[H];
  int bands;
  Band layer[32];
} Horizon;
// With focal length 97 px, sqrt(1 + (200/97)^2) < 2.30.
// At maximum range the furthest sampled column is at most 129 away.
enum { SECTORS=24, SURVEY_MAX=131 };
static float survey_speed(void) { return focal<195 ? 2.30f : 1.44f; }
static Horizon horizonMap[SECTORS];
// For upward rays, bucket the minimum rise per block across a whole
// scanline. Store the highest roof each bucket could possibly reach.
enum { GRADES=32 };
static float slopes[SECTORS],ceilings[GRADES+1][SECTORS];
static SDL_atomic_t nextRow;
static SDL_Thread *worker;
// Split each octant at slopes 1/3 and 2/3. A cell can touch more
// than one sector. Account for both the origin and target cell widths
// in the possible minor/major distances, including at exact diagonals.
static inline void rise_at(U high[SECTORS][SURVEY_MAX+1],int oct,int r,int b,U h) {
  int lo=(b-1)*3,hi=(b+1)*3;
  if (lo<=r+1 && h>high[oct][r]) high[oct][r]=h;
  if (hi>=r-1 && lo<=2*(r+1) && h>high[oct+8][r]) high[oct+8][r]=h;
  if (hi>=2*(r-1) && h>high[oct+16][r]) high[oct+16][r]=h;
}
static inline void survey_cell(U high[SECTORS][SURVEY_MAX+1],int q,int dx,int dz,U h) {
  if (dx+2>=dz) rise_at(high,q,dx,dz,h);
  if (dz+2>=dx) rise_at(high,q+4,dz,dx,h);
}
static void survey(V o,int reach) {
  static int oldX=-1,oldZ,oldY,oldReach;
  static float oldSpeed;
  float speed=survey_speed();
  static D revision;
  int x0=fl(o.x),z0=fl(o.z),y0=fl(16*o.y);
  if (oldX!=x0 || oldZ!=z0 || revision!=skyRevision || oldReach<reach || oldSpeed!=speed) {
    oldSpeed=speed;
    oldX=x0; oldZ=z0; oldY=-10000; revision=skyRevision;
    oldReach=reach;
    U high[SECTORS][SURVEY_MAX+1]={{0}};
    x0=max(0,min(x0,W-1)); z0=max(0,min(z0,W-1));
    // Bound the survey by the current lens and range, independent of map size.
    int east=min(W-1,x0+reach),south=min(W-1,z0+reach);
    for (int z=max(0,z0-reach);z<=south;z++) for (int x=max(0,x0-reach);x<=east;x++) {
      int dx=abs(x-x0),dz=abs(z-z0);
      U h=skyline[x+z*W];
      // Both cells have width one, so overlap octants at the diagonal
      // and include both signs when a coordinate matches the eye.
      int q=(x<x0)+2*(z<z0);
      survey_cell(high,q,dx,dz,h);
      if (!dx) survey_cell(high,q|1,dx,dz,h);
      if (!dz) survey_cell(high,q|2,dx,dz,h);
      if (!dx && !dz) survey_cell(high,3,dx,dz,h);
    }
    for (int i=0;i<SECTORS;i++) {
      Horizon *a=horizonMap+i;
      a->count=0;
      int roof=0;
      for (int r=0;r<=reach;r++) if (high[i][r]>roof) {
        roof=high[i][r];
        a->rises[a->count++]=(Ridge){r-1.01f,roof+.01f};
      }
      // Keep the first six columns separate. When looking down a cliff,
      // the column underfoot may be much higher than the distant ground.
      // Include the overlapping origin and last column.
      a->bands=0;
      for (int r=0;r<=reach;) {
        int end=min(reach+1,r+(r<6 ? 1 : r<18 ? 3 : 6));
        int top=0;
        for (int j=r;j<end;j++) top=max(top,high[i][j]);
        if (top) {
          Band *b=a->bands ? a->layer+a->bands-1 : NULL;
          if (b && b->top==top+.01f) b->end=end+.01f;
          else a->layer[a->bands++]=(Band){(r-1.01f)*(1.f/speed),end+.01f,top+.01f};
        }
        r=end;
      }
    }
  }
  if (oldY==y0) return;
  oldY=y0;
  for (int i=0;i<SECTORS;i++) {
    Horizon *a=horizonMap+i;
    // Go from highest to lowest. For an equal-height column farther
    // away, the ray can only be higher. A roof below the eye cannot
    // hide a taller one since we always keep the first new height.
    int filled=0;
    slopes[i]=0;
    for (int j=a->count-1;j>=0;j--) {
      Ridge r=a->rises[j];
      float rise=r.top-y0*.0625f;
      if (rise<=0) break;
      float bound=r.start<=0 ? 1e6f : rise/r.start;
      if (bound>slopes[i]) slopes[i]=bound;
      int last=min(GRADES,(int)(bound*GRADES));
      while (filled<=last) ceilings[filled++][i]=rise;
    }
    while (filled<=GRADES) ceilings[filled++][i]=0;
  }
}
static inline void sky_bounds(V o) { survey(o,SURVEY_MAX); }
static inline int sector(V d) {
  float x=fabsf(d.x),z=fabsf(d.z),a=x>z ? x : z,b=3*(x>z ? z : x);
  return (d.x<0)+2*(d.z<0)+4*(z>x)+8*(b>a)+8*(b>2*a);
}
static inline const float *sky_limits(float dy,float speed) {
  if (dy<=0 || !worker || focal<97.f) return NULL;
  // Round the angle down using an upper bound on horizontal speed.
  // The survey rounds the eye down and pads every height and range.
  return ceilings[min(GRADES,(int)(dy*GRADES/(speed+.001f)))];
}
static inline bool above_horizon(V d,int i) {
  float x=fabsf(d.x),z=fabsf(d.z),slope=slopes[i];
  return slope<1e6f && d.y>slope*(x>z ? x : z);
}
// Ray vectors share their Y component across a row. Until a ray both
// reaches a column and descends to its top it cannot meet a block there.
typedef struct { float start[SECTORS]; bool any; } AirRow;
static inline AirRow clear_air(V o,RayRow row,float far,float speed) {
  AirRow a={0};
  if (!worker || row.sy>0 || row.wet) return a;
  for (int i=0;i<SECTORS;i++) {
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
// Both moving and steady cameras invoke this inner loop. Outlining it
// costs around a millisecond per aerial view on the Cortex-A7.
static inline __attribute__((always_inline)) Hit render_hit(V o,V d,float far,RayRow row,
                                                           const AirRow *a,const float *roof) {
  float end=far;
  if (roof) {
    int i=sector(d);
    if (above_horizon(d,i)) return (Hit){-1,-1,0,far};
    float leave=roof[i]*row.b;
    if (leave<end) end=leave;
  }
  float skip=a && a->any ? a->start[sector(d)] : 0;
  if (skip>=end) return (Hit){-1,-1,0,far};
  return sight_line(o,d,far,row,skip,end);
}
