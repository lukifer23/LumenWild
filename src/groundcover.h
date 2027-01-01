#pragma once
// Grass, flowers, ferns and shells on open natural ground. They belong to
// the picture alone: the island decides where they grow, nothing is saved
// or sent, and digging, building or paving a tile clears it at once.
enum { COVER_REACH=8, COVER_MAX=110 };
enum { TUFT, FLOWER, FERN_LEAF, DRY_TWIG, SHELL };
typedef struct { uint16_t x,z; U y,kind; D seed; } Cover;
static struct {
  Cover plant[COVER_MAX];
  int n,x,z,width;
  D revision,seed;
} meadow={.x=-1000};
static int cover_kind(int ground,D r,int style) {
  int n=r%100;
  if(ground==GRASS) {
    if(style==EMBERFALL) return n<13 ? TUFT : n<20 ? DRY_TWIG : -1;
    if(style==MIREFEN) return n<32 ? TUFT : n<46 ? FERN_LEAF : n<49 ? FLOWER : -1;
    if(style==WOOD) return n<17 ? TUFT : n<29 ? FERN_LEAF : n<32 ? FLOWER : -1;
    if(style==PINES) return n<20 ? TUFT : n<27 ? FERN_LEAF : n<30 ? FLOWER : -1;
    return n<25 ? TUFT : n<32 ? FLOWER : -1;
  }
  if(ground==ASH) return n<9 ? DRY_TWIG : -1;
  if(ground==PEAT) return n<20 ? TUFT : n<26 ? FERN_LEAF : -1;
  if(ground==SNOW) return n<6 ? DRY_TWIG : -1;
  if(ground==SAND) return n<5 ? SHELL : n<8 ? TUFT : -1;
  return -1;
}
static void look_for_cover(V eye) {
  int cx=fl(eye.x),cz=fl(eye.z);
  if(meadow.x==cx && meadow.z==cz && meadow.width==W && meadow.revision==terrainRevision &&
     meadow.seed==s.seed) return;
  meadow.x=cx;meadow.z=cz;meadow.width=W;meadow.revision=terrainRevision;meadow.seed=s.seed;
  meadow.n=0;
  for(int z=max(0,cz-COVER_REACH);z<=min(W-1,cz+COVER_REACH);z++)
    for(int x=max(0,cx-COVER_REACH);x<=min(W-1,cx+COVER_REACH);x++) {
      if((x-cx)*(x-cx)+(z-cz)*(z-cz)>COVER_REACH*COVER_REACH) continue;
      int y=skyline[x+z*W];
      if(y<1 || y>=H) continue;
      D r=noise(x,z,s.seed+771);
      int kind=cover_kind(at(x,y-1,z),r,textureStyle);
      if(kind<0 || meadow.n==COVER_MAX) continue;
      meadow.plant[meadow.n++]=(Cover){x,z,y,kind,hash(r)};
    }
}
typedef struct { Lens l; D haze; int day,light,fog; bool coarse; } Paint;
// Everything near the camera uses the terrain's 2 x 2 samples. Plants
// keep the same grain as the grass they stand in.
static void cover_dot(const Paint *c,float x,float y,float z,float wide,float tall,D ink) {
  int step=c->coarse ? 2 : 1;
  int w=max(step,(int)(wide*focal/z+.5f)),h=max(step,(int)(tall*focal/z+.5f));
  int x0=(int)(x-w*.5f+.5f),y0=(int)(y-h*.5f+.5f);
  if(step==2) { x0&=~1;y0&=~1;w=(w+1)&~1;h=(h+1)&~1; }
  int x1=min(SW,x0+w),y1=min(SH,y0+h);
  for(int v=max(0,y0);v<y1;v++) for(int u=max(0,x0);u<x1;u++) if(z<depth[v][u]) {
    pixels[v][u]=ink;
    depth[v][u]=z;
  }
}
static bool cover_point(const Paint *c,V q,float *x,float *y,float *z) {
  V d=add(q,mul(c->l.eye,-1));
  *z=dot(c->l.forward,d);
  if(*z<.45f) return false;
  *x=160+focal*dot(c->l.right,d)/ *z;
  *y=120-focal*dot(c->l.up,d)/ *z;
  return true;
}
static D cover_ink(const Paint *c,D ink,int gain) {
  return mix(lit(ink,c->light*gain>>8),c->haze,c->fog);
}
// A tapering blade from root to tip, darker where it meets the ground.
static void cover_blade(const Paint *c,V root,V tip,float wide,D low,D top) {
  float x0,y0,z0,x1,y1,z1;
  if(!cover_point(c,root,&x0,&y0,&z0) || !cover_point(c,tip,&x1,&y1,&z1)) return;
  if(fmaxf(y0,y1)<0 || fminf(y0,y1)>=SH || fmaxf(x0,x1)<-8 || fminf(x0,x1)>SW+8) return;
  int step=c->coarse ? 2 : 1;
  int n=max(1,(int)(fmaxf(fabsf(y1-y0),fabsf(x1-x0))/step+.5f));
  n=min(n,70);
  D a=cover_ink(c,low,210),b=cover_ink(c,top,272);
  for(int i=0;i<=n;i++) {
    float t=(float)i/n;
    cover_dot(c,x0+(x1-x0)*t,y0+(y1-y0)*t,z0+(z1-z0)*t,wide*(1-.65f*t),.01f,mix(a,b,(int)(t*256)));
  }
}
static void draw_cover(Player *cam) {
  if(finder || aloft(me)) return;
  V eye=eyes(cam);
  if(eye.y<12 || get(eye)==SEA) return;
  look_for_cover(eye);
  if(!meadow.n) return;
  Weather air=weather_at(eye,false);
  Paint c={.l=lens(cam),.haze=air.horizon,.day=air.day,.coarse=!hd};
  float clock=(s.tick%43200)+poseFraction-1;
  float gust=air.gale ? .13f : showers() ? .075f : .045f;
  for(int i=0;i<meadow.n;i++) {
    Cover q=meadow.plant[i];
    V root=v(q.x+.5f,q.y,q.z+.5f);
    V d=add(root,mul(eye,-1));
    float away=sqrtf(d.x*d.x+d.z*d.z),z=dot(c.l.forward,d);
    if(away>COVER_REACH || z<.2f || fabsf(dot(c.l.right,d))>view_span(z)*.83f+1 || fabsf(d.y)>9) continue;
    // Grow in over the last two blocks instead of popping at the edge.
    float size=limit((COVER_REACH-away)*.5f,0,1);
    if(size<.15f) continue;
    c.light=64+air.day*3/4;
    if(lampGroups && c.light<220) c.light=surface_light(c.light,root,1);
    if(lightCount && c.light<220) c.light=local_light(c.light,root,lightCount);
    c.fog=air.haze ? (int)(away*248/air.far) : (int)(away*away*215/(air.far*air.far));
    float wind=gust*sinf(clock*.071f+q.x*.7f+q.z*.43f);
    D r=q.seed;
    #define SPREAD(n) ((int)((r>>(n))&15)-7.5f)
    D low=textureStyle==WOOD ? 0x5c4624 : textureStyle==PINES ? 0x1f4f42 : 0x2b6230;
    D top=textureStyle==WOOD ? 0xe8c25a : textureStyle==PINES ? 0x79bd8c : 0xb4ea74;
    if(textureStyle==EMBERFALL) { low=0x4a3428;top=0xc79a50; }
    if(textureStyle==MIREFEN) { low=0x24402c;top=0x9cb45e; }
    switch(q.kind) {
      case TUFT: {
        if(at(q.x,q.y-1,q.z)==SAND) { low=0x8d8446;top=0xdcd483; }
        int blades=away<4.5f ? 6 : 4;
        for(int j=0;j<blades;j++) {
          D h=hash(r+j*97);
          float a=j*2.4f+(h&7)*.2f,out=.07f+((h>>4)&7)*.026f;
          float tall=size*(.26f+((h>>8)&7)*.034f);
          V p=v(root.x+out*cosf(a)+SPREAD(8)*.018f,root.y,root.z+out*sinf(a)+SPREAD(12)*.018f);
          cover_blade(&c,p,add(p,v(.08f*cosf(a)+wind,tall,.08f*sinf(a)+wind*.5f)),.05f,low,top);
        }
        break;
      }
      case FLOWER: {
        static const D petals[]={0xff8fb0,0xffd65c,0xf4f0ff,0x9fb4ff,0xff9a5a};
        D petal=petals[(r>>16)%LEN(petals)];
        for(int j=0;j<3;j++) {
          D h=hash(r+j*131);
          V p=v(root.x+((int)(h&15)-7.5f)*.036f,root.y,root.z+((int)((h>>4)&15)-7.5f)*.036f);
          V head=add(p,v(wind*1.2f,size*(.27f+((h>>8)&7)*.026f),wind*.6f));
          cover_blade(&c,p,head,.026f,low,top);
          float x,y,zz;
          if(!cover_point(&c,head,&x,&y,&zz)) continue;
          float px=focal/zz;
          D bright=cover_ink(&c,petal,270),shade=cover_ink(&c,petal,205);
          // Four petals around an eye, with the lower pair in shade.
          cover_dot(&c,x,y+.03f*px,zz,.085f*size,.066f*size,shade);
          cover_dot(&c,x-.048f*px*size,y,zz-.002f,.066f*size,.072f*size,bright);
          cover_dot(&c,x+.048f*px*size,y,zz-.002f,.066f*size,.072f*size,bright);
          cover_dot(&c,x,y-.03f*px,zz-.003f,.08f*size,.066f*size,bright);
          cover_dot(&c,x,y,zz-.01f,.043f*size,.043f*size,cover_ink(&c,petal==0xffd65c ? 0xb8622c : 0xffd65c,270));
        }
        break;
      }
      case FERN_LEAF: {
        if(textureStyle==WOOD) { low=0x6c3b26;top=0xd9813c; }
        for(int j=0;j<5;j++) {
          float a=j*1.257f+(r&15)*.1f;
          V mid=add(root,v(.15f*cosf(a)*size,.2f*size,.15f*sinf(a)*size));
          V tip=add(mid,v(.17f*cosf(a)*size+wind,-.05f*size,.17f*sinf(a)*size+wind*.5f));
          cover_blade(&c,root,mid,.05f,low,mix(low,top,150));
          cover_blade(&c,mid,tip,.075f,mix(low,top,150),top);
        }
        break;
      }
      case DRY_TWIG:
        for(int j=0;j<3;j++) {
          float a=j*2.1f+(r&15)*.2f;
          V tip=add(root,v(.13f*cosf(a)+wind*.4f,size*(.2f+j*.05f),.13f*sinf(a)));
          cover_blade(&c,root,tip,.03f,0x5b4651,0xb7a5a8);
        }
        break;
      case SHELL: {
        V p=add(root,v(SPREAD(0)*.04f,.03f,SPREAD(4)*.04f));
        D ink=(r>>20)&1 ? 0xffc9b8 : 0xfff0d8;
        float x,y,zz;
        if(!cover_point(&c,p,&x,&y,&zz)) break;
        float px=focal/zz;
        cover_dot(&c,x,y,zz,.11f*size,.05f*size,cover_ink(&c,ink,190));
        cover_dot(&c,x,y-.03f*px*size,zz-.002f,.075f*size,.04f*size,cover_ink(&c,ink,255));
        cover_dot(&c,x,y-.01f*px*size,zz-.004f,.02f*size,.05f*size,cover_ink(&c,0xd98a7a,240));
        break;
      }
    }
    #undef SPREAD
  }
}
// A soft round shadow on whatever floor lies below a body. Recover each
// sample's position from its depth, so the shadow wraps over ledges and
// never lands on a wall, a passing friend or the water surface.
static void ground_shadow(const Lens *l,V body,float radius) {
  V d=add(body,mul(l->eye,-1));
  if(dot(d,d)>196 || dot(l->forward,d)<-radius) return;
  int x=fl(body.x),z=fl(body.z),y=fl(body.y+.05f),drop=0;
  while(drop<4 && !solid(at(x,y-1,z))) { y--;drop++; }
  if(drop==4 || at(x,y-1,z)==SEA) return;
  float floor=y,height=fmaxf(0,body.y-floor);
  radius*=1+.16f*height;
  int power=(int)(116*limit(1-height*.27f,0,1));
  if(power<12) return;
  float x0=SW,y0=SH,x1=0,y1=0;
  for(int i=0;i<4;i++) {
    V q=add(v(body.x+(i&1 ? radius : -radius),floor,body.z+(i&2 ? radius : -radius)),mul(l->eye,-1));
    float f=fmaxf(.2f,dot(l->forward,q));
    float a=160+focal*dot(l->right,q)/f,b=120-focal*dot(l->up,q)/f;
    x0=fminf(x0,a);x1=fmaxf(x1,a);y0=fminf(y0,b);y1=fmaxf(y1,b);
  }
  int step=hd ? 1 : 2;
  int left=(int)limit(x0,0,SW)&~1,right=(int)limit(x1+2,0,SW),low=(int)limit(y0,0,SH)&~1,high=(int)limit(y1+2,0,SH);
  float rr=1/(radius*radius);
  for(int j=low;j<high;j+=step) {
    V row=add(l->forward,mul(l->up,(120-j)/focal));
    for(int i=left;i<right;i+=step) {
      float t=depth[j][i];
      if(t>=farclip) continue;
      float side=(i-160)/focal;
      if(fabsf(l->eye.y+t*(row.y+side*l->right.y)-floor)>.035f+.004f*t) continue;
      float dx=l->eye.x+t*(row.x+side*l->right.x)-body.x,dz=l->eye.z+t*(row.z+side*l->right.z)-body.z;
      float far=(dx*dx+dz*dz)*rr;
      if(far>=1) continue;
      // Each pixel keeps its own texel. One that belongs to something
      // nearer or farther than this floor is left alone.
      int shade=256-(int)(power*(1-far*far));
      for(int v=j;v<j+step;v++) for(int u=i;u<i+step;u++)
        if(fabsf(depth[v][u]-t)<.05f) pixels[v][u]=lit(pixels[v][u],shade);
    }
  }
}
static void cast_shadows(Player *cam) {
  V eye=eyes(cam);
  if(finder || get(eye)==SEA) return;
  Lens l=lens(cam);
  for(int i=0;i<M;i++) {
    Mob *m=s.crit+i;
    if(!visible_mob(m)) continue;
    ground_shadow(&l,m->pos,guardian_id(i) ? 1.15f : m->kind==1 ? .52f : .42f);
  }
  for(int i=0;i<N;i++) if(present_player(i) && (i!=me || dist(eye,add(s.p[i].pos,v(0,1.57f,0)))>.8f))
    ground_shadow(&l,s.p[i].pos,.42f);
}
