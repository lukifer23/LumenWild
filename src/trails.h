#pragma once
// Stone causeways on land, timber spans over inlets. Leave the shrine
// platforms intact. Only generation calls this, never loading a save.
static void pave(HomeSite *site,int x,int z,int h,int lampX,int lampZ) {
  for(int side=-1;side<=1;side++) {
    int u=x+side*abs(lampX), w=z+side*abs(lampZ);
    int floor=site->height[u+w*HOME_SIDE];
    for(int y=h;y<H;y++) home_put(site,u,y,w,AIR);
    bool water=floor<=15;
    if (!water || (z+x)%5==0)
      for(int y=h-2;y>=floor-1;y--) home_put(site,u,y,w,water ? LOG : ROCK);
    home_put(site,u,h-1,w,water ? BOARD : side ? BLOCK : TILES);
  }
}
static void seal_roads(HomeSite *site) {
  for(int i=0;i<4;i++) {
    int x=px[i], end=pz[i], side=x<64 ? -1 : 1, dir=end<64 ? -1 : 1;
    if(dir<0)
      for(int u=64+side*30;u!=x+side;u+=side) pave(site,u,64,18,0,1);
    int h=18, goal=site->height[x+end*HOME_SIDE];
    for(int z=64+2*dir;z!=end-3*dir;z+=dir) {
      int remaining=abs(end-z)-3;
      int terrain=max(16,site->height[x+z*HOME_SIDE]);
      int target=max(goal-remaining,min(goal+remaining,terrain));
      h+= (target>h)-(target<h);
      pave(site,x,z,h,1,0);
      if ((abs(z-64)-2)%7==0) {
        home_put(site,x+side,h,z,LOG);
        home_put(site,x+side,h+1,z,LAMP);
      }
    }
  }
}
