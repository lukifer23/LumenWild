#pragma once
// The two villages share camp elevation and a walkable road.
static int village_x(int index) { return index<8 ? 43 : 85; }
static int lane_x(int index) { return village_x(index)+(index%2 ? 4 : -4); }
static void cottage(HomeSite *site,int x,int wall,int roof) {
  for(int i=-2;i<=2;i++) for(int z=57;z<=61;z++) {
    home_put(site,x+i,17,z,BOARD);
    bool corner=abs(i)==2 && (z==57 || z==61);
    if (abs(i)==2 || z==57 || z==61) {
      home_put(site,x+i,18,z,corner ? LOG : wall);
      home_put(site,x+i,19,z,corner ? LOG : z==61 || z==59 ? GLASS : wall);
    }
    if (z==57 || z==61)
      for(int h=20;h<22-abs(i);h++) home_put(site,x+i,h,z,wall);
  }
  for(int i=-3;i<=3;i++) for(int z=56;z<=62;z++)
    home_put(site,x+i,22-min(2,abs(i)),z,roof);
  home_put(site,x,18,61,DOOR);
  home_put(site,x,19,61,DOOR_TOP);
  home_put(site,x,20,61,LAMP);
  home_put(site,x-1,18,58,BED);
  home_put(site,x+1,18,58,SHELF);
  home_put(site,x+1,19,58,LAMP);
  home_put(site,x,18,58,OVEN);
}
static void villages(HomeSite *site,bool verge) {
  for(int x=35;x<=93;x++) for(int z=56;z<=72;z++) {
    int d=min(abs(x-43),abs(x-85));
    // Keep a walkable verge on both sides, even over a deep valley.
    // A one-block bridge leaves no room to pass a grazing animal.
    // The level camp clearing already has room. Keep its cedar and ore.
    if (d>8 && (abs(x-64)<=3 || abs(z-64)>(verge && abs(x-64)>6 ? 1 : 0))) continue;
    site->height[x+z*HOME_SIDE]=18;
    for(int y=14;y<H;y++)
      home_put(site,x,y,z,y<17 ? ROCK : y>17 ? AIR :
          z==64 || (d==4 && z<69) ? BLOCK : GRASS);
  }
  for(int id=6;id<=9;id++) {
    int x=lane_x(id), side=id%2 ? 1 : -1;
    cottage(site,x,id<8 ? BOARD : BLOCK,id<8 ? BRICK : TILES);
    for(int z=65;z<=70;z++) {
      home_put(site,x+side*2,17,z,SEA);
      home_put(site,x+side,17,z,DIRT);
      home_put(site,x+side,18,z,z%2 ? FRUIT : AIR);
      home_put(site,x+side*3,18,z,z%3 ? LEAF : BUSH);
    }
    home_put(site,x-side,18,66,OVEN);
    home_put(site,x-side,18,68,LOG);
    home_put(site,x-side,19,68,LAMP);
    for(int z=63;z<=65;z++) home_put(site,village_x(id),17,z,TILES);
  }
}
