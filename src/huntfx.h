#pragma once
// All marks are in world space, including the two sides of the owl's
// beam. Keep the player's ground visible through the dotted outlines.
static void cast_circle(Lens l,V o,float radius,float phase,int strength,D c,bool ice,bool fire) {
  int count=min(208,max(56,fl(radius*72)));
  float step=2*PI/count,cs=cosf(step),sn=sinf(step);
  float x=cosf(phase),z=sinf(phase);
  for(int a=0;a<count;a++) {
    V q=add(o,v(x*radius,0,z*radius));
    speck(l,q,fire ? .107f : .052f,a%8 ? c : WHITE,strength);
    if (fire && !(a%4)) {
      float r=.22f+.1f*(a%5);
      q.y+=r;
      speck(l,q,.061f,WHITE,230);
      if (ice) {
        V point=q;
        for(int n=1;n<=4;n++) {
          point.y-=r*.23f;
          speck(l,point,.028f+.012f*n,c,211);
        }
      }
    }
    float t=x*cs-z*sn;
    z=z*cs+x*sn;
    x=t;
  }
}
static void ice_burst(Lens l,const Hunt *h,float phase,bool fire,float f) {
  V center=h->origin;
  center.y=s.court[FROST]+.23f;
  float r=fire ? fmaxf(.12f,pulse_size(h)-ice_step*f) : .49f+.27f*phase;
  if (fire && r>4) {
    // The increasing circumference needs a second offset row.
    cast_circle(l,center,r-.16f,.016f,176,0x498cff,true,false);
  }
  cast_circle(l,center,r,.8f*phase,244,0x8cfcff,true,fire);
  if (!fire) {
    center.y+=.18f;
    cast_circle(l,center,r+.98f*(1-phase),-phase,202,0x5fcaff,true,false);
    for(int j=0;j<14;j++) {
      float a=j*.4488f+phase;
      V q=add(center,v(r*cosf(a),phase*(.44f+.2f*(j%4)),r*sinf(a)));
      speck(l,q,.052f,j%2 ? WHITE : 0x55dfff,240);
    }
  }
}
static void owl_beam(Lens l,const Hunt *h,float phase,bool fire) {
  V aim=owl_aim(h),edge=v(-aim.z,0,aim.x);
  for(int j=-1;j<=1;j++) {
    V start=add(h->origin,mul(edge,j*ray_width));
    if (get(start)!=AIR && solid(get(start))) continue;
    float length=trace(start,aim,ray_length,BODY_RAY).t;
    for(int n=0;n<=116;n++) {
      float z=n*.129f;
      if (z>length) break;
      V q=add(start,mul(aim,z));
      if (j) {
        q.y+=.036f*sinf(n*.71f-7*phase);
        speck(l,q,.056f,n%5==0 ? WHITE : 0xff905b,181);
        q.y-=.78f;
        speck(l,q,.059f,0xff994e,225);
      } else if (fire) {
        float a=.52f*n-phase*17;
        speck(l,q,.172f,0xffc13f,235);
        speck(l,q,.057f,WHITE,245);
        q=add(q,mul(edge,.28f*cosf(a)));
        q.y+=.29f*sinf(a);
        speck(l,q,.092f,0xff92d6,220);
      } else if ((n+fl(phase*24))%6<2) {
        speck(l,q,.034f,0xffdda0,159);
      }
    }
  }
}
static void tide_ripple(Lens l,const Hunt *h,float phase,bool fire) {
  V center=add(h->mark,v(0,.123f,0));
  cast_circle(l,center,pool_size,phase,250,0xff729b,false,fire);
  cast_circle(l,center,pool_size*(fire ? phase : 1-phase),-phase,230,0x55ffff,false,false);
  for(int j=0;j<42;j++) {
    float a=j*2.4f+phase,r=.22f+.19f*(j%9);
    float y=fire ? (1.4f+.21f*(j%7))*sinf(phase*PI) : .69f*(1-phase)+.19f*(j%7);
    V q=add(center,v(r*cosf(a),y,r*sinf(a)));
    speck(l,q,fire ? .084f : .033f,j%4 ? 0x68ffec : WHITE,230);
    if (fire) for(int n=0;n<4;n++) {
      q.y-=.19f;
      speck(l,q,.094f,0x46dbee,168-21*n);
    }
  }
}
static void root_snare(Lens l,const Hunt *h,float phase,bool fire) {
  V center=add(h->mark,v(0,.088f,0));
  for(int j=0;j<4;j++) {
    V dir=(V[]){v(1,0,0),v(0,0,-1),v(-1,0,0),v(0,0,1)}[j];
    V side=v(-dir.z,0,dir.x);
    for(int n=0;n<38;n++) {
      float x=n*root_reach/38;
      V p=add(center,mul(dir,x));
      if (x>=root_width) for(int sgn=-1;sgn<=1;sgn+=2)
        speck(l,add(p,mul(side,sgn*root_width)),.066f,n%3 ? 0xff6849 : GOLD,228);
      if (n%3) continue;
      float y=fire ? (.93f+.23f*(n%8))*sinf(phase*PI) : .13f+.42f*phase;
      V q=add(p,mul(side,.29f*sinf(n*1.37f)));
      q.y+=y;
      speck(l,q,.073f,n%2 ? WHITE : GOLD,232);
      if (fire) for(int k=1;k<9;k++) {
        q.y-=y*.112f;
        q=add(q,mul(side,.029f*sinf(.59f*k)));
        speck(l,q,.047f+.012f*k,k%2 ? 0xc0fa61 : 0x48a94b,218);
      }
    }
  }
}
static void relic_scene(Lens l,int id,float f) {
  const Relics *r=s.hunt.relic+id;
  Player *p=s.p+id;
  if (r->burst || r->saved) {
    bool life=r->saved>0;
    float t=life ? 1-(r->saved+f-1)/25.f : 1-(r->burst+f-1)/15.f;
    for(int n=0;n<40;n++) {
      float a=n*2.4f+t*4;
      float radius=life ? .83f-.29f*t : .27f+1.6f*t;
      float y=life ? 2.1f*t+.152f*(n%6) : .175f-.9f*t+.061f*(n%5);
      V pos=add(p->pos,v(radius*cosf(a),y,radius*sinf(a)));
      speck(l,pos,.054f,n%4 ? keepers[life ? WEIR : FROST].glow : WHITE,fl(242*(1-t*t)));
    }
  }
  if (r->bubbles) for(int n=0;n<4;n++) {
    float t=(16-r->bubbles-f)*.0667f;
    V pos=add(eyes(p),v(.64f*sinf(p->yaw+.18f*n),t*.98f-.19f*n,-.64f*cosf(p->yaw+.18f*n)));
    speck(l,pos,.022f,0xa5ffff,115);
  }
}
static void hunt_scene(Player *cam,float blend) {
  const Hunt *h=&s.hunt;
  Lens l=lens(cam);
  float f=1-limit(blend,0,1);
  if (h->won) for(int j=0;j<N;j++) if (present_player(j)) relic_scene(l,j,f);
  if (!h->area || dist(l.eye,altar(h->area-1))>30) return;
  int i=h->area-1;
  bool fire=h->phase==RELEASING;
  if (h->phase==WINDUP || fire) {
    float phase=1-(h->timer+f-1)/(fire ? cast_time[i] : (float)charge_time[i]);
    if(i==FROST) ice_burst(l,h,phase,fire,f);
    if(i==ECHO) owl_beam(l,h,phase,fire);
    if(i==PEARL) tide_ripple(l,h,phase,fire);
    if(i==WEIR) root_snare(l,h,phase,fire);
    if (!fire) for(int n=0;n<28;n++) {
      float a=n*2.4f-5*phase,r=.57f+.42f*(1-phase);
      V v0=add(h->origin,v(r*cosf(a),(1-phase)*(.29f*(n%6)-.6f),r*sinf(a)));
      speck(l,v0,.034f+phase*.028f,n%4 ? keepers[i].glow : WHITE,230);
    }
  } else if (h->phase==WEAK) {
    for(int j=0;j<12;j++) {
      float a=(h->timer+f)*.19f+j*PI/6;
      V q=add(h->origin,v(.54f*sinf(a),.74f+.12f*sinf(a*2),.54f*cosf(a)));
      speck(l,q,j%3 ? .042f : .081f,j%3 ? GOLD : WHITE,240);
    }
  }
}
