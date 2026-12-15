#pragma once
// Four adjacent screen columns at once. Keep one depth test and one
// blend per covered pixel, with the same rounding as the scalar path.
// Only horizontal-major shafts use this path. Their rows are contiguous.
typedef float BeamF __attribute__((vector_size(16)));
typedef int32_t BeamI __attribute__((vector_size(16)));
typedef uint32_t BeamD __attribute__((vector_size(16)));

static inline BeamF beam_float(BeamI x) { return __builtin_convertvector(x,BeamF); }
static inline BeamI beam_int(BeamF x) { return __builtin_convertvector(x,BeamI); }
static inline BeamI beam_floor(BeamF x) {
  BeamI i=beam_int(x);
  return i+(BeamI)(x<beam_float(i));
}
static inline BeamF beam_choose(BeamI m,BeamF a,BeamF b) {
  return (BeamF)(((BeamI)a&m)|((BeamI)b&~m));
}
static inline BeamF beam_abs(BeamF r) { return (BeamF)((BeamI)r&0x7fffffff); }
static inline BeamF beam_unit(BeamF a) {
  BeamF zero={0},one=zero+1.f;
  return beam_choose(a<zero,zero,beam_choose(a>one,one,a));
}
#if defined(__ARM_NEON) && !defined(__ARM_BIG_ENDIAN)
#include <arm_neon.h>
static inline BeamD beam_mix(BeamD a,BeamD b,BeamD k) {
  // Every live weight is at most 227. Expand it once to all four
  // channels, then blend eight independent bytes per multiply.
  uint8x16_t before=vreinterpretq_u8_u32(a),after=vreinterpretq_u8_u32(b);
  uint8x16_t alpha=vreinterpretq_u8_u32(k*0x01010101u);
  uint16x8_t low=vshll_n_u8(vget_low_u8(before),8);
  uint16x8_t high=vshll_n_u8(vget_high_u8(before),8);
  low=vmlsl_u8(low,vget_low_u8(before),vget_low_u8(alpha));
  high=vmlsl_u8(high,vget_high_u8(before),vget_high_u8(alpha));
  low=vmlal_u8(low,vget_low_u8(after),vget_low_u8(alpha));
  high=vmlal_u8(high,vget_high_u8(after),vget_high_u8(alpha));
  return vreinterpretq_u32_u8(vcombine_u8(vshrn_n_u16(low,8),vshrn_n_u16(high,8)))&0xffffff;
}
#else
static inline BeamD beam_mix(BeamD a,BeamD b,BeamD k) {
  // x * (256-k) + y * k = (x << 8) + (y-x) * k, modulo 2^32.
  BeamD rb=a&0xff00ff,g=a&0xff00;
  BeamD mixrb=(rb<<8)+((b&0xff00ff)-rb)*k;
  BeamD mixg=(g<<8)+((b&0xff00)-g)*k;
  return ((mixrb>>8)&0xff00ff)|((mixg>>8)&0xff00);
}
#endif
static inline BeamF beam_depth(int y,int x) {
  BeamF z; memcpy(&z,&depth[y][x],sizeof z);
  return z+.012f;
}
static inline BeamD beam_color(int y,int x) {
  BeamD c; memcpy(&c,&pixels[y][x],sizeof c);return c;
}
static inline void beam_store(int y,int x,BeamD before,BeamD after,BeamD mask) {
  BeamD v=(before&~mask)|(after&mask);
  memcpy(&pixels[y][x],&v,sizeof v);
}

static int thick_lanes(int left,int right,float p0,float q0,float q1,float iz,float end,
                       float span,float lo,float hi,float clock,D color) {
  BeamF zero={0},offset={0,1,2,3};BeamD ink=(BeamD){0}+color;
  for(;left+3<=right;left+=4) {
    BeamF t=beam_unit((offset+(float)left-p0)*span);
    BeamF f=iz+t*(end-iz),d=1.f/f;
    BeamF v=q0+t*(q1-q0);
    BeamI c=beam_floor(v+.5f);
    int start=min(c[0],c[3]),stop=max(c[0],c[3]);
    if(stop< -8 || start>=SH+8) continue;
    BeamF u=(lo*iz+t*(hi*end-lo*iz))*d;
    BeamF wave=(u-clock)*.5f;
    wave-=beam_float(beam_floor(wave));
    BeamF pulse=beam_unit(1.f-beam_choose(wave<.5f,wave,1.f-wave)*10.f);
    BeamF r=.023f*focal*f;
    BeamF radius=beam_choose(r<.85f,zero+.85f,beam_choose(r>3.2f,zero+3.2f,r))+pulse*.87f;
    BeamI out=beam_int(radius*2.f+2.f);
    BeamI outer=out-((out-8)&(out>8));
    BeamF core=radius*(.4f+.47f*pulse);
    BeamF edge=beam_float(outer)+.5f;
    // Every sample in a column uses the same falloff. Match stroke_strip
    // exactly, including the point where we round to a float.
    BeamF slope=93.f/(edge-radius);
    int limit=max(max(outer[0],outer[1]),max(outer[2],outer[3]));
    for(int k=max(0,start-limit);k<=min(SH-1,stop+limit);k++) {
      BeamF dist=beam_abs((float)k-v);
      BeamD active=(BeamD)((c-outer<=k)&(c+outer>=k)&(d<=beam_depth(k,left)));
      BeamD inner=(BeamD)(dist<core);
      BeamD shade=(inner&WHITE)|(~inner&ink);
      BeamF halo=(edge-dist)*slope;
      BeamD alpha=(BeamD)beam_int(beam_choose(dist<=radius,zero+227.f,halo));
      BeamD base=beam_color(k,left);
      beam_store(k,left,base,beam_mix(base,shade,alpha),active);
    }
  }
  return left;
}
// A distant shaft covers the two nearest rows. When four samples
// share those rows, the bright center can move between them without
// changing the order of overlapping beams. Fall back at a corner.
static int fine_lanes(int left,int right,float p0,float q0,float iz,float df,float dv,
                      D color,D center) {
  BeamF offset={0,1,2,3};
  for(;left+3<=right;left+=4) {
    BeamF x=offset+(float)left-p0;
    BeamF v=q0+x*dv,f=iz+x*df;
    BeamI u=beam_floor(v+.5f);
    BeamI below=(BeamI)(v>beam_float(u));
    BeamI low=u-1-below;
    int row=low[0];
    if(row==low[3] && (unsigned)row<SH-1) {
      BeamD alpha=(BeamD)beam_int(292.f*beam_abs(v-beam_float(u)))+64;
      BeamD base=beam_color(row,left),other=beam_color(row+1,left);
      BeamD flip=(BeamD)below;
      BeamD old=(other&flip)|(base&~flip);
      BeamD blend=beam_mix(old,(BeamD){0}+color,alpha);
      BeamD top=(flip&center)|(~flip&blend);
      BeamD bottom=(~flip&center)|(flip&blend);
      beam_store(row,left,base,top,(BeamD)(beam_depth(row,left)*f>=1.f));
      beam_store(row+1,left,other,bottom,(BeamD)(beam_depth(row+1,left)*f>=1.f));
    } else {
      for(int j=0;j<4;j++) {
        int a=u[j],b=a+(below[j] ? 1 : -1),i=left+j;
        if((unsigned)a>=SH) continue;
        if((depth[a][i]+.012f)*f[j]>=1) pixels[a][i]=center;
        if((unsigned)b<SH && (depth[b][i]+.012f)*f[j]>=1)
          pixels[b][i]=mix(pixels[b][i],color,64+(int)(292*fabsf(v[j]-a)));
      }
    }
  }
  return left;
}
