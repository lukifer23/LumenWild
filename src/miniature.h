#pragma once
// A common view for the workshop, rewards and personal drawings. Give
// the front face twice the width of the side, so one-block doorways,
// ladders and windows stay legible. All three faces use the island art.
static void miniature_block(int x,int y,int k,int tile,int shade,int ways) {
  int a=k/3,b=max(2,2*k/3),den=2*b+a;
  for (int j=-k;j<2*k;j++) {
    int lip=j<0 ? (k/2-j*b)/k : (j*a+k)/(2*k);
    int back=b+a-((j<k) ? ((k-j)*a+k)/(2*k) : ((j-k)*b+k/2)/k);
    int u=j<0 ? (-j*8-1)/k : j*4/k;
    // Front and left sides. Leave the space between glass rails open
    // enough to see the clock or furnishings beyond.
    for(int h=0;h<2*b;h++) {
      int v=h*4/b;
      D *out=&pixels[y-lip+h][x+j];
      D c=tex[tile][j<0 ? 2 : 0][v*8+u];
      if (tile==LAMP) c=lit(c,340);
      else if (!h || h==2*b-1 || j==-k || !j) c=lit(c,183);
      else if (j<0) c=lit(c,196);
      if (tile!=LAMP && (shade & (j<0 ? 1 : 2))) c=lit(c,145);
      if (tile==GLASS && u && u<7 && v && v<7) c=mix(*out,c,108);
      *out=c;
    }
    for(int r=lip;r<back;r++) {
      int tx=min(7,max(0,(k*r+b*j)*8/(k*den)));
      int tz=min(7,max(0,(2*k*r-a*j)*8/(k*den)));
      D c=rail(tile) ? railTops[tile-RAIL][ways][tx+8*tz] : tex[tile][1][tx+8*tz];
      if (tile==GLASS) c=mix(pixels[y-1-r][x+j],c,184);
      if (r==lip || r==back-1) c=mix(c,tile==GLASS ? WHITE : GOLD,65);
      pixels[y-1-r][x+j]=c;
    }
  }
}
static void miniature(const Blueprint *b,int face,bool personal,int cx,int cy,int width,int height) {
  if (!b->n) return;
  int x[PLAN_CELLS],z[PLAN_CELLS],order[PLAN_CELLS],depthKey[PLAN_CELLS];
  for(int i=0;i<b->n;i++) {
    x[i]=b->parts[i].x;
    z[i]=b->parts[i].z;
    if (personal) {
      if(face&4) x[i]=-x[i];
      // Captures use map coordinates (south is positive Z). Plans
      // use traveler coordinates (forward is positive Z).
      z[i]=-z[i];
    }
    turn_plan(x+i,z+i,4-(face&3));
    depthKey[i]=16*(x[i]+2*z[i])-b->parts[i].y;
    int j=i;
    while(j && depthKey[order[j-1]]<depthKey[i]) {
      order[j]=order[j-1];
      j--;
    }
    order[j]=i;
  }
  // Shade recesses and inner walls without darkening an open door.
  // Derive the two facades from the nearest walls at each height.
  U shade[PLAN_CELLS]={0},joins[PLAN_CELLS]={0};
  for(int i=0;i<b->n;i++) for(int j=0;j<b->n;j++) {
    if (b->parts[i].y!=b->parts[j].y || b->parts[j].block==GLASS) continue;
    if(rail(b->parts[i].block) && rail(b->parts[j].block))
      for(int d=0;d<4;d++)
        if(x[j]-x[i]==railX[d] && z[j]-z[i]==railZ[d]) joins[i]|=1<<d;
    if (x[j]<x[i] && z[j]==z[i]) shade[i]|=1;
    if (z[j]<z[i] && x[j]==x[i]) shade[i]|=2;
  }
  // Project the near top corner. Include full extents and the floor
  // shadow in the fit even for a rotated 8 x 8 x 8 personal plan.
  for(int k=20;k>=3;k--) {
    int rise=k/3,slope=max(2,2*k/3);
    int x0=9999,y0=9999,x1=-9999,y1=-9999;
    for(int i=0;i<b->n;i++) {
      int u=k*(2*x[i]-z[i]),v=-rise*x[i]-slope*(z[i]+2*b->parts[i].y);
      x0=min(x0,u-k);x1=max(x1,u+2*k);
      y0=min(y0,v-rise-slope);y1=max(y1,v+2*slope);
    }
    if (x1-x0>width || y1-y0+3>height) continue;
    int ox=cx-(x0+x1)/2,oy=cy-(y0+y1+3)/2;
    for(int i=0;i<b->n;i++) {
      int u=ox+k*(2*x[i]-z[i]),v=oy-rise*x[i]-slope*(z[i]+2*b->parts[i].y);
      x[i]=u;z[i]=v;
      if (!b->parts[i].y) {
        for(int j=-k;j<2*k;j++) {
          int lip=j<0 ? (k/2-j*slope)/k : (j*rise+k)/(2*k);
          box(u+j,v+2*slope-lip,1,3,0x061023);
        }
      }
    }
    for(int j=0;j<b->n;j++) {
      int i=order[j];
      miniature_block(x[i],z[i],k,face_light(b->parts[i].block,face),shade[i],joins[i] ? joins[i] : face&1 ? 10 : 5);
    }
    return;
  }
}
static void plan_diorama(const Blueprint *b,int angle) {
  miniature(b,angle,false,219,93,158,77);
}
