// Checks corner shading, ground cover and shadows against the world itself.
#define main game_main
#include "main.c"
#undef main
static bool blocks(int x,int y,int z) {
  int m=at(x,y,z);
  return inside(x,y,z) && m!=AIR && m!=SEA && !(optics[m]&(CUTOUT|FULLBRIGHT));
}
static void corners(void) {
  FaceLight even={{256,256},{256,256}};
  int seen=0,shaded=0,tunnels=0;
  for(int n=0;n<400000;n++) {
    int x=1+hash(n)%(W-2),y=1+hash(n+7)%(H-3),z=1+hash(n+19)%(W-2),side=hash(n+31)%3,sign=hash(n+43)%2 ? 1 : -1;
    if(!blocks(x,y,z)) continue;
    // Axis 0 lies along the texture, axis 1 down it.
    int ox=x+(side==0)*sign,oy=y+(side==1)*sign,oz=z+(side==2)*sign;
    if(blocks(ox,oy,oz)) continue;
    int ax=side!=0,az=side==0,bz=side==1,by=side==1 ? 0 : -1;
    int mask=0,bit=0;
    static const int order[][2]={{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{1,-1},{-1,1},{1,1}};
    for(;bit<8;bit++) {
      int a=order[bit][0],b=order[bit][1];
      if(blocks(ox+a*ax,oy+b*by,oz+a*az+b*bz)) mask|=1<<bit;
    }
    Hit h={picture_cell(x,y,z),picture_cell(ox,oy,oz),side,3};
    int texel=hash(n+57)%64;
    FaceMask last={-1,0,0};
    int got=shade_face(200,&even,&last,h,texel);
    assert(last.mask==mask);
    // Upright faces below Y14 use the fixed tunnel light, not the sun.
    int base=y>=14 || side==1 ? 200 : 200*(side==0 ? 226 : 240)>>8;
    assert(got==(mask ? base*cornerShade[mask][texel]>>8 : base));
    assert(2*got>=base && got<=base);
    if(base<200) tunnels++;
    assert(shade_face(200,&even,&last,h,texel)==got);
    seen++;
    if(mask) shaded++;
  }
  assert(seen>1500 && shaded>300 && tunnels>300);
  for(int i=0;i<64;i++) assert(cornerShade[0][i]==255);
  printf("PASS %d faces match their eight neighbours, %d with shade\n",seen,shaded);
}
static D picture(void) { return digest((U *)pixels,sizeof pixels); }
static void plants(void) {
  for(int i=0;i<4;i++) {
    generate(1701+i,1);
    openpage(PLAY);
    textures();
    D land=digest(world,SZ),state=digest((U *)&s,sizeof s);
    int grown=0,found=-1;
    for(int z=24;z<104;z+=8) for(int x=24;x<104;x+=8) {
      self()->pos=v(x+.5f,top(x,z),z+.5f);
      look_for_cover(eyes(self()));
      assert(meadow.n<=COVER_MAX);
      for(int j=0;j<meadow.n;j++) {
        Cover q=meadow.plant[j];
        assert(at(q.x,q.y,q.z)==AIR && solid(at(q.x,q.y-1,q.z)));
        if(found<0 && q.kind==TUFT) found=idx(q.x,q.y,q.z);
      }
      grown+=meadow.n;
    }
    assert(grown>200 && found>=0);
    self()->pos=v(64.5f,18,70.5f);
    self()->pos=v(found%W+.5f,found/(W*W),found/W%W+2.5f);
    look_for_cover(eyes(self()));
    int before=meadow.n;
    nc=0;
    assert(change(found,BOARD));
    look_for_cover(eyes(self()));
    for(int j=0;j<meadow.n;j++) assert(meadow.plant[j].x!=found%W || meadow.plant[j].z!=found/W%W);
    assert(meadow.n==before-1);
    assert(change(found,AIR));
    generate(1701+i,1);
    assert(land==digest(world,SZ) && state==digest((U *)&s,sizeof s));
    paint();
    assert(land==digest(world,SZ));
  }
  puts("PASS four land styles, cover clears under a build and never edits the island");
}
static void shadows(void) {
  generate(1701,1);
  openpage(PLAY);
  textures();
  for(int z=50;z<60;z++) for(int x=40;x<50;x++) for(int y=30;y<40;y++) put(x,y,z,y==30 || z==50 ? BOARD : AIR);
  Player *p=self();
  p->pos=v(45.5f,31,57.5f);p->yaw=0;p->pitch=-.35f;
  for(int i=0;i<M;i++) s.crit[i].pos=v(5,40,5);
  paint();
  static D clear[SH][SW];
  static float z0[SH][SW];
  view(p);
  memcpy(clear,pixels,sizeof clear);memcpy(z0,depth,sizeof z0);
  Lens l=lens(p);
  ground_shadow(&l,v(45.5f,31,53.5f),.5f);
  int darker=0;
  V o=eyes(p);
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) {
    assert(depth[y][x]==z0[y][x]);
    if(pixels[y][x]==clear[y][x]) continue;
    darker++;
    V d=add(l.forward,add(mul(l.right,((x&~1)-160)/focal),mul(l.up,(120-(y&~1))/focal)));
    V q=add(o,mul(d,depth[y][x]));
    assert(fabsf(q.y-31)<.06f && hypotf(q.x-45.5f,q.z-53.5f)<.55f);
    assert((pixels[y][x]&0xff)<=(clear[y][x]&0xff));
  }
  assert(darker>60);
  memcpy(pixels,clear,sizeof clear);
  ground_shadow(&l,v(45.5f,35.5f,53.5f),.5f);
  assert(!memcmp(pixels,clear,sizeof clear));
  puts("PASS shadows stay on the floor below a body and fade with height");
}
static void threads(void) {
  for(int i=0;i<12;i++) {
    generate(1701+i%4,1);
    openpage(PLAY);
    self()->pos=v(40+4*i+.5f,top(40+4*i,72),72.5f);
    self()->yaw=i*.55f;self()->pitch=-.3f;s.tick=1100+i*800;hd=i%3==0;
    SDL_Thread *kept=worker;
    worker=NULL;paint();
    D one=picture();
    worker=kept;paint();
    assert(picture()==one);
    paint();
    assert(picture()==one);
  }
  hd=0;
  puts("PASS one and two terrain threads agree, moving and at rest");
}
int main(void) {
  assert(!SDL_Init(0));
  generate(1701,1);
  textures();
  prepare_landscape();
  corners();
  generate(1704,1);prepare_landscape();corners();
  plants();
  shadows();
  start_worker();
  assert(worker);
  threads();
  stop_worker();
  return 0;
}
