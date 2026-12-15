#pragma once
// Slot 3 remains an ordinary three-HP grazer in older saves. Like the
// glowmoths, the protected guide uses higher HP values for shared progress.
enum { FERN=3, GROVE_X=54, GROVE_Y=21, TRAIL_HEAD=40, DIG_Z=32,
       WAITING_FERN=4, LEADING_FERN, FOUND_ORE };
static const float dig_stop=DIG_Z+2.05f;
static bool fern(int id) {
  return id==FERN && s.crit[id].kind==1 && s.crit[id].hp>=WAITING_FERN;
}
static bool bramble(int a) { return a>=CANE && a<=RIPE; }
static void grove(HomeSite *site) {
  // A terraced trail branches north off the west village road.
  for(int z=28;z<=63;z++) {
    int height=18+min(3,max(0,(56-z)/3));
    int width=z<=45 ? 7 : 1;
    for(int x=GROVE_X-width;x<=GROVE_X+width;x++) {
      int dx=abs(x-GROVE_X);
      site->height[x+z*HOME_SIDE]=height;
      for(int y=14;y<H;y++)
        home_put(site,x,y,z,y>=height ? AIR : y<height-2 ? ROCK : y==height-2 ? DIRT :
            !dx && z>=40 ? (z%4 ? BLOCK : TILES) : GRASS);
    }
    if (z==59 || z==51 || z==43) {
      home_put(site,GROVE_X-1,height,z,LOG);
      home_put(site,GROVE_X-1,height+1,z,LAMP);
    }
  }
  for(int side=-1;side<=1;side+=2) {
    for(int z=30;z<=44;z+=7) {
      int x=GROVE_X+side*(5+(int)(noise(z,side,site->state->seed)%2));
      for(int h=0;h<5;h++) home_put(site,x,GROVE_Y+h,z,LOG);
      for(int i=-2;i<=2;i++) for(int j=-2;j<=2;j++)
        for(int h=3;h<=6;h++) if (abs(i)+abs(j)+abs(h-4)<=3)
          home_put(site,x+i,GROVE_Y+h,z+j,h==3 && !i && !j ? LAMP : LEAF);
    }
    for(int z=34;z<=42;z+=4) home_put(site,GROVE_X+side*3,GROVE_Y,z,RIPE);
  }
  for(int x=GROVE_X-1;x<=GROVE_X+1;x++) {
    home_put(site,x,GROVE_Y-1,DIG_Z,COPPER);
    home_put(site,x,GROVE_Y,DIG_Z,MOUND);
  }
}
