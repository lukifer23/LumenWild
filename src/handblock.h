#pragma once
// Project the eight corners once. Perspective-correct 8x8 UVs let the
// palm show the same top grain, veins and cutouts as the placed block.
// Hand geometry shares the negative reciprocal-depth layer of the sleeve.
typedef struct { float x,y,z,u,v; } HandPoint;
static void hand_face(HandPoint a,HandPoint b,HandPoint c,int item,int side,int light) {
  float dx=b.x-a.x,dy=b.y-a.y,ex=c.x-a.x,ey=c.y-a.y;
  float area=dx*ey-dy*ex;
  if (area<.01f) return;
  int step=handStep==2 ? 2 : 1;
  int left=max(0,fl(fminf(a.x,fminf(b.x,c.x))));
  int right=min(SW-1,fl(fmaxf(a.x,fmaxf(b.x,c.x))));
  int top=max(0,fl(fminf(a.y,fminf(b.y,c.y))));
  int bottom=min(SH-1,fl(fmaxf(a.y,fmaxf(b.y,c.y))));
  left-=left%step;
  top-=top%step;
  float half=step*.5f;
  float iz=1/area,zu=(b.z-a.z)*iz,zv=(c.z-a.z)*iz;
  float uu=(b.u-a.u)*iz,uv=(c.u-a.u)*iz,vu=(b.v-a.v)*iz,vv=(c.v-a.v)*iz;
  for(int y=top;y<=bottom;y+=step) {
    float u=(left+half-a.x)*ey-(y+half-a.y)*ex;
    float v0=(y+half-a.y)*dx-(left+half-a.x)*dy;
    for(int x=left;x<=right;x+=step,u+=ey*step,v0-=dy*step) {
      if (u<-.001f || v0<-.001f || u+v0>area+.001f) continue;
      float z=a.z+zu*u+zv*v0;
      if (depth[y][x]<=-z) continue;
      float scale=8/z;
      int tx=min(7,max(0,(int)((a.u+uu*u+uv*v0)*scale)));
      int ty=min(7,max(0,(int)((a.v+vu*u+vv*v0)*scale)));
      if (item==GLASS && tx>0 && tx<7 && ty>0 && ty<7 && tx+ty!=7) continue;
      if (item==STEPS && tx!=1 && tx!=6 && ty%3) continue;
      D color=lit(tex[item][side][tx+8*ty],light);
      depth[y][x]=-z;
      pixels[y][x]=color;
      if (step==2) pixels[y+1][x]=pixels[y][x+1]=pixels[y+1][x+1]=color;
    }
  }
}
static void held_voxel(Joint prop,int item) {
  HandPoint vertex[8];
  for (int i=0;i<8;i++) {
    V q=local_point(prop,(i&1 ? 1 : -1)*.076f,(i&2 ? 1 : -1)*.076f,
                    (i&4 ? 1 : -1)*(item==STEPS ? .016f : .076f));
    if (q.z<.045f) return;
    float iz=1/q.z;
    vertex[i]=(HandPoint){160+195*q.x*iz,120-195*q.y*iz,iz,0,0};
  }
  static const U faces[][4]={{0,2,3,1},{4,5,7,6},{0,4,6,2},{1,3,7,5},{2,6,7,3},{0,1,5,4}};
  static const int light[]={243,222,198,222,287,152};
  for (int i=0;i<6;i++) {
    int side=i<2 ? 2 : i<4 ? 0 : 1;
    HandPoint q[4];
    for(int j=0;j<4;j++) {
      int n=faces[i][j];
      q[j]=vertex[n];
      q[j].u=(side==0 ? (n&4)!=0 : (n&1)!=0) ? q[j].z : 0;
      q[j].v=(side==1 ? (n&4)!=0 : (n&2)!=0) ? 0 : q[j].z;
    }
    int shade=(item==LAMP || item==STAR) ? 254 : light[i];
    hand_face(q[0],q[1],q[2],item,side,shade);
    hand_face(q[0],q[2],q[3],item,side,shade);
  }
}
// A loose seed, whole pie and a ladder should never share a silhouette.
static void hand_item(Lens l,Joint prop,int item) {
  if (item==BUSH || item==FRUIT) {
    for (int j=-1;j<=1;j++) {
      float x=.051f*j, y=j==0 ? .024f : -.026f;
      cube(l,prop,x,y,.01f*j,.072f,.074f,.068f,
           j==0 ? (item==BUSH ? 0xf66265 : 0xffce45) : tint[item]);
      cube(l,prop,x-.011f,y+.024f,-.025f+.01f*j,.02f,.017f,.026f,0xffe2b1);
    }
    cube(l,bank(prop,.34f),.052f,.067f,0,.092f,.026f,.043f,0x73ae4b);
    cube(l,bank(prop,-.57f),-.06f,.056f,0,.059f,.021f,.032f,0x4a8750);
  } else if (item==BEAN) {
    cube(l,prop,0,-.017f,0,.116f,.103f,.103f,0xa26a39);
    cube(l,prop,0,.002f,0,.127f,.024f,.117f,0x70442b);
    cube(l,prop,0,.053f,0,.086f,.052f,.08f,0xe8ac55);
    for (int j=-1;j<=1;j++)
      cube(l,bank(prop,-.47f*j),.044f*j,.07f,.011f*j,.033f,.053f,.029f,j ? GOLD : WHITE);
    cube(l,bank(prop,.6f),.04f,-.02f,-.056f,.039f,.025f,.01f,0x67d873);
  } else if (item==FOOD) {
    cube(l,prop,0,-.026f,0,.151f,.072f,.135f,0xae5939);
    cube(l,prop,0,.01f,0,.18f,.036f,.157f,0xf7bf64);
    cube(l,prop,0,.027f,0,.128f,.016f,.126f,0xce4f36);
    for (int i=-1;i<=1;i++) {
      cube(l,prop,0,.035f,i*.041f,.144f,.017f,.021f,0xffda86);
      cube(l,prop,i*.04f,.04f,0,.019f,.015f,.142f,0xf3ad4f);
    }
  } else {
    if (item!=STEPS) prop=pivot(prop,0,.002f,.003f,.33f);
    held_voxel(prop,item);
    if (item==LAMP) {
      cube(l,prop,0,.085f,0,.173f,.018f,.162f,0x743437);
      cube(l,prop,0,.094f,0,.101f,.011f,.09f,0xcd7232);
      for(int i=-1;i<=1;i+=2) cube(l,prop,.044f*i,.109f,0,.014f,.046f,.015f,0x8b513c);
      cube(l,prop,0,.128f,0,.101f,.017f,.015f,GOLD);
    }
  }
}
