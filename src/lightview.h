#pragma once
#include "lightquad.h"
#ifdef LW_LIGHT_REFERENCE
static bool referenceBeams;
#else
enum { referenceBeams=0 };
#endif
// Clip once, then draw a narrow strip in screen space. Interpolate 1/z
// and distance/z so the bright flecks travel at the same world speed
// even on a grazing view. No voxel or character under the beam is edited.
// In a dense build, a distant shaft is already narrower than a terrain
// sample. Blend its two nearest pixels and keep the travelling bright
// spots. Multiplying by inverse depth avoids a division per sample.
static inline __attribute__((always_inline)) void fine_strip(bool swap,int left,int right,float p0,float q0,float q1,
                       float iz,float end,float span,D color,int x0,int x1) {
  int minU=swap ? x0 : 0,h=swap ? x1 : SH;
  D core=mix(color,WHITE,89);
  float df=(end-iz)*span,dv=(q1-q0)*span;
  if(!referenceBeams && !swap && fabsf(dv)<.13f && right-left>=3)
    left=fine_lanes(left,right,p0,q0,iz,df,dv,color,core);
  for(int i=left;i<=right;i++) {
    float v=q0+(i-p0)*dv,f=iz+(i-p0)*df;
    int u=fl(v+.5f);
    if(u<0 || u>=(swap ? SW : SH)) continue;
    int x=swap ? u : i,y=swap ? i : u;
    if(u>=minU && u<h && (depth[y][x]+.012f)*f>=1) pixels[y][x]=core;
    int k=u+(u<v ? 1 : -1);
    if(k<minU || k>=h) continue;
    x=swap ? k : i; y=swap ? i : k;
    if((depth[y][x]+.012f)*f>=1)
      pixels[y][x]=mix(pixels[y][x],color,64+(int)(292*fabsf(v-u)));
  }
}
// Fix the major axis outside the sample loop. Straight strokes
// visit adjacent columns, steep ones visit adjacent rows.
static inline __attribute__((always_inline)) void stroke_strip(
    bool swap,int left,int right,float p0,float q0,float q1,float iz,float end,
    float spanLength,float span,float lo,float hi,float clock,D color,bool dense,int startX,int stopX) {
  int height=swap ? stopX : SH;
  if(dense && iz<.17f && end<.17f && spanLength>1) {
    fine_strip(swap,left,right,p0,q0,q1,iz,end,span,color,startX,stopX);
    return;
  }
  if(!referenceBeams && !swap && dense && right-left>=3)
    left=thick_lanes(left,right,p0,q0,q1,iz,end,span,lo,hi,clock,color);
  for(int i=left;i<=right;i++) {
    float t=limit((i-p0)*span,0,1);
    float f=iz+t*(end-iz),d=1/f;
    float v=q0+t*(q1-q0);
    int center=fl(v+.5f);
    if(center<(swap ? startX : 0)-8 || center>height+8) continue;
    float u=(lo*iz+t*(hi*end-lo*iz))*d;
    float wave=(u-clock)*.5f;
    wave-=fl(wave);
    float pulse=limit(1-(wave<.5f ? wave : 1-wave)*10,0,1);
    float radius=limit(.023f*focal*f,.85f,3.2f)+pulse*.87f;
    int outer=min(8,(int)(radius*2+2));
    float core=radius*(.4f+.47f*pulse);
    float edge=outer+.5f,slope=93.f/(edge-radius);
    for(int k=max(swap ? startX : 0,center-outer);k<=min(height-1,center+outer);k++) {
      int x=swap ? k : i,y=swap ? i : k;
      if(d>depth[y][x]+.012f) continue;
      float r=fabsf(k-v);
      D ink=r<core ? WHITE : color;
      int strength=r<=radius ? 227 : (int)((edge-r)*slope);
      pixels[y][x]=mix(pixels[y][x],ink,strength);
    }
  }
}
static void light_strip(Lens l,V base,V axis,float length,float clock,D color,bool dense,int startX,int stopX) {
  if(length<.03f) return;
  V a=add(base,mul(l.eye,-1));
  float z=dot(l.forward,a),dz=dot(l.forward,axis);
  float lo=0,hi=length;
  const float near=.24f;
  if(dz>.00001f) {
    lo=fmaxf(lo,(near-z)/dz);
    hi=fminf(hi,(farclip-z)/dz);
  } else if(dz<-.00001f) {
    lo=fmaxf(lo,(farclip-z)/dz);
    hi=fminf(hi,(near-z)/dz);
  } else if(z<near || z>farclip) return;
  if(hi<=lo) return;
  V one=add(a,mul(axis,lo)),two=add(a,mul(axis,hi));
  float iz=1/(z+dz*lo),end=1/(z+dz*hi);
  float x0=160+focal*dot(l.right,one)*iz,y0=120-focal*dot(l.up,one)*iz;
  float x1=160+focal*dot(l.right,two)*end,y1=120-focal*dot(l.up,two)*end;
  if((x0<startX-9 && x1<startX-9) || (x0>stopX+9 && x1>stopX+9) ||
     (y0< -9 && y1< -9) || (y0>SH+9 && y1>SH+9)) return;
  bool swap=fabsf(y1-y0)>fabsf(x1-x0);
  float p0=swap ? y0 : x0,p1=swap ? y1 : x1;
  float q0=swap ? x0 : y0,q1=swap ? x1 : y1;
  int width=swap ? SH : stopX;
  int left=max(swap ? 0 : startX,fl(fminf(p0,p1)+.5f)),right=min(width-1,fl(fmaxf(p0,p1)+.5f));
  if(left>right) return;
  float span=fabsf(p1-p0)>.0001f ? 1/(p1-p0) : 0;
  if(swap) stroke_strip(true,left,right,p0,q0,q1,iz,end,fabsf(p1-p0),span,lo,hi,clock,color,dense,startX,stopX);
  else stroke_strip(false,left,right,p0,q0,q1,iz,end,fabsf(p1-p0),span,lo,hi,clock,color,dense,startX,stopX);
}
#include "vaultglow.h"
// Each travelling spark has two concentric discs. They share a center
// and depth. Project once and keep both blends in a single pixel visit.
// Radius and squared distance are integers, so the weights are exact.
static struct { U halo; uint16_t heart; } sparkWeight[12][122];
static void prepare_sparks(void) {
  if(sparkWeight[1][0].halo) return;
  for(int r=1;r<=11;r++) {
    int n=r*r+1;
    for(int d=0;d<n;d++) {
      sparkWeight[r][d].halo=118*(n-d)/n;
      sparkWeight[r][d].heart=min(256,318*(n-d)/n);
    }
  }
}
static void moving_spark(Lens l,V pos,D col,int left,int right) {
  if(referenceBeams) {
    clipped_glint(l,pos,.096f,col,118,left,right);
    clipped_glint(l,pos,.038f,WHITE,318,left,right);
    return;
  }
  V delta=add(pos,mul(l.eye,-1));
  float z=dot(l.forward,delta);
  if(z<.52f || z>farclip) return;
  float dx=focal*dot(l.right,delta),dy=focal*dot(l.up,delta);
  if(dx<(left-173)*z || dx>(right-147)*z || fabsf(dy)>134*z) return;
  int x=(int)(160.5f+dx/z),y=(int)(120.5f-dy/z);
  int outer=(int)limit(.096f*focal/z+.5f,1,11);
  if(x<left-outer || x>=right+outer || y< -outer || y>=SH+outer) return;
  int inner=(int)limit(.038f*focal/z+.5f,1,11);
  int first=max(left,x-outer),last=min(right-1,x+outer);
  for(int v=max(0,y-outer);v<=min(SH-1,y+outer);v++) {
    int a=(v-y)*(v-y);
    for(int u=first;u<=last;u++) {
      int d=a+(u-x)*(u-x);
      if(d>outer*outer || z>depth[v][u]+.006f) continue;
      D pixel=mix(pixels[v][u],col,sparkWeight[outer][d].halo);
      if(d<=inner*inner) pixel=mix(pixel,WHITE,sparkWeight[inner][d].heart);
      pixels[v][u]=pixel;
    }
  }
}
// When several shafts cross, alpha blends must stay in block order.
// Give the worker a disjoint set of columns, including the glints on
// the seam. The camera and traced lights remain fixed until the join.
static void light_columns(Lens l,float t,bool dense,int left,int right) {
  for(int i=0;i<lightGrid.count;i++) {
    int k=lightGrid.cells[i],a=world[k];
    V q=v(k%W+.5f,k/(W*W)+.5f,k/W%W+.5f);
    V diff=add(q,mul(l.eye,-1));
    if(fabsf(diff.y)>farclip) continue;
    float z=dot(l.forward,diff);
    bool active=lightGrid.lit[i];
    bool close=z>.3f && z<14 && fabsf(dot(l.right,diff))<view_span(z)+1;
    if(receiver(a)) {
      if(close && active) {
        float phase=t*PI;
        for(int j=0;j<4;j++) {
          float angle=phase+PI*.5f*j;
          V corner=v(cosf(angle)*.59f,.51f+.11f*sinf(angle*2),sinf(angle)*.59f);
          clipped_glint(l,add(q,corner),.058f,j&1 ? TEAL : WHITE,382,left,right);
        }
      }
      continue;
    }
    int dir=optic_face(a);
    V axis=v(glowX[dir],0,glowZ[dir]);
    D col=projector(a) ? 0xffaf2e : active ? 0x50faff : 0x79a3da;
    if(active && lightGrid.distance[i]>1) {
      V start=add(q,mul(axis,.51f));
      float len=.5f*lightGrid.distance[i]-.52f;
      light_strip(l,start,axis,len,t,col,dense,left,right);
      if(len>1 && z<14 && z>-len && fabsf(diff.y)<9) {
        for(float run=fmodf(t,2);run<len;run+=2) {
          V pulse=add(start,mul(axis,run));
          moving_spark(l,pulse,col,left,right);
        }
      }
      if(lightGrid.distance[i]<2*LIGHT_SPAN) {
        V hit=add(start,mul(axis,len));
        clipped_glint(l,hit,.16f,col,113,left,right);
        clipped_glint(l,hit,.061f,WHITE,396,left,right);
      }
    }
    if(!close || z>9 || k+W*W>=SZ || solid(world[k+W*W])) continue;
    // A floating arrow shows the new bearing after each turn. Mounts
    // with a cap still have the direction inlaid on their side faces.
    V above=add(q,v(0,.70f+.035f*sinf(t*PI),0));
    V cross=v(-axis.z,0,axis.x);
    if(prism(a) && vault_at(k)==2 && world[k-W*W]==LAMP) {
      // Twin brass marks have the same meaning as on the vault chart.
      col=GOLD;
      for(int side=-1;side<=1;side+=2) {
        V fleck=add(above,mul(cross,.34f*side));
        clipped_glint(l,fleck,.078f,GOLD,323,left,right);
        clipped_glint(l,fleck,.038f,WHITE,370,left,right);
      }
    }
    for(int j=-3;j<=3;j++)
      clipped_glint(l,add(above,mul(axis,j*.084f)),.072f,j==3 ? WHITE : col,408,left,right);
    for(int j=0;j<=1;j++) for(int sign=-1;sign<=1;sign+=2) {
      V wing=add(mul(axis,.165f-j*.084f),mul(cross,sign*(.09f+j*.084f)));
      clipped_glint(l,add(above,wing),.070f,col,412,left,right);
    }
  }
}

static struct { Lens lens; float clock; } beamPass;
static void right_lights(void) {
  light_columns(beamPass.lens,beamPass.clock,true,SW/2,SW);
}
static void light_scene(Lens l,float fraction) {
  vault_lights(l,fraction);
  if(!lightGrid.count) return;
  prepare_sparks();
  trace_lights();
  float t=(s.tick%72+fraction)/12.f;
  int nearbyBeams=0;
  if(lightGrid.count>24) for(int i=0;i<lightGrid.count;i++) {
    if(lightGrid.distance[i]<=1) continue;
    int k=lightGrid.cells[i];
    if(fabsf(k/(W*W)+.5f-l.eye.y)>14) continue;
    float area=farclip+lightGrid.distance[i]*.5f;
    if(fabsf(k%W+.5f-l.eye.x)<area && fabsf(k/W%W+.5f-l.eye.z)<area) nearbyBeams++;
  }
  bool dense=nearbyBeams>24;
  if(worker && dense) {
    beamPass.lens=l;
    beamPass.clock=t;
    rowJob=right_lights;
    SDL_SemPost(begin_rows);
    light_columns(l,t,true,0,SW/2);
    SDL_SemWait(rows_done);
    rowJob=NULL;
  } else light_columns(l,t,dense,0,SW);
}
