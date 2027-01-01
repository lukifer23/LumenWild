#pragma once
// Terrain is traced with one ray for every four pixels. Each ray keeps the
// surface it met and where, in 1/256ths of a block. The three pixels in
// between need no rays of their own:
//  * On one flat surface, the texel between two hits is their midpoint.
//  * Between two surfaces, the pixel belongs to the nearer one if its ray
//    passes through that block's face, and otherwise to the other.
// Everything but the edge test is integer work. Comparing floats stalls
// the Cortex-A7, so the edge test compares whole cells as well.
typedef struct { D key,place; float t; D shade; } Coarse; // place: across | along<<16, shade: light | fog<<16
static Coarse coarse[SH/2+1][SW/2+1];
// key: material, 2 bits of axis, 1 of facing, 2 of finish, then the plane.
enum { NO_SURFACE, TEXTURED, LIVELY, LETTERED };
enum { AXIS_BIT=8, FRONT_BIT=10, FINISH_BIT=11, PLANE_BIT=13 };
static bool crispPicture=true;
static U crispFinish[MATERIALS];
// At twelve blocks a texel is as wide as a ray. Nearer ones are most of
// the work, so a long frame draws the reach in and a short one lets it
// out again. Edges are always solved. Frames that are never displayed,
// such as those in the tests, keep the full reach.
enum { CRISP_REACH=12, CRISP_LEAST=3 };
static float crispReach=CRISP_REACH;
static Uint64 paintBegan;
static void crisp_budget(void) {
  if(!paintBegan) return;
  float ms=1000.f*(SDL_GetPerformanceCounter()-paintBegan)/SDL_GetPerformanceFrequency();
  paintBegan=0;
  // Hold still between the two limits, or the sharp ground visibly breathes.
  crispReach=limit(crispReach+(ms>13.3f ? fmaxf(-2.5f,2.5f*(13.3f-ms)) : ms<12.6f ? .12f : 0),CRISP_LEAST,CRISP_REACH);
}
static struct { V o,f,rt,up; D horizon,reach; } crisp;
static SDL_atomic_t crispRow;
enum { BAND=12 }; // Screen rows a worker claims at a time.
// Halfway between two places, without letting one half carry into the other.
static inline D midpoint(D a,D b) { return (a&b)+(((a^b)>>1)&0x7fff7fffu); }
enum { TEXEL_BITS=(int)0xffe0ffe0u, CELL_BITS=(int)0xff00ff00u };
static inline D crisp_texel(const Coarse *c,D place) {
  int side=c->key>>AXIS_BIT&3,x=place>>5&7,y=place>>18&56;
  D a=tex[c->key&255][side][x+(side==1 ? y : 56-y)];
  return mix(lit(a,c->shade&0xffff),crisp.horizon,c->shade>>16);
}
// The three missing pixels of one surface share its light and its air.
static inline void crisp_three(const Coarse *c,D down,D both,D right,D *below,D *beside) {
#if defined(TEKKO) && defined(__ARM_NEON)
  int side=c->key>>AXIS_BIT&3,turn=side==1 ? 0 : 56,fog=c->shade>>16;
  const D *t=tex[c->key&255][side];
  uint32x2_t low=vld1_lane_u32(t+((down>>5&7)+((down>>18&56)^turn)),vdup_n_u32(0),0);
  low=vld1_lane_u32(t+((both>>5&7)+((both>>18&56)^turn)),low,1);
  uint32x2_t high=vld1_dup_u32(t+((right>>5&7)+((right>>18&56)^turn)));
  int16_t light=c->shade&0xffff;
  // Doubling high multiply: (2 * 128x * light) >> 16 is x * light >> 8.
  int16x8_t p=vqdmulhq_n_s16(vreinterpretq_s16_u16(vshll_n_u8(vreinterpret_u8_u32(low),7)),light);
  int16x8_t q=vqdmulhq_n_s16(vreinterpretq_s16_u16(vshll_n_u8(vreinterpret_u8_u32(high),7)),light);
  uint16x8_t air=vmull_u8(vreinterpret_u8_u32(vdup_n_u32(crisp.horizon)),vdup_n_u8(fog));
  uint16x8_t x=vmlaq_n_u16(air,vmovl_u8(vqmovun_s16(p)),256-fog);
  uint16x8_t y=vmlaq_n_u16(air,vmovl_u8(vqmovun_s16(q)),256-fog);
  vst1_u32(below,vreinterpret_u32_u8(vshrn_n_u16(x,8)));
  vst1_lane_u32(beside,vreinterpret_u32_u8(vshrn_n_u16(y,8)),0);
#else
  below[0]=crisp_texel(c,down);below[1]=crisp_texel(c,both);*beside=crisp_texel(c,right);
#endif
}
static __attribute__((noinline)) bool through_hole(D key,D place) {
  int u=place&0xffff,w=place>>16;
  int side=key>>AXIS_BIT&3;
  V p=side==0 ? v(0,w/256.f,u/256.f) : side==1 ? v(u/256.f,0,w/256.f) : v(u/256.f,w/256.f,0);
  return !opaque_texel(key&255,side,p);
}
static inline bool holed(D key) { return optics[key&255]&CUTOUT; }
// Does the ray through this pixel pass the face that c's ray met?
static inline bool covers(const Coarse *c,V base,float across) {
  int side=c->key>>AXIS_BIT&3,plane=c->key>>PLANE_BIT,u,w;
  V o=crisp.o;
  float x=base.x+crisp.rt.x*across,z=base.z+crisp.rt.z*across;
  if(side==1) {
    float t=(plane-o.y)/base.y;
    u=(int)((o.x+x*t)*256);w=(int)((o.z+z*t)*256);
  } else if(side==0) {
    float t=(plane-o.x)/x;
    u=(int)((o.z+z*t)*256);w=(int)((o.y+base.y*t)*256);
  } else {
    float t=(plane-o.z)/z;
    u=(int)((o.x+x*t)*256);w=(int)((o.y+base.y*t)*256);
  }
  if(((u^(c->place&0xffff))|(w^(c->place>>16)))>>8) return false;
  return !holed(c->key) || !through_hole(c->key,u|(D)w<<16);
}
enum { PLANE_MASK=~((1<<AXIS_BIT)-1)&~(3<<FINISH_BIT) };
static inline __attribute__((always_inline)) void between(const Coarse *a,const Coarse *b,V base,float across,
                                                         const D *pa,const D *pb,D *out,float *z) {
  D ka=a->key,kb=b->key,ta=distance_key(a->t),tb=distance_key(b->t);
  if(!((ka^kb)&PLANE_MASK) && ka) {
    if(ka==kb && ta>=crisp.reach) return;
    D place=midpoint(a->place,b->place);
    bool second=ka!=kb && ((place^a->place)&CELL_BITS);
    const Coarse *c=second ? b : a;
    if(ta>=crisp.reach || (c->key>>FINISH_BIT&3)!=TEXTURED || (holed(c->key) && through_hole(c->key,place))) *out=second ? *pb : *pa;
    else *out=crisp_texel(c,place);
    return;
  }
  bool first=kb==0 || (ka && ta<tb);
  if(!covers(first ? a : b,base,across)) first=!first;
  *out=first ? *pa : *pb;
  *z=first ? a->t : b->t;
}
static __attribute__((noinline)) void crisp_row(int r) {
  coarse[r][SW/2]=coarse[r][SW/2-1];
  if(r+1<SH/2) coarse[r+1][SW/2]=coarse[r+1][SW/2-1];
  const Coarse *a=coarse[r],*b=coarse[r+1<SH/2 ? r+1 : r];
  int j=2*r,lower=r==SH/2-1 ? j : j+2;
  const D *pa=pixels[j],*pb=pixels[lower];
  V top=add(crisp.f,mul(crisp.up,rayOffset[280-j])),low=add(crisp.f,mul(crisp.up,rayOffset[279-j]));
  D ka=a->key,kc=b->key;
  for(int i=0;i<SW;i+=2,a++,b++) {
    D kb=a[1].key,kd=b[1].key,first=ka,third=kc;
    ka=kb;kc=kd;
    int next=i==SW-2 ? i : i+2;
    if(first==kb && first==third && first==kd) {
      if(distance_key(a->t)>=crisp.reach || (first>>FINISH_BIT&3)!=TEXTURED) continue;
      D place=a->place;
      if(!(((place^b[1].place)|(place^b->place)|(place^a[1].place))&TEXEL_BITS)) continue;
      if(!holed(first)) {
        D right=midpoint(place,a[1].place),down=midpoint(place,b->place),both=midpoint(place,b[1].place);
        crisp_three(a,down,both,right,&pixels[j+1][i],&pixels[j][i+1]);
        continue;
      }
    }
    // Lettering already drew its own four pixels.
    if((first>>FINISH_BIT&3)==LETTERED) continue;
    if(first|kb) between(a,a+1,top,rayOffset[i+1],pa+i,pa+next,&pixels[j][i+1],&depth[j][i+1]);
    if(first|third) between(a,b,low,rayOffset[i],pa+i,pb+i,&pixels[j+1][i],&depth[j+1][i]);
    bool cross=((first^kd)&PLANE_MASK) && !((kb^third)&PLANE_MASK);
    if(cross) { if(kb|third) between(a+1,b,low,rayOffset[i+1],pa+next,pb+i,&pixels[j+1][i+1],&depth[j+1][i+1]); }
    else if(first|kd) between(a,b+1,low,rayOffset[i+1],pa+i,pb+next,&pixels[j+1][i+1],&depth[j+1][i+1]);
  }
}
static void crisp_seams(void) {
  for(;;) {
    int r=SDL_AtomicAdd(&crispRow,BAND/2);
    if(r>=SH/2) break;
    crisp_row(r);
  }
}
// Traced pixels are never rewritten, because the row above reads them.
static void prepare_crisp(void) {
  for(int m=0;m<MATERIALS;m++)
    crispFinish[m]=m==SEA || rail(m) || m==BAKING || m==BROWNING ? LIVELY : TEXTURED;
}
static void crisp_ready(Player *p) {
  crisp.o=eyes(p);crisp.f=dir(p);crisp.rt=v(cosf(p->yaw),0,sinf(p->yaw));
  crisp.up=v(-sinf(p->yaw)*sinf(p->pitch),cosf(p->pitch),cosf(p->yaw)*sinf(p->pitch));
  crisp.reach=distance_key(crispReach);
  crisp.horizon=weather_at(crisp.o,get(crisp.o)==SEA).horizon;
}
