#pragma once
// Watchfires, traps in motion and the rammer. Traps rest as blocks. What
// moves comes from the short list of shots the host keeps.
static const TrapShot *shot_of(int k) {
  D q=cell_tile(k);
  for(int j=0;j<SHOTS;j++) if(s.raid.shot[j].life && s.raid.shot[j].tile==q) return s.raid.shot+j;
  return NULL;
}
static void watchfire_view(Lens l,V q,bool lit,int k) {
  Joint root=upright(q,0);
  for(int a=-1;a<=1;a+=2) for(int b=-1;b<=1;b+=2) {
    cube(l,root,.42f*a,.56f,.42f*b,.24f,1.14f,.24f,0x6a6475);
    cube(l,root,.42f*a,1.15f,.42f*b,.17f,.09f,.17f,0xc28b4e);
  }
  for(int j=0;j<3;j++) cube(l,pivot(upright(q,j*1.05f+.3f),0,1.09f,0,.12f),0,0,0,.17f,.15f,.86f,j&1 ? 0x6b4128 : 0x86552f);
  if(!lit) { cube(l,root,0,1.19f,0,.32f,.09f,.32f,0x35303a);return; }
  bool gold=s.raid.held>=HELD_GOLD;
  float t=(s.tick%3600+poseFraction)*.21f+(k&7),size=s.raid.phase==RAID_ON ? .42f+.75f*s.raid.fire/max(1,s.raid.full) : .85f;
  D low=s.raid.flash>4 ? WHITE : gold ? 0xffb52e : 0xf2641f,mid=gold ? 0xffdf6a : 0xffa032;
  // Four tongues that taper, lean and flicker, and two sparks above.
  for(int n=0;n<4;n++) {
    float a=n*PI/2+.5f+t*.05f,r=n==3 ? .02f : .2f,tall=(n==3 ? 1.25f : .72f+.16f*sinf(t*.9f+n*2))*size,lean=.1f*sinf(t*.7f+n*1.7f);
    for(int j=0;j<4;j++) {
      float u=j/3.f,w=(.27f-.065f*j)*size*(n==3 ? 1.1f : 1);
      cube(l,bank(upright(add(q,v(r*(1-u*.6f)*cosf(a)+lean*u,1.16f+tall*u*.8f,r*(1-u*.6f)*sinf(a)+lean*u*.6f)),a+u*.8f),.2f*lean*j),0,0,0,
           w,tall*.34f,w,j==0 ? low : j==1 ? mix(low,mid,150) : j==2 ? mid : 0xfff3b4);
    }
  }
  for(int j=0;j<3;j++) {
    float rise=fmodf(t*.09f+j*.37f,1.1f),a=j*2.1f+t*.1f;
    cube(l,upright(add(q,v(.25f*cosf(a),1.5f+rise*size*1.3f,.25f*sinf(a))),a),0,0,0,.05f,.05f,.05f,rise<.6f ? 0xffe08a : low);
  }
}
static void spikes_view(Lens l,V q,const TrapShot *f,bool close) {
  Joint root=upright(q,0);
  float up=f ? f->life>10 ? .3f+.13f*(14-f->life) : .22f+.055f*f->life : .2f;
  cube(l,root,0,.05f,0,.96f,.1f,.96f,0x59442f);
  if(close) for(int a=-1;a<=1;a+=2) cube(l,root,.44f*a,.08f,0,.09f,.11f,.98f,0x8b6a44);
  for(int i=0;i<5;i++) {
    float x=i==4 ? 0 : i&1 ? .25f : -.25f,z=i==4 ? 0 : i&2 ? .25f : -.25f;
    if(!close) { cube(l,root,x,up*.5f+.13f,z,.11f,up+.14f,.11f,f ? WHITE : 0xb4becc);continue; }
    cube(l,root,x,up*.5f+.06f,z,.13f,up,.13f,0x7f8a9c);
    cube(l,root,x,up+.13f,z,.065f,.17f,.065f,f ? WHITE : 0xdde6f0);
  }
}
static void dart_post_view(Lens l,V q,int face,const TrapShot *f,bool close) {
  Joint root=upright(q,face*PI/2);
  cube(l,root,0,.5f,.5f,.5f,.5f,.12f,0x4a4558);
  cube(l,root,0,.5f,.55f,.26f,.26f,.07f,f ? 0xffb43c : 0x1c1826);
  if(close) for(int a=-1;a<=1;a+=2) {
    cube(l,root,.31f*a,.5f,.52f,.1f,.66f,.14f,0xb9813f);
    cube(l,root,0,.5f+.31f*a,.52f,.66f,.1f,.14f,0xb9813f);
    cube(l,root,.3f*a,1.06f,-.3f,.13f,.16f,.13f,0xa83c36);
  }
  cube(l,root,0,1.05f,0,.78f,.12f,.78f,0x5f5a70);
  if(!f) return;
  float go=limit((10-f->life+poseFraction)/5,0,1),far=.7f+go*fmaxf(0,f->reach-.9f);
  if(go>=1) return;
  Joint d=pivot(root,0,.5f,far,0);
  cube(l,d,0,0,-.1f,.06f,.06f,.76f,0xa9764a);
  cube(l,d,0,0,.31f,.14f,.14f,.17f,0xdbe4ee);
  cube(l,d,0,0,-.44f,.22f,.05f,.17f,0xe05a42);
  cube(l,d,0,0,-.44f,.05f,.22f,.17f,0xe05a42);
}
static void crusher_view(Lens l,V q,const TrapShot *f) {
  float drop=0;
  if(f) { float t=26-f->life+poseFraction;drop=(f->reach+.15f)*(t<4 ? t*t/16 : t<11 ? 1 : fmaxf(0,1-(t-11)/14)); }
  Joint root=upright(q,0);
  for(int a=-1;a<=1;a+=2) { cube(l,root,.5f*a,.5f,0,.08f,.84f,.3f,0xb9813f);cube(l,root,0,.5f,.5f*a,.3f,.84f,.08f,0xb9813f); }
  if(drop>.05f) cube(l,root,0,-.1f-drop*.5f,0,.22f,drop+.2f,.22f,0x9aa4b4);
  Joint head=upright(add(q,v(0,-.16f-drop,0)),0);
  cube(l,head,0,0,0,.9f,.34f,.9f,0x646b7d);
  cube(l,head,0,.02f,0,.96f,.12f,.96f,f ? 0xffa23c : 0x9a4a36);
  for(int a=-1;a<=1;a+=2) for(int b=-1;b<=1;b+=2) cube(l,head,.27f*a,-.22f,.27f*b,.17f,.16f,.17f,0xc6cedb);
}
// Pieces in sight this frame. Both cores draw the same list, one the
// top of the screen and one the bottom.
typedef struct { V q;int cell;const TrapShot *shot;U kind,step;bool close; } Piece;
static struct { Lens l;int n;Piece piece[RAID_TRAPS]; } siege;
static void siege_rows(int first,int end) {
  for(int i=0;i<siege.n;i++) {
    const Piece *p=siege.piece+i;
    Slice rows={first,end,p->step,false};
    Lens l=siege.l;
    l.slice=&rows;
    if(p->kind<=WATCHFIRE_LIT) watchfire_view(l,p->q,p->kind==WATCHFIRE_LIT,p->cell);
    else if(p->kind==SPIKES) spikes_view(l,p->q,p->shot,p->close);
    else if(p->kind==CRUSHER) crusher_view(l,p->q,p->shot);
    else dart_post_view(l,p->q,p->kind-DART_N,p->shot,p->close);
  }
}
enum { SIEGE_SPLIT=128 };
static void siege_bottom(void) { siege_rows(SIEGE_SPLIT,SH); }
static void raid_scene(Player *cam) {
  if(!s.raid.built || aloft(me)) return;
  static TrapIndex seen;
  V eye=eyes(cam);
  int x=fl(eye.x)&~3,y=fl(eye.y)&~3,z=fl(eye.z)&~3;
  find_traps(&seen,x+2,y+1,z+2,18,x|z<<8|y<<16);
  siege.l=lens(cam);siege.n=0;
  for(int i=0;i<seen.n && siege.n<LEN(siege.piece);i++) {
    int k=seen.cell[i],a=world[k];
    V q=v(k%W+.5f,k/(W*W),k/W%W+.5f),d=add(q,mul(siege.l.eye,-1));
    bool big=a==WATCHFIRE_LIT || a==CRUSHER;
    const TrapShot *f=a>WATCHFIRE_LIT ? shot_of(k) : NULL;
    float away=dot(d,d),z0=dot(siege.l.forward,d);
    if(away>(big ? 900 : f ? 324 : 144) || !under_seen(siege.l,add(q,v(0,.5f,0)),f ? 5 : 1.6f)) continue;
    siege.piece[siege.n++]=(Piece){q,k,f,a,!hd && z0<4.2f ? 2 : 0,away<36};
  }
  if(!siege.n) return;
  if(!worker || finder) { siege_rows(0,SH);return; }
  rowJob=siege_bottom;
  SDL_SemPost(begin_rows);
  siege_rows(0,SIEGE_SPLIT);
  SDL_SemWait(rows_done);
  rowJob=NULL;
}
// A plated bull as wide as a doorway. It drops its head before it runs.
static void rammer(Lens l,Mob m,int i,float hit) {
  int phase=s.wild.phase[i],left=s.wild.timer[i];
  float t=s.tick%4096+poseFraction,gait=phase==FOE_LURK ? sinf(t*.24f) : phase==FOE_HIT ? sinf(t*1.1f) : 0;
  float low=phase==FOE_WARN ? limit((RAM_WARN-left)/12.f,0,1) : phase==FOE_HIT ? 1 : phase==FOE_OPEN ? -.45f : 0;
  float paw=phase==FOE_WARN ? .5f*fmaxf(0,sinf(t*.55f)) : 0,daze=phase==FOE_OPEN ? .1f*sinf(t*.3f) : 0;
  D hide=mix(0x55413f,WHITE,(int)(160*hit)),plate=mix(0x8a93a6,WHITE,(int)(190*hit)),brass=mix(0xc98a3c,WHITE,(int)(190*hit));
  D ember=phase==FOE_WARN || phase==FOE_HIT ? 0xff5a30 : phase==FOE_OPEN ? 0x8fb7c9 : 0xffc04a;
  Joint root=bank(pivot(upright(add(m.pos,v(0,.72f+.02f*fabsf(gait),0)),m.a),0,0,0,.1f*low),daze);
  for(int a=-1;a<=1;a+=2) for(int b=-1;b<=1;b+=2) {
    Joint leg=pivot(root,.25f*a,-.16f,.33f*b,.55f*gait*a*b-(a>0 && b>0 ? paw : 0));
    cube(l,leg,0,-.2f,0,.19f,.44f,.22f,hide);
    cube(l,leg,0,-.45f,.02f,.22f,.13f,.25f,0x2c2530);
  }
  cube(l,root,0,.06f,-.02f,.66f,.56f,1.02f,hide);
  cube(l,root,0,.34f,.24f,.74f,.3f,.46f,plate);
  cube(l,root,0,.3f,-.24f,.7f,.2f,.44f,plate);
  for(int j=0;j<4;j++) cube(l,root,0,.5f-.05f*j,.34f-.24f*j,.12f,.18f,.12f,brass);
  for(int a=-1;a<=1;a+=2) cube(l,root,.35f*a,.05f,.02f,.05f,.2f,.8f,brass);
  cube(l,pivot(root,0,.12f,-.54f,.5f+.2f*sinf(t*.2f)),0,-.14f,0,.08f,.34f,.08f,hide);
  Joint head=pivot(root,0,.16f,.56f,.55f*low);
  cube(l,head,0,0,.12f,.44f,.42f,.4f,hide);
  cube(l,head,0,.1f,.31f,.5f,.3f,.1f,plate);
  cube(l,head,0,-.15f,.33f,.28f,.14f,.14f,0x7c5a55);
  for(int a=-1;a<=1;a+=2) {
    cube(l,head,.15f*a,.06f,.375f,.09f,.06f,.03f,ember);
    Joint horn=bank(pivot(head,.24f*a,.2f,.16f,0),-.9f*a);
    cube(l,horn,0,.12f,0,.15f,.26f,.15f,0xe9dcc0);
    Joint tip=pivot(horn,0,.25f,.02f,.9f);
    cube(l,tip,0,.12f,0,.1f,.26f,.1f,0xfff4dc);
  }
  if(phase==FOE_OPEN) for(int j=0;j<3;j++) {
    float a=t*.12f+j*2.1f;
    cube(l,upright(add(m.pos,v(.42f*cosf(a)+.5f*sinf(m.a),1.5f,.42f*sinf(a)-.5f*cosf(m.a))),a),0,0,0,.09f,.09f,.09f,GOLD);
  }
}
// A wave can fill the screen, so both cores draw it. Each raider is posed
// once. Solid boxes against the shared depth buffer need no order.
static struct { Lens l;int n,middle;Mob m[M];float hit[M];U id[M],step[M]; } crowd;
static void crowd_rows(int first,int end) {
  for(int j=0;j<crowd.n;j++) {
    Slice rows={first,end,crowd.step[j],false};
    Lens l=crowd.l;
    l.slice=&rows;
    int i=crowd.id[j];
    if(s.wild.breed[i]) foe_model(l,crowd.m[j],i,crowd.hit[j]);
    else wisp_model(l,crowd.m[j],i,crowd.hit[j]);
  }
}
static void crowd_bottom(void) { crowd_rows(crowd.middle,SH); }
static bool in_crowd(int i) { return raiding() && !finder && raider(s.crit+i); }
static void crowd_scene(Player *cam) {
  if(!raiding() || finder || aloft(me)) return;
  float depth[M],sum=0,weight=0;
  int near=0;
  crowd.l=lens(cam);crowd.n=0;
  for(int i=0;i<M;i++) {
    if(!in_crowd(i) || !visible_mob(s.crit+i)) continue;
    V d=add(s.crit[i].pos,mul(crowd.l.eye,-1));
    float z=dot(crowd.l.forward,d);
    if(z<.35f || z>min(farclip,20) || !under_seen(crowd.l,add(s.crit[i].pos,v(0,.8f,0)),2)) continue;
    int j=crowd.n++;
    crowd.m[j]=s.crit[i];crowd.id[j]=i;
    if(z<5.6f) near++;
    depth[j]=z;
    // Halve the work where most of it is. A close raider covers more rows.
    float share=1/(z*z);
    sum+=share*(120-focal*(dot(crowd.l.up,d)+.66f)/z);weight+=share;
    crowd.hit[j]=wisp_pose(crowd.l,crowd.m+j,i);
  }
  // Several at arm's length cost the most, and need the least detail.
  for(int j=0;j<crowd.n;j++) crowd.step[j]=!hd && depth[j]<(near>3 ? 5.6f : 3.2f) ? 2 : 0;
  if(!crowd.n) return;
  if(!worker) { crowd_rows(0,SH);return; }
  crowd.middle=(int)limit(sum/weight,72,SH-72)&~1;
  rowJob=crowd_bottom;
  SDL_SemPost(begin_rows);
  crowd_rows(0,crowd.middle);
  SDL_SemWait(rows_done);
  rowJob=NULL;
}
