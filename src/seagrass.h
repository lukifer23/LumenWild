#pragma once
// Root soft seagrass on exposed sand. A two-cell lattice picks one
// natural patch in each square. Only the actual wet cell is decorated.
static int grass_root(int c,int x,int z) {
  int y=pool_top(c);
  if(at(x,y,z)!=SEA) return 0;
  for(int h=1;h<=POOL_HIGH;h++) {
    int a=at(x,y-h,z);
    if(a!=SEA) return a==SAND ? y-h+1 : 0;
  }
  return 0;
}
static void cove_grass(Lens l,int c,float t) {
  int cx=fl(l.eye.x)&~1,cz=fl(l.eye.z)&~1;
  int light=88+fl(159*sun());
  for(int i=cx-8;i<=cx+8;i+=2) for(int j=cz-8;j<=cz+8;j+=2) {
    D key=noise(i,j,s.seed^0x63766f35u);
    if(key%7==0) continue;
    int x=i+(key&1),z=j+((key>>1)&1);
    V base=v(x+.5f,pool_top(c),z+.5f);
    if(!in_cove(c,base,0)) continue;
    int y=grass_root(c,x,z);
    if(!y) continue;
    base.y=y;
    V heart=add(base,v(0,.33f,0));
    if(!fish_visible(l,heart,7.35f)) continue;
    float d=dist(l.eye,heart);
    if(d<.52f) continue;
    int shade=light*fl(limit(398-d*34,120,256))/256;
    float beat=t*.078f+(key%971)*.053f;
    Joint root=upright(base,((key>>5)&31)*.19635f);
    D stem=lit(key&16 ? 0x2cab79 : 0x198d7f,shade);
    D tip=lit(key&16 ? 0xa7ed7e : 0x60efd2,shade);
    int count=d<4.8f ? 3 : 2;
    actorStep=!hd ? 2 : 0;
    for(int n=0;n<count;n++) {
      float h=.36f+.072f*((key>>(5*n+9))&7);
      float side=n==0 ? -1 : n==1 ? 1 : 0;
      Joint blade=bank(pivot(root,side*.15f,0,n==2 ? .08f : -.07f,.07f*sinf(beat)),
                       -.16f*side+.13f*sinf(beat+n*.21f));
      float len=h*.58f;
      cube(l,blade,0,len*.5f,0,.083f,len,.052f,stem);
      Joint top=bank(blade,.21f*sinf(beat-.5f));
      top.pos=local_point(blade,0,len,0);
      cube(l,top,0,(h-len)*.5f,0,.058f,h-len+.019f,.04f,tip);
      if(n==2 && (key&32)) {
        D flower=light<164 ? lit(0x83f6ff,210+fl(39*sinf(.6f*beat))) :
                 lit(key&4 ? 0xff9f70 : 0xffcf89,shade);
        cube(l,top,0,h-len,0,.111f,.098f,.111f,flower);
        cube(l,top,.012f,h-len+.045f,-.033f,.056f,.052f,.056f,0xfff8b4);
      }
    }
    actorStep=0;
  }
}
