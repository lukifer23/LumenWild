#pragma once
// A shallow mangrove shelf gives way to a deeper reef east of the jetty.
static void lagoon(HomeSite *site) {
  site->state->lagoon=1;
  // Bridge the two transition columns where the camp terrace can drop.
  for (int z=71;z<=72;z++) {
    for (int y=17;y<H;y++) home_put(site,64,y,z,y==17 ? BOARD : AIR);
    site->height[64+z*HOME_SIDE]=18;
  }
  for (int z=73;z<=104;z++) for (int x=45;x<=83;x++) {
    int dx=x-64,dz=z-89;
    D r=noise(x,z,site->state->seed+428);
    int d=dx*dx+dz*dz*2;
    if (d>361 && !(abs(dx)<=2 && z<=80)) continue;
    bool jetty=abs(dx)<=1 && z<=83;
    int bottom=d>280 ? 17 : d>231 ? 16 : dx < -5 ? 15 : 11+(int)(r%2);
    if (jetty) bottom=17;
    for (int y=bottom-1;y<H;y++)
      home_put(site,x,y,z,y<bottom ? ROCK : y==bottom ? (jetty ? BOARD : SAND) : y<18 ? SEA : AIR);
    site->height[x+z*HOME_SIDE]=bottom+1;
    if (dx>=4 && d<215 && r%5==0) {
      int h=1+(r>>6)%3;
      for (int i=1;i<=h;i++) home_put(site,x,bottom+i,z,i==h && r%3==0 ? STAR : ROSE);
    }
  }
  for (int i=0;i<5;i++) {
    int x=51+i%2*4,z=83+i*3;
    for (int y=15;y<=21;y++) home_put(site,x,y,z,LOG);
    for (int j=-1;j<=1;j+=2) {
      for (int y=16;y<=18;y++) home_put(site,x+j,y,z+j,LOG);
      home_put(site,x+j,19,z,LOG);
    }
    for (int a=-3;a<=3;a++) for (int b=-3;b<=3;b++) {
      int radius=a*a+b*b;
      if (radius>10) continue;
      home_put(site,x+a,21,z+b,LEAF);
      if (radius<6) home_put(site,x+a,22,z+b,LEAF);
      if (radius>=6 && noise(x+a,z+b,site->state->seed)%4==0) home_put(site,x+a,20,z+b,LEAF);
    }
  }
  for (int z=76;z<=82;z+=6) for (int side=-1;side<=1;side+=2) {
    for (int y=15;y<=18;y++) home_put(site,64+side,y,z,LOG);
    home_put(site,64+side,19,z,LAMP);
  }
  home_put(site,63,18,79,OVEN);
  // A submerged mosaic arch and a recoverable jadite cache.
  for (int x=62;x<=66;x++) {
    home_put(site,x,16,92,TILES);
    if (x==62 || x==66) {
      for (int y=12;y<16;y++) home_put(site,x,y,92,BLOCK);
      home_put(site,x,15,91,LAMP);
    }
  }
  home_put(site,64,12,94,SAND);
  home_put(site,64,13,94,JADE);
}
