#pragma once
// Small jointed models share the terrain depth buffer. Local Z faces forward.
typedef struct { int first,end,step; bool stamp; } Slice;
typedef struct { V eye, right, up, forward; const Slice *slice; } Lens;
typedef struct { V pos, right, up, forward; } Joint;
typedef struct { float x,y,iz; } Vertex;
#include "motion.h"
// Match the first-person stroke and observers' shoulder and leg poses.
// Start with the push, hold the glide, then ease back to paddling.
static float wave_stroke(int id) {
  int left=s.reef.glide[id];
  if(!left) return 0;
  float t=left+1-poseFraction;
  float k=limit(fminf((BURST_TICKS-t)*.5f,t*.275f),0,1);
  return k*k*(3-2*k);
}
// The main thread samples the music once before the terrain pass. Both
// halves of a split resident must see the same pose even on a beat edge.
static struct {
  bool live;
  int cell;
  V center;
  float step,sway,pulse;
} houseBeat;
static bool hears_box(V pos,float height) {
  if(!houseBeat.live) return false;
  pos.y+=height;
  V d=add(houseBeat.center,mul(pos,-1));
  // One bounded trace per nearby listener. Closed walls stop the dance,
  // open doorways let it through. Never move an actor's collision body.
  return dot(d,d)<16 && trace(pos,d,1.f,BODY_RAY).k==houseBeat.cell;
}

static float swing, windup, equipDip;
static float pilotBank,pilotPitch,pilotBoost;
static bool prismSail,racing;
static D struck, placed;
static float followThrough, strokeSide=1, offering;
static bool mining,punch;
static Lens lens(Player *p) {
  float a = p->yaw, b = p->pitch;
  return (Lens){eyes(p),v(cosf(a),0,sinf(a)),
          v(-sinf(a)*sinf(b),cosf(b),cosf(a)*sinf(b)),dir(p),NULL};
}
static Joint upright(V pos, float a) {
  return (Joint){pos,v(cosf(a),0,sinf(a)),v(0,1,0),v(sinf(a),0,-cosf(a))};
}
static V local_point(Joint j,float x,float y,float z) {
  return add(j.pos,add(mul(j.right,x),add(mul(j.up,y),mul(j.forward,z))));
}
static Joint pivot(Joint base,float x,float y,float z,float angle) {
  Joint j = base;
  j.pos = local_point(base,x,y,z);
  j.up = add(mul(base.up,cosf(angle)),mul(base.forward,-sinf(angle)));
  j.forward = add(mul(base.forward,cosf(angle)),mul(base.up,sinf(angle)));
  return j;
}
// The sleeve is the final 3D layer. Use inverse depth for self-occlusion
// so an adjacent wall cannot cut off fingers or the tool. In the standard
// view each sample covers the same 2x2 footprint as a terrain ray.
static int handStep,actorStep;
// Drafts may put many surfaces over one sample. Keep only the nearest
// one at terrain resolution before blending it into the finished scene.
typedef float StampDistance __attribute__((vector_size(16)));
typedef D StampWord __attribute__((vector_size(16)));
_Static_assert(SH%16==0,"two whole banks of four 2x2 samples");
static StampDistance stampZ[SH/8][SW/2];
static StampWord stampInk[SH/8][SW/2];
// Process vertically adjacent samples together. This keeps the same
// horizontal additions as the scalar rasterizer, including edge ties.
static inline void ghost_face(Vertex a,float dx,float dy,float ex,float ey,float area,
                              float du,float dw,int x0,int y0,int x1,int y1,D color) {
  StampWord ink={color,color,color,color};
  x0&=~1; y0&=~1;
  float r=x0+1-a.x;
  for(int j=y0&~7;j<=y1;j+=8) {
    StampDistance y={j,j+2,j+4,j+6};
    StampWord lanes=(StampWord)((y>=(float)y0)&(y<=(float)y1));
    y+=1.f; y-=a.y;
    StampDistance u=r*ey-y*ex,w=y*dx-r*dy;
    for(int x=x0;x<=x1;x+=2,u+=ey*2.f,w-=dy*2.f) {
      StampWord covered=lanes & (StampWord)((u>=0.f)&(w>=0.f)&(u+w<=area));
      StampDistance iz=a.iz+du*u+dw*w,was=stampZ[j/8][x/2];
      StampWord mask=covered & (StampWord)(iz>was);
      stampZ[j/8][x/2]=(StampDistance)((mask & (StampWord)iz) | (~mask & (StampWord)was));
      stampInk[j/8][x/2]=(mask & ink) | (~mask & stampInk[j/8][x/2]);
    }
  }
}
static void facet(Vertex a, Vertex b, Vertex c, D color,const Slice *slice) {
  float dx = b.x-a.x, dy = b.y-a.y, ex = c.x-a.x, ey = c.y-a.y;
  float area = dx*ey - dy*ex;
  if (area <= .001f)
    return;
  // Projected vertices are finite. Truncating a negative edge can only
  // add a test at the left/top border, which still checks coverage.
  int x0 = max(0,min((int)a.x,min((int)b.x,(int)c.x)));
  int x1 = min(SW-1,max((int)a.x,max((int)b.x,(int)c.x)));
  int y0 = max(0,min((int)a.y,min((int)b.y,(int)c.y)));
  int y1 = min(SH-1,max((int)a.y,max((int)b.y,(int)c.y)));
  int stride=actorStep;
  if (slice) {
    y0=max(y0,slice->first);
    y1=min(y1,slice->end-1);
    stride=slice->step;
  }
  if (x0>x1 || y0>y1) return;
  float du=(b.iz-a.iz)/area,dw=(c.iz-a.iz)/area;
  if (slice && slice->stamp) {
    ghost_face(a,dx,dy,ex,ey,area,du,dw,x0,y0,x1,y1,color);
    return;
  }
  if (handStep || stride) {
    int step=handStep ? handStep : stride;
    if (step==2) { x0&=~1; y0&=~1; }
    float half=step*.5f;
    for(int y=y0;y<=y1;y+=step) {
      float u=(x0+half-a.x)*ey-(y+half-a.y)*ex;
      float w=(y+half-a.y)*dx-(x0+half-a.x)*dy;
      for (int x=x0;x<=x1;x+=step,u+=ey*step,w-=dy*step) {
        if (u<0 || w<0 || u+w>area) continue;
        float iz=a.iz+du*u+dw*w;
        if (stride) {
          if (iz*depth[y][x]<=1) continue;
          float t=1/iz;
          depth[y][x]=depth[y+1][x]=depth[y][x+1]=depth[y+1][x+1]=t;
          pixels[y][x]=pixels[y+1][x]=pixels[y][x+1]=pixels[y+1][x+1]=color;
          if (finder) {
            U (*f)[SW]=finder->image;
            f[y][x]=f[y+1][x]=f[y][x+1]=f[y+1][x+1]=finder->ink;
          }
          continue;
        }
        if (depth[y][x]<=-iz) continue;
        depth[y][x]=-iz;
        pixels[y][x]=color;
        if (step==2) pixels[y][x+1]=pixels[y+1][x]=pixels[y+1][x+1]=color;
      }
    }
    return;
  }
  for (int y=y0; y<=y1; y++) {
    float u = (x0+.5f-a.x)*ey - (y+.5f-a.y)*ex;
    float w = (y+.5f-a.y)*dx - (x0+.5f-a.x)*dy;
    for (int x=x0; x<=x1; x++, u+=ey, w-=dy) {
      if (u<0 || w<0 || u+w>area)
        continue;
      float iz = a.iz + du*u + dw*w;
      if (iz * depth[y][x] > 1) {
        depth[y][x] = 1/iz;
        pixels[y][x] = color;
        if (finder) finder->image[y][x]=finder->ink;
      }
    }
  }
}
static void cube(Lens l, Joint j, float x,float y,float z,
                 float width,float height,float length,D color) {
  Vertex corner[8];
  for (int i=0;i<8;i++) {
    V q = local_point(j,x+((i&1)-.5f)*width,y+(((i>>1)&1)-.5f)*height,
                        z+(((i>>2)&1)-.5f)*length);
    V d = add(q,mul(l.eye,-1));
    float t = dot(l.forward,d);
    if (t < .045f)
      return;
    float iz=1/t,scale=focal*iz;
    corner[i] = (Vertex){160+scale*dot(l.right,d),120-scale*dot(l.up,d),iz};
  }
  static const U sides[6][4] = {{0,2,3,1},{4,5,7,6},{0,4,6,2},
                                {1,3,7,5},{2,6,7,3},{0,1,5,4}};
  static const int light[] = {225,242,164,190,292,130};
  for (int i=0;i<6;i++) {
    const U *q = sides[i];
    // Cull the whole back face before shading either triangle.
    Vertex a=corner[q[0]],b=corner[q[1]],c=corner[q[2]];
    if ((b.x-a.x)*(c.y-a.y)<=(b.y-a.y)*(c.x-a.x)) continue;
    D col = lit(color,light[i]);
    facet(corner[q[0]],corner[q[1]],corner[q[2]],col,l.slice);
    facet(corner[q[0]],corner[q[2]],corner[q[3]],col,l.slice);
  }
}
// Rotate a joint in the local right/up plane about its existing pivot.
static Joint bank(Joint j,float a) {
  V right=j.right;
  j.right=add(mul(right,cosf(a)),mul(j.up,sinf(a)));
  j.up=add(mul(j.up,cosf(a)),mul(right,-sinf(a)));
  return j;
}
// Cinder is a travelling light, never another collision body or an attack
// target. Leave the shoulder empty in a narrow tunnel or beside a wall.
#include "edges.h"
#include "rod.h"
#include "focusmodel.h"
#include "braceart.h"
#include "keepermodel.h"
static void cinder(Lens l,V from,V pos,float yaw,int id,bool portrait) {
  if (!portrait && (terrain_overlap(pos,(Body){.17f,-.13f,.17f}) ||
      get(pos)==SEA || trace(from,add(pos,mul(from,-1)),1,BODY_RAY).k>=0)) return;
  float phase=.56f*s.tick+id;
  Joint root=bank(upright(pos,yaw+.29f*sinf(.16f*phase)),.11f*sinf(.3f*phase));
  cube(l,root,0,0,0,.074f,.082f,.09f,INK);
  cube(l,root,0,-.049f,-.032f,.052f,.060f,.056f,0xff9c24);
  cube(l,root,0,-.055f,-.055f,.036f,.039f,.025f,0xfffdb4);
  for(int side=-1;side<=1;side+=2) {
    cube(l,root,.019f*side,.007f,.045f,.014f,.023f,.012f,WHITE);
    Joint wing=bank(pivot(root,.024f*side,.01f,0,0),side*(.30f+.7f*sinf(phase)));
    cube(l,wing,.066f*side,.021f,0,.12f,.072f,.028f,0xff9021);
    cube(l,wing,.098f*side,.044f,0,.068f,.072f,.032f,GOLD);
    cube(l,wing,.124f*side,.075f,0,.03f,.037f,.037f,0xfff9c5);
    cube(l,wing,.056f*side,-.033f,0,.063f,.045f,.026f,0xf56146);
  }
}
static void cinder_view(Player *cam) {
  if (parcel_count()!=4 || swing>.01f || self()->hurt || get(eyes(cam))==SEA) return;
  Lens l=lens(cam);
  float t=.075f*s.tick;
  V offset=add(mul(l.right,-.78f+.049f*cosf(.61f*t)),mul(l.up,-.24f+.063f*sinf(t)));
  V pos=add(l.eye,add(offset,mul(l.forward,1.34f)));
  cinder(l,l.eye,pos,cam->yaw+PI-.58f,me,false);
}
static void sky_sail(Lens l, Joint root,float spread,D cloth,bool prism,float glide,float thrust) {
  // Sweep four fabric panels behind each spar. Pitch the spars relative
  // to the pilot so the canopy stays visible as the pilot leans forward.
  for (int side=-1;side<=1;side+=2) {
    float flap=sinf(s.tick*.165f);
    float angle=(1-spread)*1.42f+spread*(.17f+.076f*flap-.085f*thrust);
    Joint spar=bank(pivot(root,side*.16f,1.21f,-.26f,.28f+glide),side*angle);
    float span=1.12f+.36f*spread;
    cube(l,spar,side*span*.5f,0,0,span,.069f,.085f,0x673843);
    for(int i=0;i<4;i++) {
      float width=(.92f-i*.148f)*(.73f+.27f*spread);
      float x=side*span*(.125f+.25f*i);
      float ripple=.064f*sinf(s.tick*.22f-i*.7f);
      Joint panel=pivot(spar,x,0,0,ripple);
      D fabric=prism ? ((D[]){0xef7b90,0xffda64,0x71e7cd,0x959eff})[i] :
                       i==1 ? WHITE : i==3 ? lit(cloth,195) : cloth;
      cube(l,panel,0,-.032f,-width*.5f,span*.254f,.054f,width,fabric);
      cube(l,panel,0,-.032f,-width,span*.254f,.058f,.07f,GOLD);
    }
    cube(l,spar,side*span,0,0,.1f,.1f,.13f,prism ? WHITE : TEAL);
  }
}
static void sunskiff(Lens l,Joint hull,D coat,bool boost) {
  // Cut-back bow, copper skids and a sunstone power band.
  cube(l,hull,0,-.066f,0,.79f,.19f,.86f,0x69352b);
  cube(l,hull,0,.023f,0,.76f,.084f,.83f,0xda9248);
  cube(l,hull,0,.02f,.435f,.59f,.18f,.095f,coat);
  cube(l,hull,0,.132f,.429f,.21f,.064f,.117f,boost ? WHITE : GOLD);
  for(int side=-1;side<=1;side+=2) {
    cube(l,hull,.407f*side,0,0,.115f,.24f,.83f,coat);
    cube(l,hull,.407f*side,.12f,0,.118f,.037f,.76f,0xffba4d);
    cube(l,hull,.275f*side,.01f,-.415f,.22f,.16f,.124f,0x2e364b);
    cube(l,hull,.275f*side,.03f,-.482f,.148f,.12f,.027f,boost ? GOLD : TEAL);
  }
}
#include "carriage.h"
// The brass beacon follows the head. A fitted headlamp remains visible
// beneath it. The narrow mantles move with the shoulders and elbows.
#include "lodgemodel.h"
#include "runmodel.h"
#include "shellgear.h"
static void lamplighter(Lens l,Joint head,Joint root,D coat,bool close) {
  D jade=0x27b29e,brass=0xdf852f,gleam=lit(TEAL,251+fl(37*sinf(s.tick*.16f)));
  cube(l,head,0,.205f,0,.664f,.151f,.64f,coat);
  cube(l,head,0,.274f,0,.67f,.043f,.65f,brass);
  cube(l,head,0,.303f,0,.572f,.06f,.53f,jade);
  Joint crest=bank(pivot(head,0,.302f,.338f,0),PI*.25f);
  cube(l,crest,0,0,0,.184f,.184f,.055f,GOLD);
  cube(l,crest,0,0,.035f,.111f,.111f,.033f,gleam);
  for(int side=-1;side<=1;side+=2) {
    Joint wing=bank(pivot(head,.196f*side,.301f,.329f,0),side*.36f);
    cube(l,wing,0,0,0,.204f,.043f,.039f,GOLD);
    Joint lapel=bank(pivot(root,.112f*side,1.032f,.206f,0),side*.629f);
    cube(l,lapel,0,0,0,.121f,.434f,.062f,jade);
    cube(l,lapel,side*.065f,0,.006f,.031f,.438f,.064f,GOLD);
    if(!close) continue;
    cube(l,wing,.049f*side,.058f,0,.111f,.064f,.027f,TEAL);
    cube(l,head,.332f*side,.065f,.146f,.042f,.252f,.127f,brass);
    cube(l,head,.334f*side,.059f,.164f,.058f,.147f,.116f,gleam);
    cube(l,root,.186f*side,.77f,.203f,.108f,.114f,.086f,brass);
  }
  Joint clasp=bank(pivot(root,0,.909f,.245f,0),PI*.25f);
  cube(l,clasp,0,0,0,.147f,.147f,.048f,GOLD);
  cube(l,clasp,0,0,.029f,.086f,.086f,.028f,gleam);
  if(close) cube(l,crest,0,0,.055f,.044f,.044f,.024f,WHITE);
}
// A double-breasted apron and a pleated toque. The berry pin sits
// above the lamp, leaving both its lens and the player's face visible.
static void pastry_chef(Lens l,Joint head,Joint root,int id,D coat,bool close) {
  D trim=0xece8cd;
  cube(l,head,0,.226f,0,.643f,.145f,.61f,trim);
  cube(l,head,0,.165f,0,.654f,.065f,.618f,coat);
  for(int side=-1;side<=1;side++) {
    Joint puff=bank(pivot(head,side*.227f,.313f,0,0),side*-.17f);
    cube(l,puff,0,0,0,.264f,side ? .146f : .214f,.654f,side ? trim : WHITE);
    if (close) cube(l,puff,0,side ? .072f : .1f,0,.174f,.043f,.499f,WHITE);
  }
  cube(l,root,0,.908f,.209f,.405f,.447f,.052f,trim);
  cube(l,root,0,.745f,.232f,.487f,.182f,.053f,WHITE);
  cube(l,root,0,.688f,.266f,.482f,.039f,.023f,coat);
  if (!close) return;
  for(int side=-1;side<=1;side+=2) {
    cube(l,root,side*.167f,1.157f,.219f,.067f,.167f,.044f,WHITE);
    for(int j=0;j<2;j++) cube(l,root,.101f*side,.918f+j*.113f,.25f,.045f,.044f,.026f,0x57233e);
    cube(l,root,side*.22f,.83f,-.18f,.081f,.063f,.099f,trim);
    for(int j=0;j<2;j++) cube(l,head,side*(.12f+j*.094f),.303f,-.327f,.037f,.108f,.011f,0xc6c6bf);
  }
  for(int j=0;j<5;j++) cube(l,root,(j-2)*.089f,.737f,.266f,.066f,.042f,.021f,j%2 ? 0xffbf5f : 0xeba775);
  Joint pin=pivot(head,(s.fitted[id]&HEADLAMP) ? .215f : 0,.306f,.346f,0);
  cube(l,pin,0,0,0,.112f,.096f,.044f,0xd62350);
  cube(l,pin,.037f,.024f,.024f,.033f,.028f,.011f,PINK);
  cube(l,bank(pin,.35f),-.051f,.063f,0,.103f,.045f,.039f,0x69b33c);
  // One gold stitch per recipe mastered by anyone in the crew.
  for(int j=0;j<DISHES;j++) for(int i=0;i<N;i++) if (s.cook[i].best[j]==FLIPS+1) {
    cube(l,head,(j-1.5f)*.103f,.169f,-.321f,.061f,.063f,.025f,GOLD);
    break;
  }
}

// Ease shoulders back a little when the other hat is at arm's
// length. Feet, aim and both collision bodies keep their true positions.
static float personal_space(Joint root,V other) {
  V d=add(other,mul(root.pos,-1));
  if (fabsf(d.y)>.5f) return 0;
  float r2=dot(d,d);
  if (r2>=1.15f || r2<.01f) return 0;
  float r=sqrtf(r2);
  float facing=limit(1.8f*dot(d,root.forward)/r,0,1);
  return facing*smooth(limit((1.07f-r)*2.28f,0,1));
}
static Joint step_back(Joint j,float amount) {
  if (!amount || solid(get(local_point(j,0,1.5f,-.56f)))) return j;
  j=pivot(j,0,.42f,0,.155f*amount);
  j.pos=local_point(j,0,-.42f,0);
  return j;
}
static void explorer_model(Player *cam,Player *p,int id,int sample,const Slice *rows) {
  Lens l = lens(cam);
  l.slice=rows;
  bool portrait=sample>=0;
  bool mine=id==me && !portrait;
  Motion m=portrait ? (Motion){0} : pose_at(id);
  bool tram=!portrait && riding(id);
  bool moving=tram && m.aboard && m.valid && m.tick==s.tick;
  V feet=moving && !mine ? m.pos : p->pos;
  V offset=add(feet,mul(l.eye,-1));
  float z=dot(l.forward,offset);
  if (z < .35f || z > farclip || fabsf(dot(l.right,offset)) > view_span(z)+1)
    return;
  float stride=sinf(m.phase)*m.forward;
  float action=mine ? swing : m.arm;
  Impact impact=portrait ? (Impact){0} : s.impact[id];
  if (!mine && impact.target && s.tick-impact.hitTick<9)
    action=1-(s.tick-impact.hitTick)/9.f;
  bool boating=!portrait && s.far.sailing[id];
  bool wet=!portrait && !boating && get(p->pos)==SEA;
  bool diving=wet && get(eyes(p))==SEA;
  float stroke=(s.tick+poseFraction-1)*.21f;
  float wave=wet ? wave_stroke(id) : 0;
  float kick=wet ? sinf(stroke+wave*1.6f) : 0;
  float crouch=m.landing;
  float bob=.009f*sinf((s.tick+poseFraction-1)*.075f+id)+.045f*m.speed*cosf(m.phase*2)
           - action*.045f-crouch*.08f;
  int outfit=portrait ? sample : s.outfit[id];
  D coat=jacket(outfit,id),scarfColor=outfits[outfit].scarf;
  float twist=action*.24f+(mine ? -.14f*windup : 0);
  Joint root = upright(add(p->pos,v(0,bob,0)),p->yaw+twist);
  if (!portrait && !tram && !boating && !diving && !m.wing) {
    float lean=0;
    for (int i=6;i<=10;i++)
      if (s.crit[i].kind>=TRADER && s.crit[i].hp>0)
        lean=fmaxf(lean,personal_space(root,s.crit[i].pos));
    root=step_back(root,lean*(1-action));
  }
  RailPose ride={0};
  if(tram) {
    ride=moving ? m.chassis : chassis_pose(s.railway.cart+id);
    float speed=ride.throttle;
    float bounce=.017f*speed*sinf(.83f*(s.tick%4096+poseFraction));
    Joint chassis=upright(feet,ride.yaw);
    rail_wagon(l,chassis,id,z,coat,ride.spin);
    root=pivot(chassis,0,-.081f+bounce,-.083f,-.09f*speed);
    root=bank(root,.076f*ride.roll+.036f*speed*sinf(.295f*(s.tick%4096+poseFraction)));
  }
  if (boating) {
    Joint hull=upright(add(p->pos,v(0,.026f*sinf(s.tick*.23f),0)),p->yaw);
    hull=bank(hull,.044f*sinf(s.tick*.15f));
    sunskiff(l,hull,coat,s.far.boosts[id]>DASH_RECHARGE-DASH_LEN);
    root.pos=local_point(hull,0,.112f,0);
    root=pivot(root,0,0,0,-.10f);
  }
  if (impact.cause && s.tick-impact.hurtTick<8)
    root=bank(root,.12f*(1-(s.tick-impact.hurtTick)/8.f));
  if (m.wing>0 && !wet) {
    float glide=p->fly ? .39f : .71f;
    if (mine) glide+=pilotBoost*.37f-pilotPitch;
    root=pivot(root,0,.87f,0,-m.wing*glide);
    if (mine) root=bank(root,pilotBank);
    root.pos=local_point(root,0,-.87f,0);
    sky_sail(l,root,m.wing,coat,mine && prismSail,m.wing*glide,mine ? pilotBoost : 0);
  }
  if (diving) {
    // Rotate about the waist so the shoulders and kicking legs stay connected.
    root=pivot(root,0,.78f,0,-.93f+.08f*kick-.31f*wave);
    root.pos=local_point(root,0,-.78f,0);
  }
  if (!diving && parcel_count()==4 && z<12) {
    V companion=local_point(root,-.59f,1.61f+.076f*sinf(.075f*s.tick+id),.04f);
    cinder(l,eyes(p),companion,p->yaw+.34f,id,portrait);
  }
  for (int side=-1;side<=1;side+=2) {
    float phase = stride * side;
    float raise=fmaxf(0,side*cosf(m.phase))*m.speed;
    float bend=boating ? .44f : wet ? .38f+.23f*side*cosf(stroke) : p->ground ? .12f+.71f*raise+.7f*crouch :
               m.wing>.1f ? .38f : .62f+side*.22f;
    float thigh=boating ? .15f*side : wet ? .28f+side*.45f*kick : p->ground ? phase*.66f :
                m.wing>.1f ? -.24f+.10f*side*sinf(s.tick*.17f) : side*.43f;
    if(tram) { bend=1.29f;thigh=.645f; }
    Joint leg=pivot(root,side*.132f,.64f,0,thigh+bend*.5f);
    if (!wet) leg=bank(leg,side*(.06f+m.wing*.13f+sinf(m.phase)*m.side*.45f));
    Joint shin=pivot(leg,0,-.26f,0,-bend);
    cube(l,leg,0,-.13f,0,.217f,.29f,.24f,0x454466);
    cube(l,shin,0,-.115f,0,.21f,.25f,.225f,0x353453);
    cube(l,shin,0,-.27f,.04f,.235f,.22f,.315f,p->inv[BOOTS] ? 0xbd6238 : 0x502e32);
    if (wet && (s.fitted[id]&FINS))
      cube(l,shin,0,-.32f,.255f,.26f,.06f,.42f,TEAL);
    cube(l,shin,0,-.17f,.04f,.24f,.05f,.32f,relic_on(id,FROST) ? keepers[FROST].glow : 0xd38849);
    float reach=side>0 ? .15f+action*(1.36f+p->pitch*.45f) : action*.42f;
    if (side>0 && mine) reach-=windup*.34f;
    if (mine) {
      reach+=side>0 ? .22f*followThrough : .49f*windup;
      if (mining) reach+=side*strokeSide*.16f*action;
    }
    float elbow=.22f+(side>0 ? .38f*(1-action) : .05f);
    if (mine && racing) {
      elbow=.29f;
      reach=.46f+.36f*pilotBoost+side*.29f*pilotBank;
    }
    if (wet && !action) {
      reach=diving ? 1.73f+side*1.19f*kick : .85f-side*.85f*kick;
      reach+=((diving ? 2.71f : 1.47f)-reach)*wave;
      elbow=.08f*wave+(1-wave)*(.43f+.32f*side*cosf(stroke));
      phase=0;
    }
    if (mine && !wet && side>0 && !mining) {
      reach+=offering*.64f*(1-action);
      elbow+=offering*.21f*(1-action);
    }
    bool angling=side>0 && !portrait && s.anglers[id].timer && !(mine ? mining : p->mine);
    if (angling) {
      reach=.98f+.35f*action;
      elbow=.58f+.047f*sinf(stroke*2);
      phase=0;
    }
    if(tram) {
      float push=side<0 ? ride.brake : ride.throttle;
      phase=0;reach=.46f+.17f*push;elbow=1.35f-.21f*push;
    }
    Sunbrace b=s.brace[id];
    float lift=side<0 && b.worn && !tram && !wet && !portrait ? unfolding(b) : 0;
    if(lift>0) {
      phase*=1-lift;
      reach+=(.99f-reach)*lift;
      elbow+=(1.14f-elbow)*lift;
    }
    Joint upper=pivot(root,side*(tram ? .272f : .37f),1.18f,0,reach-phase*.57f);
    if (!wet) upper=bank(upper,side*(.065f+.38f*crouch+.78f*m.wing*(1-action))
                        -side*sinf(m.phase)*m.side*.21f);
    Joint arm=pivot(upper,0,-.265f,0,elbow);
    arm.pos=local_point(arm,0,.265f,0);
    cube(l,upper,0,-.133f,0,.19f,.29f,.24f,coat);
    cube(l,arm,0,-.33f,0,.186f,.18f,.225f,outfit==PASTRY_CHEF ? WHITE : coat);
    cube(l,arm,0,-.37f,0,.2f,.09f,.25f,relic_on(id,ECHO) ? keepers[ECHO].trim : GOLD);
    cube(l,arm,0,-.5f,0,.185f,.18f,.21f,0x994a38);
    if(outfit==LAMPLIGHTER && z<9) {
      cube(l,arm,0,-.291f,0,.199f,.056f,.244f,TEAL);
      cube(l,arm,0,-.369f,.131f,.089f,.075f,.021f,TEAL);
    }
    int item = p->belt[p->slot];
    if (tram || (mine && racing)) continue;
    Charm *charm=s.journey.charm+id;
    if(side<0 && b.worn && !angling && !wet && z<12) {
      if(lift>0) {
        Joint mirror=pivot(arm,0,-.51f,.0f,-2.13f);
        mirror.pos=add(mirror.pos,mul(mirror.forward,.167f));
        sun_dial(l,bank(mirror,.61f*(1-lift)),b,.6f*lift,1,z<6);
        continue;
      }
      cube(l,arm,0,-.36f,.118f,.188f,.109f,.048f,0x124861);
      cube(l,arm,0,-.36f,.148f,.09f,.081f,.032f,b.cool ? GOLD : TEAL);
    }
    if (side<0 && charm->equipped) {
      float active=charm->flash/12.f;
      Joint hold=pivot(arm,0,-.56f,.21f,-.58f+active*.55f);
      focus_model(l,hold,charm->equipped,.93f,s.tick*.18f,active);
      continue;
    }
    if (angling) {
      Joint rod=upright(local_point(arm,0,-.5f,.03f),p->yaw+.16f);
      V tip=fish_rod(l,rod,id,2.43f,p->pitch*.42f+.26f*action);
      fishing_line(l,tip,id);
    } else if (side>0 && (mine ? mining : p->mine)) {
      if (p->inv[PICK] && !(mine && punch)) {
        cube(l,arm,0,-.67f,.05f,.19f,.34f,.2f,0x39445c);
        cube(l,arm,0,-.87f,.05f,.135f,.12f,.135f,TEAL);
        for(int tooth=-1;tooth<=1;tooth+=2)
          cube(l,arm,tooth*.038f*cosf(s.tick),-.96f,.05f+tooth*.038f*sinf(s.tick),.04f,.1f,.04f,WHITE);
      }
    } else if (side>0 && item==BUSH && p->inv[item]) {
      for (int j=-1;j<=1;j++)
        cube(l,arm,j*.079f,-.57f,.15f+(j ? 0 : .066f),.11f,.115f,.108f,j ? tint[BUSH] : 0xff5a43);
      cube(l,arm,.045f,-.56f,.29f,.15f,.052f,.058f,0x85bc42);
    } else if (side>0 && p->inv[item])
      cube(l,arm,0,-.56f,.17f,.24f,.24f,.24f,tint[item]);
  }
  if (p->inv[COAT] && outfit!=SHELLBACK) {
    Joint hem=pivot(root,0,1.15f,-.18f,-.26f-.15f*m.speed-.06f*sinf(s.tick*.19f));
    cube(l,hem,0,-.37f,0,.61f,.78f,.07f,0x7359ad);
    cube(l,hem,0,-.72f,0,.62f,.06f,.08f,GOLD);
  }
  cube(l,root,0,.95f,0,.55f,.62f,.34f,coat);
  cube(l,root,0,.73f,0,.57f,.11f,.36f,0x573137);
  if(outfit==SHELLBACK) shell_pack(l,root,z<10);
  else {
    cube(l,root,0,1,-.22f,.43f,.48f,.2f,0x854434);
    cube(l,root,0,1.13f,-.26f,.46f,.17f,.18f,0xd08143);
    cube(l,root,0,1.05f,-.36f,.095f,.12f,.025f,GOLD);
  }
  if (s.won && z<10 && stamp_count()==TRIP_COUNT) {
    // Eight-point sun clasp, above the rolled blanket.
    cube(l,root,0,1.056f,-.386f,.15f,.15f,.034f,0x173152);
    cube(l,root,0,1.056f,-.411f,.196f,.056f,.024f,GOLD);
    cube(l,root,0,1.056f,-.412f,.056f,.196f,.024f,GOLD);
    cube(l,root,0,1.056f,-.418f,.102f,.102f,.028f,0xffb444);
    cube(l,root,0,1.056f,-.44f,.059f,.059f,.023f,WHITE);
  }
  // Bedroll, brass clasps and a scarf that trails behind the shoulders.
  cube(l,root,0,1.27f,0,.63f,.135f,.49f,scarfColor);
  if (z<10 && outfit!=SHELLBACK) {
    cube(l,root,0,.86f,-.345f,.47f,.16f,.14f,0x268078);
    for(int side=-1;side<=1;side+=2) {
      cube(l,root,side*.155f,.86f,-.345f,.039f,.174f,.154f,0x482532);
      cube(l,root,side*.155f,1.075f,-.354f,.043f,.065f,.022f,GOLD);
      cube(l,root,side*.19f,1,.18f,.071f,.46f,.045f,0x543237);
    }
    Joint scarf=pivot(root,-.218f,1.28f,-.24f,-.55f-.35f*m.speed-.61f*ride.throttle-.20f*sinf((s.tick%8192+poseFraction-1)*.14f));
    cube(l,scarf,0,-.139f,0,.148f,.293f,.047f,lit(scarfColor,193));
    Joint end=pivot(scarf,0,-.28f,0,-.35f+.27f*cosf(s.tick*.2f));
    cube(l,end,0,-.09f,0,.139f,.19f,.04f,scarfColor);
    cube(l,end,0,-.148f,0,.146f,.035f,.045f,GOLD);
  }
  Joint head=pivot(root,0,1.52f,0,0);
  if (tram) {
    float glance=limit(remainderf(p->yaw-ride.yaw,2*PI),-.94f,.94f);
    V axis=head.right;
    head.right=add(mul(axis,cosf(glance)),mul(head.forward,-sinf(glance)));
    head.forward=add(mul(head.forward,cosf(glance)),mul(axis,sinf(glance)));
  }
  head=pivot(head,0,0,0,p->pitch*.55f+(diving ? .86f+.29f*wave : 0));
  cube(l,head,0,0,0,.55f,.46f,.5f,0x292941);
  cube(l,head,0,-.025f,.205f,.46f,.31f,.12f,0xf1b577);
  for (int i=-1;i<=1;i+=2) {
    cube(l,head,.105f*i,0,.27f,.052f,.09f,.025f,INK);
    if (z<7) {
      cube(l,head,.098f*i,.019f,.284f,.017f,.024f,.006f,WHITE);
      cube(l,head,.153f*i,-.071f,.267f,.074f,.028f,.012f,0xe7885c);
      cube(l,head,.203f*i,.065f,.267f,.056f,.113f,.045f,0x482d3c);
    }
  }
  if (z<7) {
    cube(l,head,0,-.109f,.27f,.091f,.019f,.014f,0x7a3935);
    cube(l,root,0,.724f,.187f,.108f,.083f,.026f,GOLD);
    cube(l,root,0,.724f,.201f,.053f,.042f,.015f,0x3a3044);
    cube(l,root,.165f,.942f,.208f,.119f,.151f,.054f,0xb06a40);
    cube(l,root,.165f,.963f,.24f,.04f,.042f,.019f,GOLD);
  }
  if (relic_on(id,PEARL)) {
    cube(l,head,0,-.098f,.282f,.216f,.115f,.094f,keepers[PEARL].coat);
    for(int side=-1;side<=1;side+=2)
      cube(l,head,.103f*side,-.101f,.334f,.059f,.081f,.037f,keepers[PEARL].trim);
  }
  if (relic_on(id,WEIR)) {
    cube(l,root,0,.724f,.194f,.16f,.141f,.051f,keepers[WEIR].coat);
    cube(l,root,0,.724f,.226f,.092f,.094f,.019f,s.hunt.relic[id].briar ? DIM : keepers[WEIR].glow);
  }
  cube(l,head,0,.167f,0,.62f,.178f,.59f,coat);
  cube(l,head,0,.104f,.06f,.67f,.06f,.65f,GOLD);
  cube(l,head,0,.265f,0,.43f,.055f,.42f,lit(coat,216));
  cube(l,head,0,.015f,-.255f,.54f,.125f,.05f,0x482d3c);
  cube(l,head,0,.125f,-.314f,.153f,.129f,.044f,0xb57334);
  cube(l,head,0,.125f,-.344f,.087f,.079f,.028f,TEAL);
  if (s.fitted[id]&HEADLAMP) {
    cube(l,head,0,.17f,.31f,.19f,.15f,.09f,INK);
    cube(l,head,0,.17f,.37f,.13f,.11f,.045f,WHITE);
  }
  if(outfit==SHELLBACK) diving_mask(l,head,root,z<9);
  else if(outfit==SKYRUNNER) skyrunner(l,head,root,z<9,m);
  else if(outfit==INNKEEPER) lodge_coat(l,head,root,z<9);
  else if(outfit==DAYBREAK) daybreak_coat(l,head,root,z<9);
  else if(outfit==LAMPLIGHTER) lamplighter(l,head,root,coat,z<9);
  else if (outfit==PASTRY_CHEF) pastry_chef(l,head,root,id,coat,z<9);
  else if (outfit==CONDUCTOR) conductor(l,head,root,id,coat);
  else if (outfit==MARINER) {
    // A white sailor's crown, a double stripe and a compass brooch.
    cube(l,head,0,.231f,0,.658f,.111f,.614f,WHITE);
    cube(l,head,0,.181f,0,.666f,.041f,.622f,0x168e94);
    cube(l,head,0,.137f,.264f,.555f,.04f,.307f,INK);
    if (!(s.fitted[id]&HEADLAMP)) {
      cube(l,head,0,.224f,.311f,.141f,.115f,.022f,coat);
      cube(l,bank(pivot(head,0,.224f,.33f,0),PI/4),0,0,0,.064f,.064f,.02f,GOLD);
    }
    for (int side=-1;side<=1;side+=2) {
      Joint lapel=bank(pivot(root,.137f*side,1.105f,.181f,0),side*.83f);
      cube(l,lapel,0,0,0,.328f,.054f,.046f,WHITE);
      cube(l,root,.065f*side,.924f,.188f,.033f,.04f,.042f,GOLD);
    }
    if (tide_count(&s)==LOCAL_FISH+SHORES) {
      // The complete outer chart adds a rising brass sun and a pair of wings.
      cube(l,head,0,.323f,0,.167f,.079f,.132f,GOLD);
      for(int d=-1;d<=1;d+=2) {
        Joint ray=bank(pivot(head,.162f*d,.3f,0,0),.45f*d);
        cube(l,ray,0,0,0,.18f,.051f,.092f,GOLD);
        cube(l,ray,.087f*d,.015f,0,.079f,.036f,.072f,TEAL);
      }
    }
  } else if (outfit>=4) for (int side=-1;side<=1;side+=2) {
    if (outfit==4) {
      Joint plume=bank(head,.45f*side);
      cube(l,plume,.16f*side,.32f,0,.09f,.22f,.12f,WHITE);
      cube(l,plume,.16f*side,.44f,0,.06f,.08f,.09f,TEAL);
    } else if (outfit==5) {
      cube(l,head,.28f*side,.03f,0,.13f,.29f,.24f,INK);
      cube(l,head,.353f*side,.03f,0,.04f,.17f,.16f,scarfColor);
    } else if (outfit==6) {
      for (int j=0;j<3;j++)
        cube(l,head,.32f*side,.155f-j*.06f,-.09f+j*.086f,.07f,.087f,.087f,j==1 ? TEAL : WHITE);
    } else {
      Joint leaf=bank(head,.27f*side);
      cube(l,leaf,.11f*side,.32f,.02f,.14f,.15f,.21f,0x84ce52);
      cube(l,leaf,.11f*side,.41f,0,.063f,.077f,.12f,0xbee879);
    }
  }
}
static void explorer(Player *cam,Player *p,int id);
static void paper_lamp(Lens l,V q,D paper,float phase) {
  Joint lamp=upright(q,.45f*sinf(phase));
  cube(l,lamp,0,0,0,.40f,.52f,.40f,paper);
  cube(l,lamp,0,0,0,.42f,.24f,.42f,0xffeea3);
  for (int j=-1;j<=1;j+=2)
    cube(l,lamp,0,.29f*j,0,.46f,.075f,.46f,0x772f45);
  Joint tail=pivot(lamp,0,-.32f,0,.32f*sinf(phase*1.4f));
  cube(l,tail,0,-.12f,0,.065f,.25f,.065f,GOLD);
  cube(l,tail,0,-.26f,0,.12f,.09f,.12f,paper);
}
static void fair_lanterns(Player *cam) {
  Lens l=lens(cam);
  for (int town=0;town<2;town++) {
    if (!night_market(town)) continue;
    for (int i=0;i<9;i++) {
      V q=fair_light(town,i);
      V d=add(q,mul(l.eye,-1));
      float z=dot(l.forward,d);
      if (z<.9f || z>farclip || fabsf(dot(l.right,d))>view_span(z)+1 || !clear_light(q)) continue;
      D paper=(D[]){0xff644a,0x47dbce,0xffb937,0xef6ea1}[(i+town)%4];
      paper_lamp(l,q,paper,(s.tick%1080+poseFraction-1)*(2*PI/135)+i);
    }
  }
}
#include "neighbors.h"
static void resident_model(Player *cam,Mob m,int id,D beat,bool portrait,const Slice *rows) {
  Lens l=lens(cam);
  l.slice=rows;
  bool worker=id>=6 && id<10 && neighbor_on(&s,id-6);
  float step=!portrait && worker ? worker_pose(&m,id) : 0;
  float t=beat%30240+(portrait ? 0 : poseFraction-1);
  bool close=portrait || dist(m.pos,l.eye)<8.75f;
  if (!portrait && !hd && !l.slice && dist(m.pos,l.eye)<3.7f) {
    static const Slice nearbyResident={0,SH,2,false};
    l.slice=&nearbyResident;
  }
  Joint root=upright(m.pos,m.a);
  if (!portrait) {
    float lean=0;
    for (int i=0;i<N;i++) if (present_player(i))
      lean=fmaxf(lean,personal_space(root,s.p[i].pos));
    root=step_back(root,lean);
  }
  bool pip=m.kind==TRADER, farmer=m.kind==FARMER, baker=m.kind==BAKER;
  bool ivy=farmer && id>=8,kio=baker && id>=8;
  D cloth=ivy ? 0x497483 : kio ? 0xb34935 : farmer ? 0x238e61 : baker ? 0x6550a4 : 0xa84643;
  D apron=ivy ? 0xb8d868 : kio ? 0x233d58 : baker ? WHITE : 0xb96a37;
  D skin=ivy ? 0x81422e : kio ? 0xe9a765 : farmer ? 0xb9744a : 0xab5b3b;
  bool fair=(farmer || baker) && night_market(id>=8);
  bool musicGuest=!portrait && !m.wait && (pip || market_hours() || fair || sun()<.36f) &&
                  (!worker || !workerGaits[id-6].valid || workerGaits[id-6].to.pace<.1f) &&
                  hears_box(m.pos,1.08f);
  bool dancing=musicGuest || (!portrait && fair && !m.wait && fabsf(m.pos.z-64.5f)<.01f);
  float sway=musicGuest ? (id%2 ? -1 : 1)*houseBeat.sway : dancing ? sinf(t*(2*PI/36)+id*PI) : 0;
  float spring=musicGuest ? houseBeat.pulse : dancing ? .5f-.5f*cosf(t*(2*PI/18)) : 0;
  bool friend=worker && shared(id-6);
  bool thanks=friend && m.wait>45;
  float nod=thanks ? (portrait ? .45f+.4f*sinf(t*(2*PI/42)) : sinf((65-m.wait)*PI/20)) : 0;
  root.pos=add(root.pos,mul(root.right,.079f*sway));
  root.pos.y+=.059f*spring+.12f*step*step;
  float breath=.014f*sinf(t*(2*PI/56)+m.pos.x);
  Joint hips=root;
  root.pos.y+=breath;
  bool onDuty=!portrait && (farmer || baker) && !m.wait && !market_hours() &&
              !showers() && sun()>=.36f && fabsf(m.a+PI*.5f)<.001f &&
              fabsf(m.pos.z-(farmer ? 65.5f+(beat/180)%6 : 66.5f))<.01f &&
              fabsf(m.pos.x-(fl(m.pos.x)+.5f))<.01f;
  int work=onDuty ? at(fl(m.pos.x)-1,18,fl(m.pos.z)) : AIR;
  bool can=onDuty && farmer && (work==SPROUT || work==BLOOM || work==AIR);
  bool stir=onDuty && baker && oven(work) && at(fl(m.pos.x)-1,19,fl(m.pos.z))==AIR;
  float reach=can || stir ? .5f-.5f*cosf(t*(2*PI/90)) : 0;
  root=pivot(root,0,.48f,0,-reach*(farmer ? .18f : .12f)-.11f*nod);
  root.pos=local_point(root,0,-.48f,0);
  if (dancing) root=bank(root,-sway*.065f);
  cube(l,root,0,.82f,0,.60f,.76f,.44f,cloth);
  if (baker || farmer) cube(l,root,0,.78f,.23f,.45f,.61f,.04f,apron);
  else {
    cube(l,root,0,.91f,-.25f,.61f,.56f,.23f,0xb36840);
    cube(l,root,0,1.09f,-.35f,.51f,.08f,.08f,GOLD);
    cube(l,root,0,.94f,-.39f,.145f,.14f,.06f,TEAL);
  }
  cube(l,root,0,.79f,0,.62f,.11f,.46f,0x62332e);
  cube(l,root,0,1.16f,0,.66f,.16f,.52f,ivy ? 0xff84ac : kio ? GOLD : TEAL);
  if(worker && close) {
    // Double stitched hems, the seed pocket and the baker's towel.
    cube(l,root,0,.508f,.249f,.454f,.041f,.024f,lit(cloth,348));
    cube(l,root,0,.778f,.252f,.156f,.112f,.054f,GOLD);
    cube(l,root,0,.778f,.282f,.078f,.052f,.036f,0x462842);
    cube(l,root,-.131f,.954f,.267f,.168f,.14f,.039f,lit(apron,187));
    cube(l,root,-.131f,1.013f,.284f,.171f,.039f,.024f,WHITE);
    if(baker) {
      cube(l,root,.19f,.63f,.267f,.134f,.31f,.067f,0xffeab2);
      cube(l,root,.19f,.535f,.304f,.132f,.036f,.015f,0xd45144);
    }
  }
  // Pip's mail satchel and brass sun clasp match the parcels. Raise a
  // hand on arrival, then settle into an occasional greeting at camp.
  float hello=0;
  if (pip) {
    Joint sash=bank(pivot(root,0,.934f,.236f,0),-.88f);
    cube(l,sash,0,0,0,.096f,.74f,.043f,0x653436);
    cube(l,root,0,1.148f,.28f,.149f,.146f,.046f,GOLD);
    cube(l,root,0,1.151f,.31f,.067f,.073f,.024f,0x0f897e);
    cube(l,root,.238f,.751f,.26f,.271f,.258f,.131f,0x723945);
    cube(l,root,.238f,.828f,.338f,.273f,.128f,.025f,0xb96842);
    cube(l,root,.236f,.78f,.361f,.073f,.07f,.026f,GOLD);
    float phase=((beat+20)%280)/78.f;
    if (!portrait && phase<1 && dist(m.pos,cam->pos)<6.5f) {
      hello=sinf(phase*PI);
      hello=1-(1-hello)*(1-hello);
    }
  }
  for (int i=-1;i<=1;i+=2) {
    float kick=step*i+.48f*fmaxf(0,sway*i)*spring;
    Joint leg=pivot(hips,i*.16f,.49f,0,kick);
    cube(l,leg,0,-.21f,0,.24f,.46f,.30f,0x483347);
    if(worker && close) {
      cube(l,leg,0,-.411f,.041f,.242f,.152f,.339f,0x603438);
      cube(l,leg,0,-.459f,.044f,.252f,.051f,.35f,0x352433);
    }
    float wave=m.wait && i==1 ? 1.7f+.4f*sinf(t*(2*PI/18)) : .43f;
    bool selling=!portrait && !m.wait && i==1 && (farmer || baker) && (market_hours() || fair) &&
                 fabsf(m.pos.z-64.5f)<.1f;
    if (portrait) wave=i==1 ? 1.22f+.25f*sinf(beat*.22f) : .56f;
    if (can && i==1) wave=1.17f+.64f*reach;
    if (stir) wave=i==1 ? 1.77f+.28f*reach : 1.02f+.45f*reach;
    if (dancing && i==-1) wave=1.4f+.7f*sway;
    if (selling) wave=1.24f+.13f*sinf(beat*.12f+m.pos.x);
    if (thanks) wave=1.16f+.41f*nod;
    Joint arm=pivot(root,i*.40f,1.11f,0,wave-step*i);
    if (dancing && i==-1) arm=bank(arm,-.66f-.5f*spring);
    if (thanks) arm=bank(arm,-i*.61f);
    if (musicGuest && pip && i==1) arm=bank(arm,.59f+.84f*spring);
    else if (pip && i==1 && hello>0)
      arm=bank(arm,hello*(2.51f+.36f*sinf(beat*.285f)));
    cube(l,arm,0,-.19f,0,.18f,.42f,.22f,lit(cloth,310));
    cube(l,arm,0,-.44f,0,.17f,.16f,.18f,skin);
    if(worker && close) cube(l,arm,0,-.337f,0,.19f,.068f,.23f,fair ? GOLD : apron);
    if(i==1 && close && (can || stir)) {
      Joint hand=pivot(arm,0,-.434f,0,-wave+step*i);
      if (can) watering_can(l,pivot(hand,0,-.178f,-.025f,0),reach,t);
      else kitchen_spoon(l,hand,reach);
    }
    if (selling) {
      cube(l,arm,0,-.55f,.12f,.27f,.24f,.24f,tint[farmer ? WOOL : fair ? LAMP : COPPER]);
      cube(l,arm,0,-.55f,.12f,.055f,.25f,.25f,farmer ? TEAL : GOLD);
    }
  }
  Joint head=pivot(root,0,1.43f,0,.05f*sinf(t*(2*PI/70))-.18f*reach-.22f*nod);
  if(musicGuest) head=bank(head,.15f*sway);
  cube(l,head,0,0,0,.5f,.47f,.47f,skin);
  cube(l,head,0,.23f,0,kio ? .58f : .86f,.09f,kio ? .56f : .8f,ivy ? 0x47784d : GOLD);
  cube(l,head,0,.33f,0,.5f,.17f,.49f,kio ? 0x293650 : baker ? WHITE : farmer ? 0x228755 : 0xeb9238);
  if (pip) {
    cube(l,head,0,.302f,0,.555f,.08f,.526f,0x733643);
    cube(l,head,0,.399f,0,.417f,.099f,.414f,0xffb841);
    cube(l,head,.09f,.306f,.275f,.108f,.111f,.047f,GOLD);
    Joint plume=bank(pivot(head,.196f,.343f,.05f,0),-.65f+.11f*sinf(beat*.12f));
    cube(l,plume,0,.081f,0,.079f,.251f,.072f,TEAL);
    cube(l,plume,.013f,.2f,0,.069f,.092f,.061f,WHITE);
    for (int side=-1;side<=1;side+=2) {
      cube(l,head,.24f*side,.055f,-.057f,.069f,.239f,.346f,0x68343b);
      cube(l,head,.134f*side,.107f,.242f,.111f,.029f,.05f,0x693445);
    }
  }
  if(worker) {
    if(close) {
      D hair=ivy ? 0x30223c : kio ? 0x472539 : farmer ? 0xf1dcc0 : 0xb99160;
      cube(l,head,0,.063f,-.183f,.52f,.27f,.167f,hair);
      for(int j=-1;j<=1;j+=2) {
        cube(l,head,.244f*j,.086f,.042f,.052f,.198f,.249f,hair);
        cube(l,head,.249f*j,-.018f,.015f,.076f,.108f,.129f,skin);
        if(!kio) {
          cube(l,head,.12f*j,.097f,.243f,.102f,.024f,.028f,hair);
          cube(l,head,.158f*j,-.058f,.243f,.084f,.03f,.025f,ivy ? 0xc0635c : 0xe47a5b);
        }
      }
      cube(l,head,0,.258f,0,.54f,.054f,.523f,ivy ? PINK : kio ? 0xc84d36 : farmer ? 0x115953 : 0xd85642);
    }
    if(friend) favor_pin(l,head,id-6);
    if(fair) {
      Joint flower=bank(pivot(head,.239f,.314f,.2f,0),.785f+.17f*sway);
      cube(l,flower,0,0,0,.161f,.161f,.081f,farmer ? 0xfc4871 : 0x2ebeaf);
      cube(l,flower,0,0,.049f,.094f,.094f,.051f,GOLD);
      cube(l,flower,0,0,.074f,.047f,.046f,.023f,WHITE);
    }
  }
  if (baker && !kio) cube(l,head,0,.45f,0,.62f,.18f,.57f,WHITE);
  if (farmer) cube(l,head,.19f,.38f,.17f,.12f,.16f,.11f,PINK);
  if (ivy) {
    cube(l,head,0,.42f,0,.37f,.13f,.38f,0x90c963);
    cube(l,head,.19f,.42f,.225f,.061f,.084f,.034f,GOLD);
  }
  if (!kio && !ivy) cube(l,head,0,-.12f,.22f,.39f,.13f,.11f,WHITE);
  else cube(l,head,0,-.119f,.233f,.132f,.031f,.03f,0x572937);
  for (int i=-1;i<=1;i+=2) {
    if (kio) {
      cube(l,head,i*.126f,.042f,.245f,.239f,.178f,.06f,0x482c39);
      cube(l,head,i*.126f,.042f,.278f,.171f,.117f,.06f,TEAL);
      cube(l,head,i*.15f,.059f,.31f,.073f,.038f,.015f,WHITE);
    } else {
      float blink=thanks || (beat+id*37)%119<4 ? .021f : .083f;
      cube(l,head,i*.12f,.02f,.24f,.063f,blink,.045f,INK);
      if (close && blink>.05f) cube(l,head,i*.12f-.01f,.039f,.264f,.021f,.023f,.009f,WHITE);
    }
    if (ivy) cube(l,head,i*.238f,-.052f,-.011f,.114f,.397f,.396f,0x30223c);
  }
}
static void draw_resident(Player *cam,Mob m,int id,D beat,bool portrait) {
  resident_model(cam,m,id,beat,portrait,NULL);
}
// In a face-to-face visit the head can cover most of the panel.
// Share this one model with the idle terrain worker. The same pose
// is sampled on both threads and every 2x2 sample has a single owner.
static struct { Player *camera; Mob body; int id; } closeup;
static void closeup_rows(int first) {
  Slice rows={first,first+SH/2,hd ? 0 : 2,false};
  resident_model(closeup.camera,closeup.body,closeup.id,s.tick,false,&rows);
}
static void lower_rows(void) { closeup_rows(SH/2); }
static void trader(Player *cam,Mob m,int id) {
  if (!worker || dist(m.pos,cam->pos)>1.72f) {
    draw_resident(cam,m,id,s.tick,false);
    return;
  }
  closeup.camera=cam;
  closeup.body=m;closeup.id=id;
  rowJob=lower_rows;
  SDL_SemPost(begin_rows);
  closeup_rows(0);
  SDL_SemWait(rows_done);
  rowJob=NULL;
}
// The player's own figure fills much of a shoulder view. Share it the same
// way, one core above the belt and one below. Lines and glowing parts are
// blended, so a figure that carries any is drawn once on this thread.
static struct { Player *camera,*body; int id,waist,step; } halves;
static void figure_rows(int first,int end) {
  Slice rows={first,end,halves.step,false};
  explorer_model(halves.camera,halves.body,halves.id,-1,&rows);
}
static void lower_figure(void) { figure_rows(halves.waist,SH); }
static void share_explorer(Player *cam,Player *p,int id) {
  Lens l=lens(cam);
  V d=add(add(p->pos,v(0,.95f,0)),mul(l.eye,-1));
  float z=dot(l.forward,d);
  if(!worker || finder || z<.5f || z>6 || s.anglers[id].timer || s.brace[id].worn || riding(id)) {
    explorer_model(cam,p,id,-1,NULL);
    return;
  }
  // Up close the middle can leave the screen. Halve what is left of it.
  int waist=(int)limit(120-focal*dot(l.up,d)/z,72,SH-72)&~1;
  halves.camera=cam;halves.body=p;halves.id=id;halves.waist=waist;halves.step=actorStep;
  rowJob=lower_figure;
  SDL_SemPost(begin_rows);
  figure_rows(0,waist);
  SDL_SemWait(rows_done);
  rowJob=NULL;
}
static void explorer(Player *cam,Player *p,int id) {
  // A wall can push the camera right up to the player's back.
  int step=actorStep;
  if(!hd && dist(eyes(cam),add(p->pos,v(0,1,0)))<2.2f) actorStep=2;
  share_explorer(cam,p,id);
  actorStep=step;
}
#include "pasturemodel.h"
static void moth_pose(Player *cam,Mob m,int id,float beat) {
  Lens l=lens(cam);
  Joint body=upright(add(m.pos,v(0,1,0)),m.a);
  D rim=bonded(&m) ? GOLD : id==WEST_MOTH ? 0xb78cff : 0xff8296;
  cube(l,body,0,0,0,.18f,.19f,.43f,0x233358);
  cube(l,body,0,0,-.22f,.16f,.16f,.19f,bonded(&m) ? GOLD : TEAL);
  cube(l,body,0,.025f,.21f,.26f,.25f,.23f,rim);
  for (int side=-1;side<=1;side+=2) {
    cube(l,body,.073f*side,.045f,.33f,.054f,.08f,.027f,INK);
    cube(l,body,.10f*side,.18f,.21f,.032f,.15f,.04f,WHITE);
    float a=side*(.28f+.72f*sinf(beat*.41f+id));
    Joint wing=body;
    wing.right=add(mul(body.right,cosf(a)),mul(body.up,sinf(a)));
    wing.up=add(mul(body.up,cosf(a)),mul(body.right,-sinf(a)));
    wing=pivot(wing,0,0,0,.94f);
    cube(l,wing,.36f*side,0,.075f,.58f,.055f,.33f,rim);
    cube(l,wing,.51f*side,0,.23f,.31f,.055f,.13f,rim);
    cube(l,wing,.31f*side,0,-.17f,.36f,.055f,.22f,TEAL);
    cube(l,wing,.47f*side,0,.09f,.17f,.072f,.17f,INK);
    cube(l,wing,.47f*side,0,.09f,.085f,.087f,.085f,WHITE);
  }
}

static void glowmoth(Player *cam,Mob m,int id) { moth_pose(cam,m,id,s.tick); }

#include "shoals.h"
#include "shellmodel.h"

// A small suspended compass rose leads the eye to each star bell.
// The same depth buffer hides it through roofs and under the waterline.
static void bell_lights(Player *cam) {
  Lens l=lens(cam);
  for (int i=0;i<4;i++) {
    if (!s.court[i] || fabsf(px[i]-l.eye.x)>19 || fabsf(pz[i]-l.eye.z)>28) continue;
    for(int n=1;n<=(i==ECHO ? 3 : 1);n++) {
      int k=bell(i,n);
      float t=(s.tick%360)*PI/60+n;
      bool lit=world[k]==AWAKENED;
      V pos=v(k%W+.5f,k/(W*W)+1.39f+.08f*sinf(t),k/W%W+.5f);
      V d=add(pos,mul(l.eye,-1));
      float z=dot(l.forward,d);
      if(z<.4f || z>min(farclip,18) || fabsf(dot(d,l.right))>view_span(z)+1) continue;
      Joint j=bank(upright(pos,t),PI/4);
      cube(l,j,0,0,0,.26f,.26f,.26f,lit ? TEAL : tint[world[k]]);
      for(int a=-1;a<=1;a+=2) {
        cube(l,j,a*.22f,0,0,.12f,.05f,.05f,lit ? GOLD : WHITE);
        cube(l,j,0,a*.22f,0,.05f,.12f,.05f,lit ? GOLD : WHITE);
      }
    }
  }
}

#include "wispdance.h"
static void wisp_model(Lens l,Mob m,int id,float hit) {
  bool flare=wisp_flare(id);
  float t=(s.tick%35+poseFraction-1)*(2*PI/35)+id;
  D glow=flare ? WHITE : id%2 ? 0xe990ff : 0xffab4b;
  D shell=flare ? PINK : id%2 ? 0x804ac4 : 0xb94150;
  if (hit && !flare) {
    glow=mix(glow,WHITE,(int)(hit*256));
    shell=mix(shell,GOLD,(int)(hit*hit*215));
  }
  Joint root=upright(add(m.pos,v(0,.62f+.065f*sinf(t),0)),m.a);
  if (hit) root=bank(root,(id%2 ? 1 : -1)*hit*.39f*cosf((1-hit)*6));
  // Tip toward a nearby explorer. At contact the player is looking
  // down from almost a block above the wisp's face.
  float nearest;
  Player *prey=wisp_prey(s.crit+id,&nearest);
  V delta=prey ? add(eyes(prey),mul(root.pos,-1)) : v(0,0,0);
  if(dot(delta,delta)<36) {
    float reach=fmaxf(.7f,dot(delta,root.forward));
    float watch=limit(dot(delta,root.forward)*1.25f,0,1);
    float tilt=watch*limit(delta.y/reach,-.32f,.66f);
    root=pivot(root,0,0,0,tilt);
  }
  float pulse=flare ? .12f : .025f*cosf(t);
  cube(l,root,0,0,0,.55f+pulse,.54f+pulse,.49f,shell);
  cube(l,root,0,0,.25f,.44f,.26f,.05f,INK);
  for(int j=-1;j<=1;j+=2) {
    cube(l,root,j*.11f,.03f,.285f,.085f,flare ? .18f : .09f,.04f,glow);
    Joint fin=bank(pivot(root,j*.24f,.23f,0,0),-j*(.6f+.28f*sinf(t)+.7f*hit));
    cube(l,fin,0,.08f,0,.1f,.23f,.13f,glow);
    cube(l,root,j*.16f,-.31f,.05f,.11f,.18f,.14f,glow);
  }
  for(int j=0;j<3;j++) {
    float a=t+j*2*PI/3,r=flare ? .52f : .37f+.2f*hit;
    cube(l,root,r*cosf(a),.12f*sinf(t+j*2.f),r*sinf(a),.07f,.07f,.07f,glow);
  }
}
static void wisp(Player *cam,Mob m,int id) {
  Lens l=lens(cam);
  float hit=wisp_pose(l,&m,id);
  wisp_model(l,m,id,hit);
}
