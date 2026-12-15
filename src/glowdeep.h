#pragma once
// Two former roaming grazer slots hold the roosts on new islands. Older
// saves retain their grazers. The fourth HP marks a fed, protected moth.
enum { WEST_MOTH=4, EAST_MOTH=5, MOUTH=68, FORK_Z=43, FLOOR_Y=7 };
static int roost_x(int id) { return MOUTH+(id==WEST_MOTH ? -10 : 10); }
static bool bonded(const Mob *m) { return m->kind==MOTH && m->hp==4; }
static int glow_rank(void) { return bonded(s.crit+WEST_MOTH)+bonded(s.crit+EAST_MOTH); }
static bool glowdeep(void) { return s.crit[WEST_MOTH].kind==MOTH; }
static void carve_roosts(HomeSite *site,bool ore) {
  // Carve after natural shafts. A continuous tiled spine and four blocks
  // of headroom allow auto-step in both directions, even under a hill.
  for (int z=61;z>=FORK_Z;z--) {
    int y=max(FLOOR_Y,min(18,z-40));
    for (int x=MOUTH-1;x<=MOUTH+1;x++) {
      home_put(site,x,y-1,z,x==MOUTH ? TILES : BLOCK);
      for (int h=y;h<(z>=55 ? H : y+4);h++) home_put(site,x,h,z,AIR);
      if (z<55) home_put(site,x,y+4,z,CHAR);
    }
    if (z==59 || z==54 || z==49) {
      for (int side=-1;side<=1;side+=2) {
        int x=MOUTH+side*2;
        home_put(site,x,y,z,BLOCK);
        home_put(site,x,y+1,z,LAMP);
        home_put(site,x,y+2,z,AIR);
      }
    }
  }
  for (int side=-1;side<=1;side+=2) {
    int x=MOUTH+side*2;
    for (int y=18;y<=21;y++) home_put(site,x,y,58,y==20 ? LAMP : BLOCK);
  }
  for (int x=MOUTH-2;x<=MOUTH+2;x++) home_put(site,x,22,58,x==MOUTH ? STAR : TILES);
  for (int x=MOUTH-10;x<=MOUTH+10;x++) {
    for (int z=FORK_Z-1;z<=FORK_Z+1;z++) {
      home_put(site,x,FLOOR_Y-1,z,z==FORK_Z ? TILES : ROCK);
      for (int h=0;h<4;h++) home_put(site,x,FLOOR_Y+h,z,AIR);
      home_put(site,x,FLOOR_Y+4,z,CHAR);
    }
    if ((x-MOUTH)%4==0) home_put(site,x,FLOOR_Y+1,FORK_Z-2,LAMP);
  }
  for (int id=WEST_MOTH;id<=EAST_MOTH;id++) {
    int cx=roost_x(id);
    for (int dx=-5;dx<=5;dx++) for (int dz=-5;dz<=5;dz++) {
      int x=cx+dx,z=FORK_Z+dz,d=dx*dx+dz*dz;
      D r=noise(x,z,site->state->seed+319);
      if (d>17+(int)(r%8)) continue;
      int roof=FLOOR_Y+6-d/8;
      home_put(site,x,FLOOR_Y-1,z,d<3 ? JADE : !dz ? TILES : CHAR);
      for (int y=FLOOR_Y;y<roof;y++) home_put(site,x,y,z,AIR);
      home_put(site,x,roof,z,r%7 ? CHAR : STAR);
      if (d>=10 && abs(dz)>1 && r%3==0) {
        int h=1+(r>>8)%3;
        for (int j=0;j<h;j++) home_put(site,x,FLOOR_Y+j,z,j==h-1 ? STAR : COPPER);
      }
    }
    for (int dx=-1;dx<=1;dx++) {
      home_put(site,cx+dx,FLOOR_Y,FORK_Z+2,AIR);
      home_put(site,cx+dx,FLOOR_Y+1,FORK_Z+2,AIR);
      home_put(site,cx+dx,FLOOR_Y,FORK_Z+3,COPPER);
      home_put(site,cx+dx,FLOOR_Y+1,FORK_Z+3,AIR);
    }
    home_put(site,cx,FLOOR_Y,FORK_Z-2,AIR);
    home_put(site,cx,FLOOR_Y+1,FORK_Z-2,AIR);
    home_put(site,cx,FLOOR_Y,FORK_Z-3,STAR);
    home_put(site,cx,FLOOR_Y+1,FORK_Z-3,LAMP);
  }
  if(!ore) return;
  // Enough guaranteed ore for the drill, core and a shared vault.
  home_put(site,MOUTH,FLOOR_Y,FORK_Z-2,STAR);
  home_put(site,MOUTH-1,FLOOR_Y,FORK_Z-2,COPPER);
  home_put(site,MOUTH-1,FLOOR_Y+1,FORK_Z-2,AIR);
}
