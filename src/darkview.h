#pragma once
// Models for the three dark creatures, the moving mound and the spit.
static void mound(Player *cam,int i) {
  Mob *m=s.crit+i;
  Lens l=lens(cam);
  bool warn=s.wild.phase[i]==FOE_WARN;
  float t=s.tick%4096+poseFraction;
  D earth=tint[get(add(m->pos,v(0,-.5f,0)))],dark=lit(earth,120);
  float rise=warn ? 1.5f-s.wild.timer[i]/(float)BURROW_WARN*.5f : .8f;
  Joint root=upright(m->pos,m->a);
  for(int j=0;j<9;j++) {
    float a=j*2.4f,r=.07f*j,h=rise*(.17f-.014f*j)+(warn ? .05f : .018f)*sinf(t*(warn ? 1.5f : .6f)+j*2);
    cube(l,root,r*cosf(a),h*.5f,r*sinf(a),.22f,fmaxf(.05f,h),.22f,j%3 ? earth : dark);
  }
  if(!warn) return;
  // Two claws break the surface. They point where it will jump.
  for(int j=-1;j<=1;j+=2) for(int k=0;k<3;k++)
    cube(l,pivot(root,j*(.17f+.07f*k),.16f,.18f,-.5f),0,.1f,0,.045f,.24f*rise,.05f,s.wild.timer[i]<10 ? WHITE : GOLD);
}
static void burrower(Lens l,Mob m,int i,float hit) {
  int phase=s.wild.phase[i],left=s.wild.timer[i];
  float t=s.tick%4096+poseFraction,leap=phase==FOE_HIT ? sinf(PI*limit((11-left+poseFraction)/12,0,1)) : 0;
  D hide=mix(0x6c4a3c,WHITE,(int)(150*hit)),plate=mix(0xa9744f,GOLD,(int)(200*hit));
  float pant=phase==FOE_OPEN ? .04f*sinf(t*.5f) : 0;
  Joint root=pivot(upright(add(m.pos,v(0,.34f+.5f*leap,0)),m.a),0,0,0,phase==FOE_HIT ? -.35f+.8f*(1-leap) : phase==FOE_OPEN ? .22f : 0);
  cube(l,root,0,0,0,.5f,.4f+pant,.62f,hide);
  for(int j=0;j<3;j++) cube(l,root,0,.22f,.2f-.2f*j,.44f-.06f*j,.1f,.17f,plate);
  Joint head=pivot(root,0,.02f,.34f,.1f*sinf(t*.22f));
  cube(l,head,0,0,.1f,.34f,.28f,.26f,hide);
  cube(l,head,0,-.04f,.26f,.13f,.1f,.12f,0xe9a0a0);
  for(int j=-1;j<=1;j+=2) {
    cube(l,head,j*.11f,.07f,.235f,.05f,.05f,.02f,phase==FOE_OPEN ? 0x8fb7c9 : 0xffd45c);
    Joint arm=pivot(root,j*.3f,-.06f,.18f,phase==FOE_HIT ? -1.1f : -.2f-.12f*sinf(t*.3f+j));
    cube(l,arm,0,0,.12f,.13f,.13f,.3f,hide);
    for(int k=-1;k<=1;k++) cube(l,arm,k*.055f,-.03f,.33f,.035f,.05f,.16f,0xfff0d0);
    cube(l,root,j*.22f,-.22f,-.2f,.14f,.14f,.2f,plate);
  }
}
static void spitter(Lens l,Mob m,int i,float hit) {
  bool warn=s.wild.phase[i]==FOE_WARN;
  float t=s.tick%4096+poseFraction+i*9,fill=warn ? 1-s.wild.timer[i]/(float)SPIT_WARN : 0;
  D skin=mix(0x3f7a5c,WHITE,(int)(170*hit)),sac=mix(0x9fe052,WHITE,(int)(210*fill));
  Joint root=upright(add(m.pos,v(0,.66f+.05f*sinf(t*.13f),0)),m.a);
  root=pivot(root,0,0,0,-.2f*fill);
  cube(l,root,0,.06f,-.05f,.42f,.36f,.44f,skin);
  cube(l,root,0,-.17f,.06f,.26f+.24f*fill,.2f+.2f*fill,.26f+.2f*fill,sac);
  cube(l,root,0,.05f,.24f,.2f,.11f+.07f*fill,.1f,0x1d3129);
  for(int j=-1;j<=1;j+=2) {
    cube(l,root,j*.17f,.27f,.1f,.11f,.13f,.11f,skin);
    cube(l,root,j*.17f,.29f,.16f,.07f,.07f,.03f,warn ? WHITE : 0xff7a4a);
    Joint wing=bank(pivot(root,j*.2f,.14f,-.1f,0),-j*(.5f+.5f*sinf(t*.75f)));
    cube(l,wing,j*.24f,0,0,.44f,.03f,.26f,0xbfe6cf);
    cube(l,wing,j*.24f,.01f,.12f,.44f,.045f,.04f,skin);
  }
  for(int j=0;j<3;j++) {
    Joint tail=pivot(root,0,-.05f-.12f*j,-.26f-.02f*j,.25f*sinf(t*.12f+j));
    cube(l,tail,0,-.05f,0,.13f-.03f*j,.16f,.12f-.03f*j,j==2 ? 0x9fe052 : skin);
  }
}
static void brute(Lens l,Mob m,int i,float hit) {
  int phase=s.wild.phase[i],left=s.wild.timer[i];
  float t=s.tick%4096+poseFraction,walk=phase==FOE_LURK ? sinf(t*.17f) : 0;
  float raise=phase==FOE_WARN ? limit((SLAM_WARN-left)/16.f,0,1) : phase==FOE_HIT ? .15f : 0;
  float clang=s.wild.clang[i]/10.f,slump=phase==FOE_OPEN ? .32f : phase==FOE_HIT ? .4f : 0;
  D stone=mix(0x4d5168,WHITE,(int)(150*hit)),back=mix(0xc4566a,WHITE,(int)(170*hit)),iron=mix(0x8796a8,WHITE,(int)(220*clang));
  Joint root=pivot(upright(add(m.pos,v(0,.72f+.02f*fabsf(walk),0)),m.a),0,0,0,slump-.2f*raise);
  for(int j=-1;j<=1;j+=2) {
    Joint leg=pivot(upright(add(m.pos,v(0,.5f,0)),m.a),j*.2f,0,0,.4f*walk*j);
    cube(l,leg,0,-.2f,0,.22f,.42f,.26f,stone);
  }
  cube(l,root,0,.28f,0,.74f,.66f,.46f,stone);
  // The glowing back is the place to hit.
  cube(l,root,0,.3f,-.25f,.4f,.42f,.06f,back);
  cube(l,root,0,.3f,-.29f,.16f,.2f+.03f*sinf(t*.2f),.05f,0xffb08a);
  Joint head=pivot(root,0,.68f,.1f,phase==FOE_OPEN ? .35f : 0);
  cube(l,head,0,.08f,0,.36f,.3f,.34f,stone);
  cube(l,head,0,.1f,.175f,.26f,.06f,.02f,phase==FOE_WARN ? WHITE : 0xff6a4a);
  for(int j=-1;j<=1;j+=2) cube(l,bank(pivot(head,j*.2f,.2f,0,0),-j*.5f),0,.08f,0,.07f,.2f,.08f,0xe6dcc4);
  // A raised slab arm warns of the blow. The other holds the shield.
  Joint arm=pivot(root,.46f,.48f,.02f,-2.5f*raise-(phase==FOE_HIT ? .9f : .15f*walk));
  cube(l,arm,0,-.24f,0,.2f,.5f,.22f,stone);
  cube(l,arm,0,-.56f,.02f,.32f,.3f,.34f,phase==FOE_WARN && left<14 ? WHITE : iron);
  Joint guard=pivot(root,-.3f,.22f,phase==FOE_OPEN ? .1f : .36f,phase==FOE_OPEN ? .9f : 0);
  if(phase==FOE_OPEN) guard.pos=local_point(root,-.56f,-.1f,.06f);
  cube(l,guard,.08f,0,0,.66f,.8f,.08f,iron);
  cube(l,guard,.08f,0,.05f,.5f,.1f,.04f,0xd9b25c);
  cube(l,guard,.08f,0,.05f,.1f,.62f,.04f,0xd9b25c);
}
static void rammer(Lens l,Mob m,int i,float hit);
static void foe_model(Lens l,Mob m,int i,float hit) {
  switch(s.wild.breed[i]) {
    case BURROWER: burrower(l,m,i,hit);break;
    case SPITTER: spitter(l,m,i,hit);break;
    case RAMMER: rammer(l,m,i,hit);break;
    default: brute(l,m,i,hit);
  }
}
static void dark_foe(Player *cam,Mob m,int i) {
  Lens l=lens(cam);
  float hit=wisp_pose(l,&m,i);
  foe_model(l,m,i,hit);
}
static void dark_scene(Player *cam) {
  if((!s.wild.rules && !raiding()) || s.mode==1 || s.mode==2 || spirits_gone()) return;
  V eye=eyes(cam),f=dir(cam);
  for(int i=0;i<M;i++) if(!raiding() && s.wild.breed[i]==BURROWER && s.crit[i].hp>0 && s.wild.phase[i]<FOE_HIT) {
    V d=add(s.crit[i].pos,mul(eye,-1));
    if(dot(d,d)<100 && dot(d,f)>-.5f) mound(cam,i);
  }
  for(int j=0;j<GLOBS;j++) {
    Glob *g=s.wild.glob+j;
    if(!g->life) continue;
    V at=add(g->pos,mul(g->vel,poseFraction-1)),d=add(at,mul(eye,-1));
    if(dot(d,f)<.3f || dot(d,d)>260) continue;
    Joint j0=upright(at,s.tick*.3f);
    D core=g->by ? GOLD : 0xc8ff6a;
    cube(lens(cam),j0,0,0,0,.24f,.24f,.24f,g->by ? 0xff9a3c : 0x7cc43a);
    cube(lens(cam),pivot(j0,0,0,0,.8f),0,0,0,.2f,.2f,.2f,core);
    for(int k=1;k<4;k++) {
      V q=add(at,mul(g->vel,-1.1f*k));
      cube(lens(cam),upright(q,k),0,0,0,.14f-.03f*k,.14f-.03f*k,.14f-.03f*k,core);
    }
  }
}
