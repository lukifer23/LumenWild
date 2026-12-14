#pragma once
// Adjacent seeds cycle between four terrains. All keep a flat central
// approach to the villages, the mine entrance and the first campsite.
enum { VALE, KEYS, PINES, WOOD };
static int landform(D seed) { return (seed+3u)%4; }
static int terrain_style(const State *state) {
  return state->court[0] ? landform(state->seed) : VALE;
}
static const char *island_name(D seed) {
  const char *names[]={"LANTERN VALE","TIDE KEYS","CLOUDPINE","COPPERWOOD"};
  return names[landform(seed)];
}
static int elevation(int style,int x,int z,int edge,float a,float b) {
  float h=9+12*a+5*b+max(0,37-z)*.24f-max(0,11-edge)*1.36f;
  float band=smooth(limit((max(abs(x-64),abs(z-64))-12)/17.f,0,1));
  if (style==KEYS) {
    // Drowned valleys leave small islands and elevated stone causeways.
    h+=band*(a*4-6.5f);
  } else if (style==PINES) {
    // Leave the ocean rim around the highlands.
    h+=band*limit((edge-3)*.12f,0,1)*(3+4*b);
  } else if (style==WOOD) {
    // A gently rolling, densely wooded interior with long sandy beaches.
    h+=band*limit((edge-2)*.12f,0,1)*(18+3*b-h)*.56f;
  }
  return (int)limit(h,5,33);
}
static void branch(int x,int y,int z,int m) {
  if (at(x,y,z)==AIR) put(x,y,z,m);
}
static void cedar(int style,int x,int y,int z,int surface,D shape) {
  int tall=4+(shape/97)%3;
  if (style==PINES || surface==SNOW) {
    // Two tiers and a narrow snow cap, seen above the road lanterns.
    tall++;
    for (int dy=-3;dy<=1;dy++) {
      int radius=dy==-3 ? 2 : dy==1 ? 0 : 1;
      for(int a=-radius;a<=radius;a++) for(int b=-radius;b<=radius;b++) {
        if (abs(a)+abs(b)>radius+(dy==-1)) continue;
        branch(x+a,y+tall+dy,z+b,dy==1 || (dy==-3 && abs(a)+abs(b)==2) ? SNOW : LEAF);
      }
    }
  } else if (style==KEYS) {
    for(int a=-2;a<=2;a++) for(int b=-2;b<=2;b++) {
      int d=abs(a)+abs(b);
      if (d<=1) branch(x+a,y+tall,z+b,LEAF);
      if (!a || !b || (d==3 && ((shape>>7)+a+b)%3))
        branch(x+a,y+tall-1,z+b,LEAF);
    }
  } else {
    for (int a=-2;a<=2;a++) for (int b=-2;b<=2;b++)
      for (int t=-1;t<=1;t++)
        if (abs(a)+abs(b)+abs(t)<=3) branch(x+a,y+tall+t,z+b,LEAF);
  }
  for (int j=0;j<tall;j++) put(x,y+j,z,LOG);
}
