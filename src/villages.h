#pragma once
// New islands only. The two villages share camp elevation and a walkable road.
static int village_x(int index) { return index<8 ? 43 : 85; }
static int lane_x(int index) { return village_x(index)+(index%2 ? 4 : -4); }
static void cottage(int x,int wall,int roof) {
  for(int i=-2;i<=2;i++) for(int z=57;z<=61;z++) {
    put(x+i,17,z,BOARD);
    bool corner=abs(i)==2 && (z==57 || z==61);
    if (abs(i)==2 || z==57 || z==61) {
      put(x+i,18,z,corner ? LOG : wall);
      put(x+i,19,z,corner ? LOG : z==61 || z==59 ? GLASS : wall);
    }
    if (z==57 || z==61)
      for(int h=20;h<22-abs(i);h++) put(x+i,h,z,wall);
  }
  for(int i=-3;i<=3;i++) for(int z=56;z<=62;z++)
    put(x+i,22-min(2,abs(i)),z,roof);
  put(x,18,61,DOOR);
  put(x,19,61,DOOR_TOP);
  put(x,20,61,LAMP);
  put(x-1,18,58,BED);
  put(x+1,18,58,SHELF);
  put(x+1,19,58,LAMP);
  put(x,18,58,OVEN);
}
static void villages(void) {
  for(int x=35;x<=93;x++) for(int z=56;z<=72;z++) {
    int d=min(abs(x-43),abs(x-85));
    // Keep a walkable verge on both sides, even over a deep valley.
    // A one-block bridge leaves no room to pass a grazing animal.
    // The level camp clearing already has room. Keep its cedar and ore.
    if (d>8 && (abs(x-64)<=3 || abs(z-64)>(abs(x-64)>6 ? 1 : 0))) continue;
    ground[x+z*W]=18;
    for(int y=14;y<H;y++)
      put(x,y,z,y<17 ? ROCK : y>17 ? AIR :
          z==64 || (d==4 && z<69) ? BLOCK : GRASS);
  }
  for(int id=6;id<=9;id++) {
    int x=lane_x(id), side=id%2 ? 1 : -1;
    cottage(x,id<8 ? BOARD : BLOCK,id<8 ? BRICK : TILES);
    for(int z=65;z<=70;z++) {
      put(x+side*2,17,z,SEA);
      put(x+side,17,z,DIRT);
      put(x+side,18,z,z%2 ? FRUIT : AIR);
      put(x+side*3,18,z,z%3 ? LEAF : BUSH);
    }
    put(x-side,18,66,OVEN);
    put(x-side,18,68,LOG);
    put(x-side,19,68,LAMP);
    for(int z=63;z<=65;z++) put(village_x(id),17,z,TILES);
  }
}
