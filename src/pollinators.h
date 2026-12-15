#pragma once
// Tiny visitors live on the exposed surface of one column. A dawnjay
// lands in its canopy. Bellbees dip into the flowers. A glint wakes up
// over an outdoor lamp at night. Their routes fit in the open column,
// so building a roof, harvesting or felling the tree removes the site.
typedef struct { int x,y,z,kind; D seed; } Perch;
enum { FLOCK=18, WATCH_RADIUS=16 };
static struct {
  Perch sites[FLOCK];
  int n,x,z;
  D revision,seed;
  bool dark;
} roost;
static int site_kind(int x,int y,int z,D seed,bool dark) {
  int a=at(x,y-1,z);
  if (dark) return a==LAMP ? STUDY_GLINT : -1;
  if (a==LEAF && (at(x,y-2,z)==BOARD || seed%53==0)) return STUDY_JAY;
  if (a==BLOOM || a==FRUIT || a==BUD || a==RIPE) return STUDY_BEE;
  return -1;
}
static void look_for_nests(V origin) {
  int cx=fl(origin.x),cz=fl(origin.z);
  bool dark=sun()<.36f;
  if (roost.revision==terrainRevision && roost.x==cx && roost.z==cz &&
      roost.dark==dark && roost.seed==s.seed) return;
  roost.x=cx; roost.z=cz; roost.dark=dark; roost.n=0;
  roost.seed=s.seed; roost.revision=terrainRevision;
  // Expanding square rings keep the nearest sites in dense gardens.
  for(int d=0;d<=WATCH_RADIUS;d++) for(int dz=-d;dz<=d;dz++) {
    int z=cz+dz;
    if ((unsigned)z>=(unsigned)W) continue;
    for(int dx=-d;dx<=d;dx+=abs(dz)==d ? 1 : 2*d) {
      int x=cx+dx;
      if ((unsigned)x>=(unsigned)W) continue;
      int y=skyline[x+z*W];
      if (!y || y>H-3) continue;
      D seed=noise(x,z,s.seed);
      int kind=site_kind(x,y,z,seed,dark);
      if (kind<0) continue;
      roost.sites[roost.n++]=(Perch){x,y,z,kind,seed};
      if (roost.n==FLOCK) return;
    }
  }
}
static void dawnjay(Lens l,Joint root,float t,float lift,bool curious) {
  D ink=0x24305c,blue=0x317ae4,bright=0x6be7ec,belly=0xffc966;
  float nod=curious ? .16f*sinf(.19f*t) : .52f*fmaxf(0,sinf(.079f*t)-.4f);
  for(int sign=-1;sign<=1;sign+=2) {
    cube(l,root,sign*.065f,.084f,0,.027f,.147f,.036f,ink);
    cube(l,root,sign*.065f,.023f,.03f,.05f,.037f,.115f,0xe68145);
  }
  cube(l,root,0,.21f,0,.25f,.228f,.33f,blue);
  cube(l,root,0,.196f,.057f,.219f,.185f,.277f,belly);
  cube(l,root,0,.217f,.143f,.185f,.142f,.132f,WHITE);
  Joint tail=pivot(root,0,.207f,-.13f,-.32f+.16f*sinf(.134f*t));
  cube(l,tail,0,0,-.098f,.134f,.055f,.238f,ink);
  cube(l,tail,0,.026f,-.09f,.102f,.035f,.194f,bright);
  Joint head=pivot(root,0,.36f,.119f,nod);
  cube(l,head,0,0,0,.25f,.223f,.235f,blue);
  cube(l,head,0,.113f,-.03f,.106f,.062f,.16f,bright);
  cube(l,head,0,.147f,-.094f,.068f,.057f,.075f,blue);
  cube(l,head,0,-.014f,.12f,.242f,.086f,.024f,ink);
  cube(l,head,0,-.031f,.165f,.083f,.047f,.089f,GOLD);
  cube(l,head,0,-.055f,.146f,.065f,.025f,.069f,0xe46137);
  for(int side=-1;side<=1;side+=2) {
    cube(l,head,side*.129f,-.025f,.057f,.018f,.093f,.136f,WHITE);
    cube(l,head,side*.134f,-.004f,.09f,.025f,.058f,.063f,ink);
    cube(l,head,side*.09f,.008f,.128f,.051f,.049f,.027f,WHITE);
    cube(l,head,side*.09f,.006f,.145f,.034f,.038f,.015f,INK);
    Joint wing=bank(pivot(root,side*.114f,.262f,.024f,.09f),side*
          (-1.26f+lift*(1.35f+.76f*sinf(.85f*t))));
    cube(l,wing,side*.071f,0,-.023f,.144f,.065f,.267f,ink);
    cube(l,wing,side*.093f,.031f,.006f,.202f,.035f,.179f,blue);
    cube(l,wing,side*.143f,.05f,-.008f,.042f,.04f,.178f,bright);
  }
}
static void bellbee(Lens l,Joint q,float t) {
  cube(l,q,0,0,0,.164f,.17f,.262f,GOLD);
  cube(l,q,0,0,-.07f,.175f,.178f,.057f,0x5c313c);
  cube(l,q,0,0,.046f,.175f,.178f,.044f,0x5c313c);
  cube(l,q,0,.015f,.102f,.181f,.18f,.102f,0xff9754);
  for (int i=-1;i<=1;i+=2) {
    cube(l,q,i*.051f,.03f,.16f,.036f,.062f,.025f,INK);
    cube(l,q,i*.05f,.014f,.174f,.022f,.018f,.011f,WHITE);
    cube(l,q,i*.044f,.119f,.116f,.016f,.066f,.02f,INK);
    cube(l,q,i*.081f,-.083f,0,.042f,.069f,.091f,0xffb128);
    Joint wing=bank(pivot(q,i*.055f,.071f,-.019f,0),i*(.47f+.81f*sinf(t*1.36f)));
    cube(l,wing,i*.08f,0,0,.184f,.016f,.104f,0xa5f6ff);
    cube(l,wing,i*.132f,.014f,0,.072f,.022f,.075f,WHITE);
  }
}
static void lamplight_glint(Lens l,Joint q,float t) {
  D glow=mix(0x71eb9d,WHITE,(int)(112+100*sinf(t*.27f)));
  cube(l,q,0,0,0,.108f,.123f,.218f,0x633691);
  cube(l,q,0,0,-.12f,.128f,.14f,.14f,glow);
  cube(l,q,0,.01f,.089f,.153f,.127f,.123f,0x35244d);
  for(int i=-1;i<=1;i+=2) {
    cube(l,q,i*.052f,.022f,.154f,.034f,.045f,.021f,TEAL);
    Joint wing=bank(pivot(q,0,.05f,-.012f,0),i*(.45f+.75f*sinf(t*.77f)));
    cube(l,wing,i*.118f,0,.014f,.213f,.026f,.134f,0x9c86ff);
    cube(l,wing,i*.153f,.018f,.023f,.104f,.018f,.071f,glow);
    cube(l,wing,i*.092f,0,-.09f,.124f,.023f,.08f,0xff76b4);
  }
  for(int i=0;i<3;i++) {
    float u=fmodf(t*.035f+i/3.f,1.f);
    float size=.035f*(1-u);
    cube(l,q,.1f*sinf(i+t*.14f),.15f*u,-.16f-u*.09f,size,size,size,glow);
  }
}
static void garden_visitors(Player *cam) {
  if (training || racing || storm()) return;
  Lens l=lens(cam);
  look_for_nests(l.eye);
  Player *p=self();
  bool offer=p->belt[p->slot]==BEAN && (s.mode==2 || p->inv[BEAN]);
  for(int i=0;i<roost.n;i++) {
    Perch a=roost.sites[i];
    V root=v(a.x+.5f,a.y,a.z+.5f),d=add(root,mul(l.eye,-1));
    float z=dot(l.forward,d);
    if (z<-.9f || z>min(farclip,WATCH_RADIUS) || dot(d,d)>WATCH_RADIUS*WATCH_RADIUS ||
        fabsf(dot(d,l.right))>view_span(z)*.83f+1.6f || fabsf(dot(d,l.up))>view_span(z)*.62f+2.1f) continue;
    float t=(s.tick%65536)+poseFraction-1+(a.seed%503);
    bool jay=a.kind==STUDY_JAY,glint=a.kind==STUDY_GLINT;
    V to=add(eyes(p),mul(root,-1));
    float range=dot(to,to),turn=t*(glint ? .063f : .084f);
    bool curious=jay && offer && range<49 && trace(add(root,v(0,.35f,0)),add(to,v(0,-.35f,0)),1,BODY_RAY).k<0;
    float lift=0,yaw;
    if (jay) {
      lift=curious ? 0 : limit((sinf(t*.045f)-.56f)*2.27f,0,1);
      if (!curious) lift=fmaxf(lift,limit((5-range)*.24f,0,1));
      yaw=curious ? atan2f(to.x,-to.z) : (a.seed%628)*.01f+.88f*sinf(.064f*t);
      root.y+=.005f+lift*1.3f;
    } else {
      float r=glint ? .147f : .186f;
      root=add(root,v(r*cosf(turn),.28f+(glint ? .62f : .29f)*(.5f+.5f*sinf(t*.124f)),r*sinf(turn)));
      yaw=turn+PI;
    }
    if (dist(root,l.eye)<.44f || (jay && root.y>H-1)) continue;
    Body bounds=jay ? (Body){.35f,0,.54f} : (Body){.19f,-.12f,.22f};
    if (actor_collision(root,bounds,NULL,NULL)) continue;
    subject_tag(a.kind);
    Joint j=upright(root,yaw);
    if (jay) dawnjay(l,j,t,lift,curious);
    else if (glint) lamplight_glint(l,j,t);
    else bellbee(l,j,t);
  }
  subject_tag(-1);
}
