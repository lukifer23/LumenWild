#pragma once
// No work above the Salt Mine roof or the shallowest skiff channel.
// Three walls and a landing separate each inset floor from open rock.
// All coordinates here are shore-local. The chamber walls, stairs and
// empty headroom are one protected volume, including during co-op.
static bool moon_span(int u,int y,int d) {
  return y>=5 && ((d>=105 && d<=108 && abs(u-64)<=2 && y<=13) ||
                  (d>=108 && d<=119 && u>=50 && u<=78 && y<=10));
}
static bool inside_hollow(const State *t,int k) {
  if (!t->hollow.built || k<0) return false;
  int x=k&255,z=(k>>8)&255,i=shore_id(x,z);
  return i>=0 && moon_span(shore_u(i,x,z),k>>16,shore_d(i,x,z));
}
static int moon_arch(int u,int y,int d) {
  if (y==8 && d%2==1 && (u%5==0 || u%5==3)) return MOON_LAMP;
  return y==6 || y==9 || u%5==2 ? MOON_RIM : MOON_WALL;
}
static int moon_block(const State *t,int i,int u,int y,int d) {
  if (d<=108 && abs(u-64)<=2) {
    int h=8-(d-105);
    if (y<h) return MOON_WALL;
    if (y==h || y>=h+5) return abs(u-64)==1 ? MOON_RIM : MOON_WALL;
    if (abs(u-64)==2) return y==h+2 && d%2 ? MOON_LAMP : MOON_RIM;
    return AIR;
  }
  if (d==108 || u==50 || u==78) return moon_arch(u,y,d);
  if (d<=110) {
    if (y==10) return u%5==4 && d==110 ? MOON_LAMP : MOON_WALL;
    if (y==5) return u%10==4 ? MOON_RIM : MOON_WALL;
    return AIR;
  }
  int id=moon_room(i,u,d);
  if (id<0) return moon_arch(u,y,d);
  int edge=abs(u-moon_center(id));
  if (d==111 && edge>1) return edge==2 && y==8 ? MOON_LAMP : moon_arch(u,y,d);
  if (d==119) {
    if (y==8 && edge==0) return MOON_LAMP;
    return edge+abs(y-8)==2 ? MOON_RIM : MOON_WALL;
  }
  if (y==10) {
    if (d==115 && edge==0) return MOON_LAMP;
    return edge==3 || d==112 || d==118 ? MOON_RIM : MOON_WALL;
  }
  if (d==111) return y==5 ? MOON_RIM : AIR;
  int p=moon_local(moon_cell(id,u,d),moon_mirror(t,id));
  char b=moonMaps[id].floor[p];
  if (y>5) return AIR;
  return b=='N' ? MOON_STAR : b=='1' || b=='2' ? MOON_FLOWER :
         b=='#' ? MOON_STOP : MOON_PATH;
}
static int moon_index(int i,int u,int y,int d) {
  return shore_x(i,u,d)+WIDE_SIDE*(shore_z(i,u,d)+WIDE_SIDE*y);
}
static void carve_hollows(State *t,U *data) {
  t->hollow=(Hollows){.built=1};
  for (int j=0;j<MOON_BOARDS;j++) t->hollow.game[j].cell=moonMaps[j].start;
  for (int i=0;i<SHORES;i++) for (int d=105;d<=119;d++) for (int u=50;u<=78;u++)
    for(int y=5;y<=13;y++) if(moon_span(u,y,d))
      data[moon_index(i,u,y,d)]=moon_block(t,i,u,y,d);
}
