#pragma once
// Adjacent seeds cycle between four terrains. All keep a flat central
// approach to the villages, the mine entrance and the first campsite.
enum { VALE, KEYS, PINES, WOOD, EMBERFALL, MIREFEN, LANDS };
enum { PEAK_X=74, PEAK_Z=17 };
// A file may have been resaved many times after its island was made.
// Use its surviving landmark records to identify the starting layout.
static D home_projects(const State *t) {
  return (t->crit[6].kind==FARMER ? ADD_TOWNS : 0) |
         (t->crit[WEST_MOTH].kind==MOTH ? ADD_ROOSTS : 0) |
         (t->lagoon ? ADD_LAGOON : 0) |
         (t->crit[FERN].kind==1 && t->crit[FERN].hp>=WAITING_FERN ? ADD_GROVE : 0) |
         (t->court[0] ? ADD_COURTS : 0);
}
static bool valid_trails(const State *t) {
  if (!t->trails) return true;
  if (t->trails & ~home_projects(t)) return false;
  if (t->trails&ADD_TOWNS) {
    for(int i=6;i<=9;i++) if(t->crit[i].kind!=(i%2 ? BAKER : FARMER)) return false;
    if(t->crit[10].kind!=TRADER) return false;
  }
  if ((t->trails&ADD_ROOSTS) && t->crit[EAST_MOTH].kind!=MOTH) return false;
  for(int i=0;i<4;i++)
    if (!!(t->trails&ADD_COURTS)!=!!t->court[i] || !!t->court[i]!=!!t->parcel[i]) return false;
  return true;
}
static int landform(D seed) { return (seed+3u)%4; }
static int terrain_style(const State *state) {
  if (state->land.style) return state->land.style;
  return state->court[0] && !state->trails ? landform(state->seed) : VALE;
}
static const char *const landNames[LANDS]={"LANTERN VALE","TIDE KEYS","CLOUDPINE","COPPERWOOD","EMBERFALL","MIREFEN"};
static const char *island_name(D seed) { return landNames[landform(seed)]; }
static const char *home_name(const State *t) {
  if (t->land.style) return landNames[t->land.style];
  return t->trails || !t->court[0] ? "CLASSIC VALE" : island_name(t->seed);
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
  } else if (style==EMBERFALL) {
    // Broken basalt ridges under one tall cone with a sunken crater.
    h+=band*limit((edge-3)*.12f,0,1)*(1+9*fabsf(2*b-1));
    float r=hypotf(x-PEAK_X,z-PEAK_Z);
    if (r<5.6f) return 32;
    if (r<21) h=fmaxf(h,fminf(13+2.4f*edge,38-fmaxf(0,r-9)*1.65f+(r>10 ? 2*b-1 : 0)));
    return (int)limit(h,5,38);
  } else if (style==MIREFEN) {
    // Low hummocks barely clear the water. A round mere fills the north.
    h+=band*(15.2f+5*(a-.5f)+4*(b-.5f)-fmaxf(0,7-edge)*.9f-h);
    float r=hypotf(x-PEAK_X,z-PEAK_Z-1);
    if (r<19) h=fminf(h,12+fmaxf(0,r-14)*.8f);
  }
  return (int)limit(h,5,33);
}
static void branch(int x,int y,int z,int m) {
  if (at(x,y,z)==AIR) put(x,y,z,m);
}
static void cedar(int style,int x,int y,int z,int surface,D shape) {
  int tall=4+(shape/97)%3;
  if (style==EMBERFALL) {
    // Scorched pines keep a thin, lopsided crown on a long bare trunk.
    tall++;
    for (int a=-1;a<=1;a++) for (int b=-1;b<=1;b++)
      if (!(a && b) || ((shape>>(a+b+4))&1)) branch(x+a,y+tall-1,z+b,LEAF);
    branch(x,y+tall,z,LEAF);
    int side=shape&1 ? 1 : -1;
    branch(x+side,y+tall-3,z,LOG);branch(x+2*side,y+tall-3,z,LEAF);branch(x+side,y+tall-2,z,LEAF);
    for (int j=0;j<tall;j++) put(x,y+j,z,LOG);
    return;
  }
  if (style==MIREFEN) {
    // Willows. Long strands hang from the rim of a flat crown.
    for (int a=-2;a<=2;a++) for (int b=-2;b<=2;b++) {
      int d=abs(a)+abs(b);
      if (d==4) continue;
      branch(x+a,y+tall,z+b,LEAF);
      if (d<2) branch(x+a,y+tall+1,z+b,LEAF);
      if (d>=2) for (int j=1+(int)((shape>>(5+a+2*b+6))&1)*2;j>0;j--)
        if (d==3 || j==1) branch(x+a,y+tall-j,z+b,LEAF);
    }
    for (int j=0;j<=tall;j++) put(x,y+j,z,LOG);
    return;
  }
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
