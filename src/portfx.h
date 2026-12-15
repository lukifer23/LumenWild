#pragma once
// All six harbors use the same lights. The ring is on the pickup tile,
// the suspended lozenge stays in sight when approaching on foot.
static V deck_point(Tile c,Tile q,float y) { return v(c.x+q.x+.5f,y,c.z+q.z+.5f); }
static void wingleaf(Lens l,V q,float phase,float scale,D core,D tip) {
  Joint j=bank(upright(q,phase),PI*.25f);
  cube(l,j,0,0,0,.41f*scale,.41f*scale,.41f*scale,core);
  cube(l,j,0,0,0,.235f*scale,.235f*scale,.532f*scale,tip);
  cube(l,j,0,0,0,.526f*scale,.235f*scale,.235f*scale,tip);
  for(int i=-1;i<=1;i+=2) {
    V k=local_point(j,i*.323f*scale,i*.323f*scale,0);
    speck(l,k,.076f*scale,tip,250);
  }
}
static void pilot_marker(Player *cam) {
  if (!harbors() || aloft(me)) return;
  int i=coast_at(self()->pos);
  if (i<0) return;
  Mob *m=&s.cloud.guide[i];
  float gap=dist(self()->pos,m->pos);
  if (gap>21 || gap<2.3f) return;
  float t=(s.tick%65536+poseFraction)*.091f;
  Lens l=lens(cam);
  V q=add(m->pos,v(0,2.38f+.083f*sinf(t),0));
  wingleaf(l,q,t*.58f,.74f,s.cloud.best[i] ? TEAL : GOLD,WHITE);
}
// Beam segments end on the real geometry. A wrong reflection lights the
// wall it hits. Players can walk through the light without blocking it.
static void sun_ray(Lens l,V from,Tile direction,float t,D core) {
  V d=v(direction.x,0,direction.z);
  V start=add(from,mul(d,.51f));
  float len=trace(start,d,22,BODY_RAY).t;
  V end=add(start,mul(d,len-.015f));
  if(dot(add(start,mul(l.eye,-1)),l.forward)<0 && dot(add(end,mul(l.eye,-1)),l.forward)<0) return;
  int n=1+fl(len*15);
  for(int i=0;i<=n;i++) {
    V q=add(start,mul(d,len*i/n));
    if(i%3==0) speck(l,q,.154f,core,123);
    speck(l,q,.069f,core,229);
    if(i%2==0) speck(l,q,.035f,0xfff5c5,255);
  }
  for(float u=fmodf(t*.124f,1.77f);u<len;u+=1.77f) {
    V q=add(start,mul(d,u));
    q.y+=.12f*sinf(1.56f*u+t*.25f);
    speck(l,q,.091f,WHITE,251);
  }
  speck(l,end,.18f,0xff722a,211);
  speck(l,end,.075f,WHITE,254);
}
static void sun_show(Lens l,Tile c,const CloudRun *r,float t) {
  V lamp=deck_point(c,(Tile){0,6},37.5f);
  sun_ray(l,lamp,cardinal[3],t,GOLD);
  for (int j=0;j<3;j++) {
    V q=deck_point(c,ports[SAFFRON].mark[j],37.5f);
    bool lit=!j || (r->marks&(1<<(j-1)));
    Tile d=cardinal[r->dial[j]];
    D col=(r->marks&(1<<j)) ? TEAL : lit ? GOLD : 0x5b92ff;
    if (lit) sun_ray(l,q,d,t,col);
    q.y+=.79f+.088f*sinf(t*.13f+j);
    // A real rotating pointer for the direction of each mirror, even
    // when another mirror has not yet fed it any sunlight.
    Joint arrow=upright(q,r->dial[j]*PI*.5f);
    cube(l,arrow,0,0,-.144f,.122f,.134f,.602f,col);
    for (int n=0;n<4;n++)
      cube(l,arrow,0,0,.11f+n*.108f,.62f-n*.145f,.125f,.125f,n==3 ? WHITE : col);
    speck(l,local_point(arrow,0,0,.59f),.086f,WHITE,255);
  }
  V goal=deck_point(c,(Tile){8,6},38.57f);
  wingleaf(l,goal,t*.063f,1.04f,GOLD,WHITE);
}
static const D vent_tone[]={TEAL,0xffbc36,0xff5238};
static void steam_vent(Lens l,V p,int phase,float clock) {
  bool hot=phase==VENT_HOT;
  D col=vent_tone[phase];
  for(int i=0;i<20;i++) {
    float e=i%5-2;
    V q=add(p,i<10 ? v(e,.066f,i>=5 ? 2 : -2) : v(i>=15 ? 2 : -2,.066f,e));
    D random=hash(153+i);
    float pulse=fmodf((random%1009)/1009.f+clock*(hot ? .065f : .023f),1);
    if(!hot && i%5!=4) speck(l,q,.136f,col,227);
    if(hot || (phase==VENT_WARN && !(i%2))) {
      q.y+=pulse*(hot ? 1.14f : .4f);
      int n=hot ? 6 : 2;
      for (int j=0;j<n;j++) {
        speck(l,q,(hot ? .17f : .09f)-j*.016f,j<3 ? col : GOLD,240-j*25);
        q.y+=.111f;
      }
      speck(l,q,.056f,WHITE,230);
    }
  }
}
// Keep a high-contrast ring on the actual ice square, under the skater.
// Perspective pushes the head towards the edge of a wide overhead shot.
static void skate_marks(Lens l,Tile center,float t) {
  for(int j=0;j<N;j++) if(present_player(j) && skating(j)) {
    Player *p=&s.p[j];
    CloudRun *r=s.cloud.run+j;
    int x=fl(p->pos.x)-center.x,z=fl(p->pos.z)-center.z;
    if(abs(x)>8 || abs(z)>8) continue;
    D color=j==me ? 0xfff486 : PINK;
    V base=add(p->pos,v(0,.12f,0));
    cast_circle(l,base,1.01f,t*.08f,243,INK,false,false);
    cast_circle(l,base,.79f,-t*.086f,254,color,false,false);
    if (r->slide) {
      Tile d=cardinal[r->slide-1];
      for(int k=0;k<19;k++) {
        float f=fmodf(k*.083f+t*.054f,1);
        V q=add(base,v(-d.x*f*2.55f+d.z*sinf(k*3.03f)*.64f,.36f*sinf(f*PI),
                        -d.z*f*2.55f+d.x*cosf(k*2.1f)*.64f));
        speck(l,q,.175f,k%3 ? 0x1a99fb : WHITE,255-fl(f*224));
      }
    } else if(j==me && !r->finished) {
      for(int n=0;n<4;n++) {
        Tile d=cardinal[n];
        if(ice_rock(x+4*d.x,z+4*d.z)) continue;
        V goal=add(p->pos,v(4*d.x,0,4*d.z));
        if(player_contact(p,goal) || rink_busy(p,goal)) continue;
        for(int k=-4;k<=4;k++) {
          float f=2.19f+.12f*sinf(.13f*t)-abs(k)*.12f;
          V q=add(base,v(d.x*f-d.z*k*.15f,0,d.z*f+d.x*k*.15f));
          speck(l,q,.31f,INK,254);
          speck(l,q,.124f,color,254);
        }
      }
    }
  }
}
static void port_scene(Player *cam) {
  Lens l=lens(cam);
  const CloudRun *r=s.cloud.run+me;
  int i=r->isle-1,kind=port_kind(i);
  Tile c=cloud_center(i);
  float t=(s.tick%65536)+poseFraction;
  if(kind==GLACIER) skate_marks(l,c,t);
  if (kind==SAFFRON) { sun_show(l,c,r,t); return; }
  for(int j=0;j<3;j++) {
    V base=deck_point(c,ports[kind].mark[j],kind==REEF ? 33.08f : 36.08f);
    bool done=(r->marks&(1<<j))!=0;
    int phase=vent_cycle(r,j);
    D color=done ? TEAL : kind==CINDER_RIFT ? vent_tone[phase] : GOLD;
    if(kind==CINDER_RIFT && !done) steam_vent(l,base,phase,t);
    if (!done && dist(l.eye,base)>1.35f) {
      V q=add(base,v(0,.95f+.143f*sinf(t*.128f+j*2),0));
      wingleaf(l,q,t*.059f+j,1.04f,color,WHITE);
    }
    float turn=t*.064f+j;
    cast_circle(l,base,.49f,turn,done ? 110 : 250,color,false,false);
    if(done) continue;
    for(int k=0;k<13;k++) {
      float u=fmodf(k*.377f+t*.019f,1);
      float a=turn+2.399f*k;
      V q=add(base,v(.412f*sinf(a),u*(kind==REEF ? 5 : 2.25f),.412f*cosf(a)));
      speck(l,q,.038f+u*.027f,k%2 ? color : WHITE,250-(int)(u*89));
    }
  }
  // Rising bubbles indicate submerged doors. Lily stems sparkle from
  // below the surface so a missed jump has a visible recovery route.
  if (kind==REEF || kind==FEN) {
    static const Tile gates[]={{-4,4},{0,-4},{4,4}};
    static const Tile stems[]={{0,8},{-8,3},{0,-5},{8,3}};
    int n=kind==REEF ? LEN(gates) : LEN(stems);
    for(int j=0;j<n;j++) {
      Tile q=kind==REEF ? gates[j] : stems[j];
      for (int k=0;k<11;k++) {
        float f=fmodf(.015f*t+.316f*k,1),a=t*.061f+k;
        V p=deck_point(c,q,33.12f+f*(kind==FEN ? 3.2f : 1.71f));
        p.x+=.52f*sinf(a); p.z+=.52f*cosf(a);
        speck(l,p,.059f,kind==FEN ? TEAL : 0x9affff,230);
        speck(l,add(p,v(0,.034f,0)),.021f,WHITE,248);
      }
    }
  }
}
static void windwake(Player *cam) {
  if(!s.cloud.won) return;
  Lens l=lens(cam);
  for(int j=0;j<N;j++) if (s.cloud.gust[j] && present_player(j)) {
    Player *p=s.p+j;
    Joint root=upright(p->pos,p->yaw);
    for(int u=0;u<27;u++) {
      float a=2.4f*u;
      float f=fmodf(.078f*u+(s.tick%1000+poseFraction)*.172f,1);
      V q=local_point(root,.69f*cosf(a),1.38f+.52f*sinf(a),1.55f-f*2.95f);
      for(int k=0;k<4;k++) {
        speck(l,q,.017f,u%4 ? TEAL : GOLD,182-k*38);
        q=add(q,mul(root.forward,-.06f));
      }
    }
  }
}
