#pragma once
// Particles are depth tested against the same scene as the creatures.
// A bright tip and a darker falloff keep spells legible against snow.
static void speck(Lens l,V point,float size,D color,int strength) {
  V d=add(point,mul(l.eye,-1));
  float z=dot(d,l.forward);
  if (z<.25f || z>farclip || strength<=0) return;
  int x=160+focal*dot(l.right,d)/z,y=120-focal*dot(l.up,d)/z;
  int r=min(6,max(1,fl(focal*size/z)));
  if (x<-r || x>=SW+r || y<-r || y>=SH+r) return;
  int radius=r*r;
  for (int v=max(-y,-r);v<=r && y+v<SH;v++) for(int u=max(-x,-r);u<=r && x+u<SW;u++) {
    int dd=u*u+v*v;
    if(dd>radius || z>depth[y+v][x+u]+.045f) continue;
    D *dot=&pixels[y+v][x+u];
    *dot=mix(*dot,color,strength*(radius+1-dd)/(radius+1));
  }
}
static void bloom_spark(Lens l,Charm *f,float phase,bool first) {
  V trail=add(f->tail,mul(f->spark,-1));
  if (f->flight) {
    V head=add(f->spark,mul(trail,phase));
    // A ray viewed from its exact origin collapses to one point behind
    // the reticle. Ease the luminous trail from the hand onto the real
    // path. The core and collision endpoint never leave that path.
    V offset={0};
    if (first) {
      V target=spirit_center(&s.crit[f->target-1]);
      float remain=dist(head,target),spent=SPARK_TICKS-f->flight-phase;
      float k=remain/fmaxf(.5f,remain+.76f*spent);
      offset=add(mul(l.right,.49f*k),mul(l.up,k*(-.24f+.26f*sinf(spent*.55f))));
      speck(l,head,.10f,WHITE,254);
      head=add(head,offset);
      trail=add(trail,add(mul(offset,.44f),mul(l.up,-.16f*k)));
    }
    for (int j=0;j<14;j++) {
      float t=j/13.f;
      V q=add(head,mul(trail,1.38f*t));
      q.y+=sinf(s.tick*.7f+7*t)*.074f*t;
      speck(l,q,.074f-.044f*t,j<5 ? GOLD : 0xff793b,233-13*j);
    }
    for(int j=0;j<2;j++) {
      float t=(s.tick-phase)*.81f+j*PI;
      speck(l,add(head,add(mul(l.right,.113f*sinf(t)),mul(l.up,.113f*cosf(t)))),.031f,0xd7a6ff,254);
    }
    speck(l,head,.135f,0xffc657,190);
    speck(l,head,.073f,0xfffae8,255);
  } else if (f->burst) {
    float k=(12-f->burst+1-phase)/12.f;
    for(int j=0;j<25;j++) {
      float a=j*2.4f;
      V q=v(cosf(a),sinf(a),sinf(j*3.11f));
      q.y+=.4f-.68f*k;
      speck(l,add(f->spark,mul(q,(.48f+.125f*(j%5))*k)),.056f,j%2 ? GOLD : WHITE,f->burst*21);
    }
  }
}
static void focus_scene(Player *cam,bool shoulder,float blend) {
  Lens l=lens(cam);
  float phase=1-limit(blend,0,1);
  for(int i=0;i<N;i++) {
    Player *p=&s.p[i];
    Charm *f=&s.journey.charm[i];
    if (!f->known || !present_player(i)) continue;
    if (f->flight || f->burst) bloom_spark(l,f,phase,i==me && !shoulder);
    if (f->equipped==GALE_BELL && f->flash) {
      float k=(13-f->flash-phase)/12.f;
      float radius=.66f+3.52f*k;
      for (int a=0;a<=96;a++) {
        float angle=p->yaw+.985f*(a/48.f-1);
        float y=1.25f+p->pitch*radius*.61f+.16f*sinf(a*.24f-7*k);
        V q=v(p->pos.x+radius*sinf(angle),p->pos.y+y,p->pos.z-radius*cosf(angle));
        speck(l,q,.057f,a%7 ? TEAL : WHITE,min(238,f->flash*33));
        if (a%2) {
          q.y-=.085f+.19f*k;
          speck(l,q,.035f,0xffbe66,f->flash*14);
        }
      }
    }
    if (f->ripple) {
      float k=(16-f->ripple-phase)/15.f;
      if (i==me && !shoulder) {
        // Concentric wavefronts travel across the edge of the visor.
        for (int j=0;j<3;j++) {
          float radius=(k-.14f*j)*224+47;
          if (radius<25) continue;
          D hue=j==1 ? WHITE : 0x8ce4ff;
          for(int a=0;a<160;a++) {
            float angle=a*.0392699f;
            int x=160+radius*cosf(angle),y=120+.81f*radius*sinf(angle);
            int width=j==0 ? 4 : 2;
            for(int dy=0;dy<width;dy++) for(int dx=0;dx<width;dx++)
              if ((unsigned)(x+dx)<SW && (unsigned)(y+dy)<SH) {
                D *u=&pixels[y+dy][x+dx];
                *u=mix(*u,hue,72+f->ripple*10);
              }
          }
        }
      } else for(int j=0;j<80;j++) {
        float a=j*2.4f;
        V center=add(p->pos,v(0,.72f,0));
        V delta=v(.7f*sinf(a),1.3f*cosf(a*1.7f),.7f*cosf(a));
        speck(l,add(center,mul(delta,.6f+k)),.063f,j%2 ? TEAL : 0x91b5ff,f->ripple*15);
      }
    }
  }
}
