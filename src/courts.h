#pragma once
// Each court extends away from the road. Local +z is always beyond the altar.
enum { FROST, ECHO, PEARL, WEIR };
static const char *courts[]={"FROST SPIRE","ECHO HALL","PEARL WELL","CEDAR WEIR"};
static const char *boons[]={"SAFE FALLS","FASTER MINING","DOUBLE AIR","EXTRA FRUIT"};
static const char *trials[]={"CLIMB THE ICE STAIRS","RING 1 THEN 2 THEN 3",
  "B DIVE TO THE PINK BELL","PLANK ALL 3 BLUE TILES"};
static int outward(int i) { return i<2 ? -1 : 1; }
static int court_cell(int i,int x,int y,int z) {
  return idx(px[i]+x,s.court[i]+y,pz[i]+outward(i)*z);
}
static int court_at(int x,int z) {
  for (int i=0;i<4;i++)
    if (s.court[i] && abs(px[i]-x)<=6 && abs(pz[i]-z)<=13) return i;
  return -1;
}
static bool boon(int i) {
  return s.court[i] && world[court_cell(i,0,0,0)]!=RELIC;
}
// Echo notes carry their own pips. Their positions vary with the island seed.
static int note_x(int n) {
  D r=hash(s.seed+883);
  return 3*(int)(((r%3)+((r&8) ? 2 : 1)*(n-1))%3)-3;
}
static int bell(int i,int n) {
  switch(i) {
  case FROST: return court_cell(i,0,7,10);
  case ECHO: return court_cell(i,note_x(n),1,6);
  case PEARL: return court_cell(i,0,-6,6);
  default: return court_cell(i,0,0,8);
  }
}
static int bells_lit(int i) {
  int n=0;
  while (n<(i==ECHO ? 3 : 1) && world[bell(i,n+1)]==AWAKENED) n++;
  return n;
}
static bool locked_court(int i) {
  return i>=0 && s.court[i] && s.mode!=2 && bells_lit(i)<(i==ECHO ? 3 : 1);
}
static int deck_count(void) {
  int n=0;
  for (int z=4;z<=6;z++) n+=world[court_cell(WEIR,0,-1,z)]==BOARD;
  return n;
}
static void lay(int i,int x,int y,int z,int m) {
  put(px[i]+x,s.court[i]+y,pz[i]+outward(i)*z,m);
}
static void build_court(int i) {
  int h=s.court[i]=ground[px[i]+pz[i]*W];
  int stone[]={ICE,BRICK,JADE,LOG},trim[]={SNOW,GLASS,ROSE,LEAF};
  int end=i==FROST ? 12 : 10;
  for (int z=1;z<=end;z++) for (int x=-5;x<=5;x++) {
    if (z<=3 && abs(x)<=3) continue;
    for (int y=1-h;y<H-h;y++)
      lay(i,x,y,z,y<-1 ? ROCK : y==-1 ? (abs(x)==5 || z==end ? stone[i] :
           !x ? TILES : i==FROST ? SNOW : i==WEIR ? BOARD : BLOCK) : AIR);
  }
  // Buttresses and hanging lights face the approach.
  for (int side=-1;side<=1;side+=2) {
    for (int z=2;z<=end;z+=4) {
      int height=i==FROST ? z/2+4 : i==ECHO ? 5 : 3;
      for (int y=0;y<height;y++) lay(i,4*side,y,z,y==height-1 ? LAMP : stone[i]);
      for (int x=3;x<=5;x++) lay(i,x*side,height,z,trim[i]);
    }
    for (int z=-2;z<=2;z+=4)
      for(int y=0;y<3;y++) lay(i,2*side,y,z,y==1 ? trim[i] : stone[i]);
  }
  if (i==FROST) {
    for(int z=3;z<=11;z++) for(int x=-1;x<=1;x++) {
      int rise=min(z-2,7);
      for(int y=0;y<rise;y++)
        lay(i,x,y,z,y==rise-1 ? (x ? ICE : TILES) : !x ? BLOCK : z%2 ? ICE : GLASS);
    }
    for (int x=-3;x<=3;x++) lay(i,x,10,10,x ? ICE : LAMP);
  } else if (i==ECHO) {
    for (int x=-4;x<=4;x++) {
      for(int y=0;y<=4;y++) lay(i,x,y,7,y==3 ? GLASS : CHAR);
      for(int z=3;z<=7;z++) lay(i,x,5,z,(z+x)%2 ? BRICK : TILES);
    }
    for (int n=1;n<=3;n++) {
      lay(i,note_x(n),0,6,BLOCK);
      lay(i,note_x(n),1,6,CHORD1+n-1);
      lay(i,note_x(n),3,6,LAMP);
    }
    return;
  } else if (i==PEARL) {
    for (int x=-3;x<=3;x++) for (int z=3;z<=9;z++) {
      bool rim=abs(x)==3 || z==3 || z==9;
      for(int y=-7;y<0;y++)
        lay(i,x,y,z,rim ? (y%3 ? JADE : (x+z)%2 ? LAMP : ROSE) :
            y==-7 ? (x || z!=6 ? JADE : LAMP) : SEA);
    }
  } else {
    for(int z=4;z<=6;z++) for(int x=-4;x<=4;x++) {
      lay(i,x,-2,z,x ? SAND : TILES);
      lay(i,x,-1,z,x ? SEA : AIR);
    }
    for(int x=-2;x<=2;x+=4) {
      for(int y=0;y<4;y++) lay(i,x,y,8,LOG);
      for(int z=7;z<=9;z++) for(int a=-2;a<=2;a++) lay(i,x+a,4,z,LEAF);
      lay(i,x,3,7,LAMP);
    }
  }
  world[bell(i,1)]=RUNE; // Generation rebuilds the skyline at the end.
}
