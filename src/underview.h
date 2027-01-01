#pragma once
// Everything that moves in the Underway. Positions come straight from
// the shared clock, with a part tick added so darts and blocks glide.
static bool under_seen(Lens l,V q,float wide) {
  V d=add(q,mul(l.eye,-1));
  float z=dot(l.forward,d);
  return z>-wide && z<farclip+wide && fabsf(dot(l.right,d))<view_span(z)+wide && fabsf(dot(l.up,d))<view_span(z)+wide;
}
static void dart_view(Lens l) {
  for (int b=0;b<BANDS;b++) {
    int t=dart_clock(b);
    bool warn=t<DART_WARN;
    float x,side=b&1 ? -1 : 1,wall=b&1 ? 93 : 85;
    D eye=warn ? mix(0x6a2a20,0xffb43c,255*t/DART_WARN) : 0x2a2f3a;
    for (int i=0;i<3;i++) {
      V q=v(wall,7.05f,dart_z(b,i));
      if (under_seen(l,q,1)) {
        Joint j=upright(q,0);
        // A carved mouth that fills with light before it spits.
        cube(l,j,.05f*side,.21f,0,.16f,.1f,.5f,0x8b8fa0);
        cube(l,j,.05f*side,-.21f,0,.16f,.1f,.5f,0x8b8fa0);
        cube(l,j,.04f*side,0,.21f,.14f,.34f,.1f,0x747887);
        cube(l,j,.04f*side,0,-.21f,.14f,.34f,.1f,0x747887);
        cube(l,j,.02f*side,0,0,.06f,.3f,.32f,eye);
      }
      if (!dart_x(b,poseFraction,&x) || !under_seen(l,v(x,7.05f,q.z),1)) continue;
      Joint d=upright(v(x,7.05f,q.z),side*PI/2);
      cube(l,d,0,0,-.1f,.05f,.05f,.72f,0xa9764a);
      cube(l,d,0,0,.3f,.13f,.13f,.16f,0xcdd6e2);
      cube(l,d,0,0,.42f,.07f,.07f,.12f,0xffffff);
      cube(l,d,0,0,-.42f,.2f,.04f,.16f,0xe05a42);
      cube(l,d,0,0,-.42f,.04f,.2f,.16f,0xe05a42);
    }
  }
}
static void bar_view(Lens l) {
  // Nearest first, so a raised block hides the ones behind it cheaply.
  int order[BARS]={0,1,2};
  for (int a=0;a<BARS;a++) for (int b=a+1;b<BARS;b++)
    if (fabsf(bar_z(order[b])+1-l.eye.z)<fabsf(bar_z(order[a])+1-l.eye.z)) { int c=order[a];order[a]=order[b];order[b]=c; }
  for (int n=0;n<BARS;n++) {
    int i=order[n],t=bar_clock(i);
    float gap=bar_gap(i,poseFraction),z=bar_z(i)+1;
    bool warn=t>=BAR_WARN && t<BAR_DROP;
    actorStep=!hd && fabsf(z-l.eye.z)<6.5f ? 2 : 0;
    float shake=warn ? .035f*sinf((t+poseFraction)*2.3f) : 0;
    for (int n=0;n<4;n++) {
      V q=v(98+2*n+shake,5+gap,z);
      if (!under_seen(l,q,2)) continue;
      Joint j=upright(q,0);
      cube(l,j,0,0,0,1.96f,2,1.96f,n&1 ? 0x6f7486 : 0x7b8093);
      cube(l,j,0,-.82f,.99f,1.9f,.24f,.08f,warn ? 0xffa23c : 0x9a4a36);
      cube(l,j,0,-.82f,-.99f,1.9f,.24f,.08f,warn ? 0xffa23c : 0x9a4a36);
      for (int a=-1;a<=1;a+=2) for (int b=-1;b<=1;b+=2) cube(l,j,.6f*a,-1.02f,.55f*b,.34f,.14f,.34f,0xb9c0cf);
    }
    for (int side=0;side<2;side++) {
      V q=v(side ? 104.8f : 97.2f,7.5f,z);
      if (under_seen(l,q,3)) cube(l,upright(q,0),0,.5f,0,.16f,5,.3f,0x4b5060);
    }
  }
  actorStep=0;
}
static void pad_view(Lens l) {
  for (int i=0;i<PADS;i++) {
    int t=s.under.fall[i];
    if (!t || t>PAD_DROP+14) continue;
    V q=v(padAt[i].x+1,4.5f,padAt[i].z+1);
    if (t<=PAD_DROP) {
      // Splinters shake loose around the rim first.
      for (int n=0;n<8;n++) {
        float a=n*.785f,fall=fmodf(t*.05f+n*.13f,.5f);
        cube(l,upright(add(q,v(1.03f*cosf(a),.4f-fall,1.03f*sinf(a))),a),0,0,0,.12f,.12f,.12f,n&1 ? 0xd59a5a : 0x8a5a34);
      }
    } else {
      float fall=.05f*(t-PAD_DROP+poseFraction)*(t-PAD_DROP);
      if (fall<2.3f) cube(l,bank(upright(add(q,v(0,-fall,0)),.1f*(t-PAD_DROP)),.05f*(t-PAD_DROP)),0,0,0,1.9f,.8f,1.9f,0x9c6a3e);
    }
  }
  for (int z=70;z<=77;z++) for (int x=85;x<=92;x++) if (hash(x*31+z*57)%3==0 && !(x==92 && z<71)) {
    V q=v(x+.5f,2,z+.5f);
    if (!under_seen(l,q,1) || dist(q,l.eye)>11) continue;
    Joint j=upright(q,x*.7f);
    cube(l,j,0,.12f,0,.3f,.24f,.3f,0x6c7282);
    cube(l,j,0,.34f,0,.17f,.24f,.17f,0x9aa3b4);
    cube(l,j,0,.52f,0,.07f,.16f,.07f,0xe0e6ef);
  }
}
static void delver_model(Lens l,V pos,float a,int phase,float t,bool hit) {
  bool open=phase==OPENS,wind=phase==WINDS,rush=phase==RUSHES;
  D stone=hit ? 0xffffff : 0x5d6274,dark=hit ? 0xffe0c0 : 0x3d4150,iron=hit ? 0xffffff : 0xa8b0c0;
  D brass=0xc98a3c,core=open ? mix(0xff8a2c,0xfff3a8,(int)(127+127*sinf(t*.5f))) : wind ? 0xff5a36 : 0xa03a2a;
  Joint root=upright(pos,a);
  float step=phase==STALKS ? sinf(t*.28f) : 0,lean=open ? -.24f : rush ? .22f : 0;
  // Treads
  for (int side=-1;side<=1;side+=2) {
    cube(l,root,.68f*side,.3f,0,.42f,.56f,1.7f,dark);
    for (int n=0;n<6;n++) {
      float u=fmodf(n*.3f+(phase==STALKS || rush ? t*(rush ? .2f : .05f) : 0),1.8f)-.9f;
      cube(l,root,.68f*side,.6f,u,.48f,.1f,.16f,iron);
    }
    cube(l,root,.91f*side,.3f,.5f,.06f,.3f,.3f,brass);
    cube(l,root,.91f*side,.3f,-.5f,.06f,.3f,.3f,brass);
  }
  Joint body=pivot(root,0,1.25f+.03f*step,0,lean);
  // The chest plates slide apart and show the core.
  float gap=open ? .46f : .17f;
  cube(l,body,0,.02f,.52f,.62f,.68f,.16f,0x1c1620);
  cube(l,body,0,.02f,.60f,open ? .46f : .2f,open ? .5f : .24f,.14f,core);
  for (int side=-1;side<=1;side+=2) {
    cube(l,body,(gap+.16f)*side,.02f,.66f,.34f,.82f,.14f,iron);
    cube(l,body,(gap+.16f)*side,.26f,.74f,.12f,.12f,.06f,brass);
  }
  cube(l,body,0,0,-.08f,1.25f,1.2f,1.25f,stone);
  cube(l,body,0,.5f,-.1f,1.42f,.22f,1.36f,dark);
  cube(l,body,0,-.5f,-.05f,1.36f,.16f,1.3f,brass);
  // Boiler, pipes and a lamp-eyed head.
  cube(l,body,0,.12f,-.78f,.86f,.78f,.34f,0x7a4632);
  for (int side=-1;side<=1;side+=2) {
    cube(l,body,.34f*side,.86f,-.62f,.17f,.72f,.17f,0x7a4632);
    cube(l,body,.34f*side,1.24f,-.62f,.25f,.12f,.25f,brass);
  }
  Joint head=pivot(body,0,.84f,.2f,open ? .35f : .05f*sinf(t*.11f));
  cube(l,head,0,0,0,.74f,.44f,.62f,stone);
  cube(l,head,0,.25f,0,.84f,.12f,.72f,brass);
  for (int side=-1;side<=1;side+=2) {
    cube(l,head,.19f*side,0,.33f,.22f,.2f,.08f,0x1c1620);
    cube(l,head,.19f*side,0,.38f,.14f,open ? .05f : .13f,.05f,open ? 0x8a6a40 : wind || rush ? 0xff4a30 : 0xffd65c);
  }
  // A hammer fist on the left, the great drill on the right.
  float lift=wind ? 1.1f : phase==QUAKES ? -.5f : .12f*step;
  bool quake=s.under.hp && delver_move()==DO_QUAKE,rocks=s.under.hp && delver_move()==DO_ROCKS;
  Joint left=pivot(body,-.86f,.3f,0,(quake || rocks) ? -lift*1.5f : open ? .5f : .1f*step);
  cube(l,left,0,0,0,.42f,.42f,.42f,brass);
  cube(l,left,0,-.42f,.12f,.28f,.72f,.3f,stone);
  cube(l,left,0,-.9f,.2f,.56f,.46f,.6f,iron);
  cube(l,left,0,-.9f,.52f,.44f,.34f,.08f,dark);
  Joint right=pivot(body,.86f,.22f,.1f,open ? .55f : 0);
  cube(l,right,0,0,0,.44f,.46f,.5f,brass);
  cube(l,right,0,-.06f,.42f,.34f,.34f,.5f,stone);
  float spin=(wind && !quake && !rocks) || rush ? t*.9f : t*.04f;
  for (int n=0;n<5;n++) {
    Joint bit=bank(pivot(right,0,-.06f,.74f+.2f*n,0),spin+n*.5f);
    float w=.62f-.115f*n;
    cube(l,bit,0,0,0,w,w,.2f,n&1 ? iron : hit ? 0xffffff : 0x6d7488);
    cube(l,bit,w*.5f,0,0,.1f,.12f,.16f,0xe7edf5);
  }
}
static void delver_view(Lens l) {
  const Under *u=&s.under;
  float t=(s.tick%65520)+poseFraction;
  if (!u->hp) {
    // At rest it stands folded over its own core.
    if (under_seen(l,add(deepCenter,v(0,1.5f,0)),3)) delver_model(l,deepCenter,-PI/2,ASLEEP,0,false);
    return;
  }
  V pos=u->pos;
  if (u->phase==RUSHES && !delver_blocked(add(pos,v(sinf(u->a)*.34f,0,-cosf(u->a)*.34f))))
    pos=add(pos,v(sinf(u->a)*.34f*poseFraction,0,-cosf(u->a)*.34f*poseFraction));
  if (u->phase==WINDS) pos.x+=.03f*sinf(t*2.1f);
  actorStep=!hd && dist(pos,l.eye)<7 ? 2 : 0;
  if (under_seen(l,add(pos,v(0,1.5f,0)),3)) delver_model(l,pos,u->a,u->phase,t,u->flash>3);
  actorStep=!hd ? 2 : 0;
  if (u->phase==WINDS && delver_move()==DO_RUSH) {
    // Sparks run ahead along the line it is about to take.
    bool locked=u->timer<=11;
    for (int n=0;n<9;n++) {
      float r=1.9f+n*1.1f;
      V q=add(u->pos,v(sinf(u->a)*r,.09f,-cosf(u->a)*r));
      if (solid(get(add(q,v(0,.5f,0))))) break;
      for (int side=-1;side<=1;side+=2)
        cube(l,upright(add(q,v(cosf(u->a)*1.05f*side,0,sinf(u->a)*1.05f*side)),u->a),0,0,0,.16f,.18f,.5f,locked ? 0xff4630 : 0xffb04a);
    }
  }
  if (u->phase==QUAKES || (u->phase==WINDS && delver_move()==DO_QUAKE)) {
    float r=u->phase==QUAKES ? quake_size(poseFraction) : 1.5f;
    int n=u->phase==QUAKES ? 22 : 12;
    for (int i=0;i<n;i++) {
      float a=i*2*PI/n;
      V q=add(u->pos,v(r*cosf(a),.14f,r*sinf(a)));
      if (q.x<108 || q.x>122 || q.z<52 || q.z>73 || !under_seen(l,q,1)) continue;
      cube(l,bank(upright(q,a+.4f*i),.3f*i),0,0,0,.44f,u->phase==QUAKES ? .5f : .18f,.44f,i&1 ? 0xff8f42 : 0x8d8296);
    }
  }
  if (u->phase==WINDS && delver_move()==DO_ROCKS) {
    float rest=u->timer-poseFraction,drop=fmaxf(0,rest-1)*.2f;
    for (int i=0;i<ROCKS;i++) {
      V q=rock_spot(i);
      for (int n=0;n<8;n++) {
        float a=n*.785f+t*.03f;
        cube(l,upright(add(q,v(1.1f*cosf(a),.07f,1.1f*sinf(a))),a),0,0,0,.2f,.14f,.2f,u->timer<15 ? 0xff4630 : 0xffb04a);
      }
      cube(l,bank(upright(add(q,v(0,.8f+fminf(8,drop),0)),t*.06f+i),.5f),0,0,0,1.3f,1.2f,1.3f,0x7b8093);
      cube(l,bank(upright(add(q,v(.2f,1.3f+fminf(8,drop),.1f)),t*.06f+i),.2f),0,0,0,.8f,.7f,.8f,0x9298aa);
    }
  }
  actorStep=0;
}
static void gear_model(Joint j,Lens l,int i,bool mine) {
  D hue=mine ? 0x5b6170 : deepGear[i].hue;
  if (i==0) {
    cube(l,j,0,-.08f,0,.08f,.8f,.08f,0x8a5a36);
    cube(l,j,0,.3f,0,.7f,.12f,.12f,hue);
    cube(l,j,.36f,.22f,0,.12f,.16f,.1f,WHITE);
    cube(l,j,-.36f,.22f,0,.12f,.16f,.1f,WHITE);
  } else if (i==1) for (int a=-1;a<=1;a+=2) {
    cube(l,j,.17f*a,.06f,-.06f,.2f,.4f,.22f,0x6a4632);
    cube(l,j,.17f*a,-.12f,.06f,.22f,.16f,.42f,hue);
    cube(l,j,.17f*a,-.22f,.06f,.26f,.06f,.46f,0xaab2c2);
  } else {
    for (int a=-1;a<=1;a+=2) cube(l,bank(j,.6f*a),.0f,.1f,0,.24f,.42f,.2f,hue);
    cube(l,j,0,.1f,.1f,.14f,.16f,.08f,0xffe3e8);
  }
}
static void under_scene(Player *cam) {
  V o=cam->pos;
  if (!s.under.built || o.y>12 || o.x<UNDER_X0-4 || o.x>UNDER_X1+2 || o.z<UNDER_Z0-3 || o.z>UNDER_Z1+2) return;
  Lens l=lens(cam);
  // Rooms are sealed, so only a room beside the camera can be in sight.
  if (o.x<96 && o.z>45 && o.z<70) dart_view(l);
  if (o.x<99 && o.z>60) pad_view(l);
  if (o.x>92 && o.x<107 && o.z>55) bar_view(l);
  if (o.x>100 && o.z<76) delver_view(l);
  if (o.x>106 && o.z<64) for (int i=0;i<3;i++) {
    V q=v(plinth_x(i)+.5f,3.55f+.05f*sinf(s.tick%3600*.07f+i),43.5f);
    if (under_seen(l,q,1)) gear_model(upright(q,(s.tick%3600+poseFraction)*.035f+i),l,i,s.under.gear[me]&(1<<i));
  }
}
