#pragma once
// Terrain rays stop on a one-cell border on every face. Each move in
// this grid changes exactly one coordinate, so a ray meets OUTSIDE before
// it can leave the array. This keeps bounds checks out of the inner loop.
// Only the renderer uses these indices. All gameplay uses the real world.
enum { ROW_STRIDE=WIDE_SIDE+2, LAYER_STRIDE=ROW_STRIDE*ROW_STRIDE, OUTSIDE=255 };
_Static_assert((int)MATERIALS<OUTSIDE,"terrain needs one reserved byte");
static U renderGrid[LAYER_STRIDE*(H+2)];
static inline int picture_cell(int x,int y,int z) {
  return (x+1)+(z+1)*ROW_STRIDE+(y+1)*LAYER_STRIDE;
}
static int picture_index(int k) {
  return !valid_cell(k) ? -1 : picture_cell(k%W,k/(W*W),k/W%W);
}
#include "lightfield.h"
static void prepare_landscape(void) {
  static int width;
  static D version;
  if (width!=W) {
    memset(renderGrid,OUTSIDE,sizeof renderGrid);
    clear_lamps();
    memset(redraw,1,sizeof redraw);
    width=W;
  } else if (version==terrainRevision) return;
  for(int i=0;i<SZ/SAVE_PAGE;i++) if(redraw[i]) {
    int start=i*SAVE_PAGE;
    for(int k=start;k<start+SAVE_PAGE;k+=W) {
      int y=k/(W*W),z=k/W%W;
      index_lamps(world+k,y,z);
      memcpy(renderGrid+picture_cell(0,y,z),world+k,W);
    }
    redraw[i]=0;
  }
  relight();
  version=terrainRevision;
}
// For non-negative binary32 distances the bit pattern has the same
// order as the value. This avoids repeated VFP condition transfers on
// the Cortex-A7. Normalize signed zero before entering the loop.
static inline D distance_key(float f) {
  D key;
  memcpy(&key,&f,sizeof key);
  return key;
}
static inline __attribute__((always_inline)) Hit sight_line(V o,V d,float range,RayRow row,float skip,float end) {
  int x=row.x,y=row.y,z=row.z,sy=row.sy;
  if (!inside(x,y,z)) return (Hit){-1,-1,0,range};
  int sx=d.x<0 ? -1 : 1,sz=d.z<0 ? -1 : 1;
  float a=1/(fabsf(d.x)+1e-8f),c=1/(fabsf(d.z)+1e-8f);
  float u=fabsf(sx<0 ? o.x-x : x+1-o.x)*a,r=fabsf(sz<0 ? o.z-z : z+1-o.z)*c;
  float b=row.b,w=fabsf(row.w),t=0;
  int last=-1,side=0;
  if (skip>0) {
    // Preserve the reference march's rounding at oblique edges. The
    // fast start is the only move which can jump over the border.
    while (u<skip) { u+=a; x+=sx; }
    while (r<skip) { r+=c; z+=sz; }
    while (w<skip) { w+=b; y+=sy; }
    if (!inside(x,y,z)) return (Hit){-1,-1,0,range};
  }
  int k=picture_cell(x,y,z);
  // The caller has already rejected an empty interval. Preserve the
  // original far plane on a miss, even if the sky ends the walk early.
  D stop=distance_key(end);
  do {
    int h=renderGrid[k];
    if (h==OUTSIDE) break;
    if (h && !(h==SEA && row.wet) &&
        (!(optics[h]&CUTOUT) || ((t>0 || h==GLASS) && opaque_texel(h,side,add(o,mul(d,t))))))
      return (Hit){k,last,side,t};
    last=k;
    bool firstX=distance_key(u)<distance_key(r);
    // On equal crossings the Z face wins, then Y, then X, like trace_row.
    if (firstX && distance_key(u)<distance_key(w)) {
      k+=sx;
      side=0; t=u; u+=a;
    } else if (firstX || distance_key(w)<distance_key(r)) {
      k+=sy*LAYER_STRIDE;
      side=1; t=w; w+=b;
    } else {
      k+=sz*ROW_STRIDE;
      side=2; t=r; r+=c;
    }
  } while(distance_key(t)<stop);
  return (Hit){-1,-1,0,range};
}
