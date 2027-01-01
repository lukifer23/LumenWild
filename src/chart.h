#pragma once
// All selection and bearings stay local. Only a committed pin or a journey
// is sent to the host. Keep map controls independent of the journal tabs.
enum { TRACK_PLACE=4, CAMP=4, CAVES, GROVE, PIER, WEST_TOWN, EAST_TOWN, PARCELS, MY_PIN, RALLY, LAST_FALL, OUTLAND, LANDMARK_ROUTE=OUTLAND+SHORES, FISH_ROUTE=LANDMARK_ROUTE+SHORES*TASKS, HERD_ROUTE=FISH_ROUTE+FISH_KINDS, GUEST_ROUTE=HERD_ROUTE+HERD, POST_ROUTE=GUEST_ROUTE+LODGERS, POST_END=POST_ROUTE+POSTS, KEEPER_PLACE=POST_END, UNDER_PLACE, PLACES };
typedef struct { int x,z; D color; const char *name; } Place;
_Static_assert(TRACK_PLACE+PLACES<=HOLLOW_ROUTE && TRIP_ROUTE+TRIP_COUNT<=256,"notebook routes");
static int selectedPlace, markX, markZ;
static bool marking, mineMap, chartZoom;
static int chartX,chartZ,chartScale=1;
static bool chart_visible(int x,int z) {
  int span=chartScale*HOME_SIDE;
  return (unsigned)(x-chartX)<(unsigned)span && (unsigned)(z-chartZ)<(unsigned)span;
}
static int chart_x(int x) { return (x-chartX)/chartScale; }
static int chart_z(int z) { return (z-chartZ)/chartScale; }
#include "minechart.h"
#include "vaultchart.h"
static int next_parcel(void) {
  float best=1e6f;
  int id=-1;
  for (int i=0;i<4;i++) {
    int k=s.parcel[i];
    if (!k || world[k]!=PARCEL) continue;
    float dx=k%W+.5f-self()->pos.x,dz=k/W%W+.5f-self()->pos.z;
    if (dx*dx+dz*dz<best) { best=dx*dx+dz*dz; id=i; }
  }
  return id;
}
static int next_floor(int i) {
  for(int j=0;j<3;j++) if(!s.hollow.game[i*3+j].best) return i*3+j;
  return i*3;
}
static bool active_hollow(int n) {
  return tracks_hollow(tracking) && s.hollow.built &&
         n==LANDMARK_ROUTE+(tracking-HOLLOW_ROUTE)*TASKS+SALT;
}
static Place shore_place(int i,int task) {
  if(task==SALT && tracking==HOLLOW_ROUTE+i && moon_ready(&s,3*i)) {
    int floor=next_floor(i),u=moon_center(floor);
    return (Place){shore_x(i,u,113),shore_z(i,u,113),moonHue[i],moonMaps[floor].name};
  }
  int u=task==CLIMB ? 28 : task==PRISMS ? 100 : 64;
  int d=task==SALT ? 100 : task<0 ? 12 : 64;
  Coast coast=coasts[coast_kind(s.far.layout,i)];
  return (Place){shore_x(i,u,d),shore_z(i,u,d),coast.color,
                 task<0 ? coast.name : taskName[task]};
}
static int catch_shore(int kind) {
  if (s.far.layout && kind>=LOCAL_FISH)
    for(int i=0;i<SHORES;i++) if (coast_kind(s.far.layout,i)+LOCAL_FISH==kind) return i;
  return -1;
}
static bool in_season(int kind) {
  return kind>=LOCAL_FISH || (sun()<.36f)==(kind==MOON_EEL);
}
// Prefer a cast from the tip of the pier. If a bridge or a new wall
// displaced that surface, find the nearest open water of the same kind.
// Cache the search across frames and invalidate it on any terrain edit.
static Place fishing_spot(int kind) {
  if (!fish_on_chart(&s,kind)) return (Place){0};
  static struct { D version; Place p; bool ready; } cache[FISH_KINDS];
  if (cache[kind].ready && cache[kind].version==terrainRevision) return cache[kind].p;
  int id=catch_shore(kind);
  int x=id<0 ? kind==LEAFSKIP ? 58 : kind==GLASSRAY ? 70 : 64 : shore_x(id,64,7);
  int z=id<0 ? 85 : shore_z(id,64,7);
  int x0=x&~127,z0=z&~127;
  Place pt={0};
  int nearest=2*128*128;
  for (int b=z0;b<z0+HOME_SIDE && nearest;b++) for(int a=x0;a<x0+HOME_SIDE;a++) {
    int d=(a-x)*(a-x)+(b-z)*(b-z);
    if (d>=nearest || water_kind(a,b,kind==MOON_EEL)!=kind) continue;
    if (fishing_water(idx(a,SEA_LINE-1,b)) || (id<0 && fishing_water(idx(a,17,b)))) {
      pt=(Place){a,b,shoal[kind].scales,shoal[kind].name};
      nearest=d;
    }
  }
  cache[kind].p=pt;
  cache[kind].ready=true;
  cache[kind].version=terrainRevision;
  return pt;
}
static Place place(int n) {
  if(n==UNDER_PLACE) return s.under.built ? (Place){86,43,0xff9a5c,"THE UNDERWAY"} : (Place){0};
  if(n==KEEPER_PLACE) {
    if(!new_land()) return (Place){0};
    V q=warden_spot(s.land.style);
    return (Place){fl(q.x),fl(q.z),wardens[s.land.style-EMBERFALL].hue,wardens[s.land.style-EMBERFALL].landmark};
  }
  if(n>=POST_ROUTE && n<POST_END) {
    const TrailPost *m=s.posts+(n-POST_ROUTE);
    return m->base ? (Place){m->base&255,(m->base>>8)&255,postHue[m->color],m->name} : (Place){0};
  }
  if(n>=GUEST_ROUTE && n<POST_ROUTE) {
    int j=n-GUEST_ROUTE;
    D d=s.guests[j].cot;
    return d ? (Place){d&255,(d>>8)&255,lodgeHue[j],lodgerName[j]} : (Place){0};
  }
  if (n>=HERD_ROUTE && n<GUEST_ROUTE) {
    int i=n-HERD_ROUTE;
    if (!grazer_id(i)) return (Place){0};
    V q=s.crit[i].pos;
    return (Place){fl(q.x),fl(q.z),companion(i) ? ribbons[s.herd[i].collar] : 0xffc288,grazer_name(i)};
  }
  if (n>=FISH_ROUTE && n<HERD_ROUTE) return fishing_spot(n-FISH_ROUTE);
  if (s.far.layout && n>=OUTLAND && n<FISH_ROUTE) {
    if (n<LANDMARK_ROUTE) return shore_place(n-OUTLAND,-1);
    int k=n-LANDMARK_ROUTE;
    return shore_place(k/TASKS,k%TASKS);
  }
  if ((unsigned)n<4) return (Place){px[n],pz[n],sealed(n) ? GOLD : TEAL,
      s.court[n] ? courts[n] : "SKY SHRINE"};
  switch(n) {
    case PARCELS: {
      int id=next_parcel();
      if (id<0) break;
      int k=s.parcel[id];
      return (Place){k%W,k/W%W,0xffa55e,"LOST PARCEL"};
    }
    case CAMP: return (Place){64,64,PINK,"CAMP HEARTH"};
    case CAVES: if (glowdeep()) return (Place){MOUTH,58,0xcf9eff,"GLOWDEEP"}; break;
    case GROVE: if (fern(FERN)) return (Place){GROVE_X,fl(s.crit[FERN].pos.z),0xff9654,"FERN"}; break;
    case PIER: if (s.lagoon) return (Place){64,82,0x71caff,"SUNFIN PIER"}; break;
    case WEST_TOWN: case EAST_TOWN:
      if (s.crit[6].kind==FARMER)
        return (Place){village_x(n==WEST_TOWN ? 6 : 8),64,TEAL,n==WEST_TOWN ? "WEST VILLAGE" : "EAST VILLAGE"};
      break;
    case MY_PIN: {
      int c=pin_column(&s,me)-1;
      if (c>=0) return (Place){c%W,c/W,0xff94ea,"MY WAYPOINT"};
      break;
    }
    case RALLY: if(s.pinTime) return (Place){s.pinX,s.pinZ,0xfc51ff,"CREW RALLY"}; break;
    case LAST_FALL: {
      FallSite f=s.lastFall[me];
      if (f.cause) return (Place){f.x,f.z,0xff764c,"LAST FALL"};
      break;
    }
  }
  return (Place){0};
}
// A sealed salt gallery needs a dig before the remaining walk.
// Follow a cut on either side as soon as the real two-block body fits.
static bool salt_barrier(int i,WalkGoal *goal) {
  int start=coast_at(self()->pos)==i && self()->pos.y<16 ?
    shore_d(i,fl(self()->pos.x),fl(self()->pos.z)) : 0;
  for(int d=86;d<=93;d+=7) {
    if(start>=d) continue;
    int y=20-(d-72)/2;
    bool cut=false;
    for(int u=62;u<=66;u++) {
      int dx=i==0,dz=i!=0;
      int x=shore_x(i,u,d),z=shore_z(i,u,d);
      D a=paw_id(x-dx,y+(d==86),z-dz);
      D b=walk_neighbor(a,dx,dz);
      if(b && walk_neighbor(b,dx,dz)) { cut=true;break; }
    }
    if(!cut) {
      *goal=(WalkGoal){shore_x(i,64,d),y,shore_z(i,64,d),1};
      return true;
    }
  }
  return false;
}
// Y keeps a surface waypoint distinct from a tunnel directly below.
// Unspecified heights (a pin or rally) choose the reachable floor.
static WalkGoal atlas_goal(int n,Place pt) {
  int y=0,reach=1;
  if((unsigned)n<4) y=s.court[n];
  else if(n==UNDER_PLACE) y=7;
  else if(n==KEEPER_PLACE) y=fl(warden_spot(s.land.style).y);
  else if(n>=POST_ROUTE && n<POST_END) y=s.posts[n-POST_ROUTE].base>>16;
  else if(n>=GUEST_ROUTE && n<POST_ROUTE) y=(int)(s.guests[n-GUEST_ROUTE].cot>>16);
  else if(n>=HERD_ROUTE && n<GUEST_ROUTE) y=fl(s.crit[n-HERD_ROUTE].pos.y+.05f);
  else if(n>=FISH_ROUTE && n<HERD_ROUTE) {
    y=fishing_water(idx(pt.x,17,pt.z)) ? 18 : SEA_LINE;
    reach=WALK_CAST;
  } else if(n>=OUTLAND && n<FISH_ROUTE && s.far.layout) {
    int i=shore_id(pt.x,pt.z);
    int u=shore_u(i,pt.x,pt.z),d=shore_d(i,pt.x,pt.z);
    WalkGoal wall;
    if ((d==100 || d==113) && salt_barrier(i,&wall)) return wall;
    y=d==12 ? 16 : d==100 ? 9 : d==113 ? 6 : u==28 ? 35 : 20;
  } else switch(n) {
    case LAST_FALL: y=s.lastFall[me].y;break;
    case PARCELS:
      for(int j=0;j<4;j++) {
        int k=s.parcel[j];
        if(k && k%W==pt.x && k/W%W==pt.z) y=k/(W*W);
      }
      break;
    case WEST_TOWN: case EAST_TOWN: case PIER: case CAVES:
      y=18;reach=0;break;
    case CAMP: y=18;break;
    case GROVE: y=GROVE_Y;break;
    case MY_PIN: case RALLY: reach=0;break;
  }
  return (WalkGoal){pt.x,y,pt.z,reach};
}
// Fixed island destinations use the ferry network. Personal map marks
// remain literal so a player can route along a bridge of their own.
static int ferry_for(int id,Place pt) {
  Player *p=self();
  if(!s.far.layout || hideLights || !pt.name || p->fly || s.far.sailing[me] ||
     get(p->pos)==SEA || riding(me) || aloft(me) || id==MY_PIN || id==RALLY || id==LAST_FALL)
    return -1;
  int island=shore_id(pt.x,pt.z);
  return island==coast_at(p->pos) ? -1 : island+1;
}
static WalkGoal boarding_goal(V q) {
  int i=coast_at(q);
  if(i<0) return (WalkGoal){64,18,64,1};
  bool pier=shore_d(i,fl(q.x),fl(q.z))<38;
  int d=pier ? 12 : 64;
  return (WalkGoal){shore_x(i,64,d),pier ? 16 : 20,shore_z(i,64,d),1};
}
static int chart_destination(void) {
  if(tracks_hollow(tracking)) return LANDMARK_ROUTE+(tracking-HOLLOW_ROUTE)*TASKS+SALT;
  if(shell_route(tracking)) { int c=family_route(tracking);return c ? OUTLAND+c-1 : PIER; }
  if(visit_route(tracking)) return (tracking-VISIT_ROUTE)/2 ? EAST_TOWN : WEST_TOWN;
  if(tracking==LINE_ROUTE || vault_route(tracking)) return CAVES;
  if(outing_route(tracking)) return trip_place(tracked_trip());
  if(tracking==1 || tracking==2) return tracking==1 ? WEST_TOWN : EAST_TOWN;
  return tracking>=TRACK_PLACE ? tracking-TRACK_PLACE : CAMP;
}
static bool ferry_bearing(Player *p) {
  if(!tracking || tracking==3 || hideLights || s.loss) return false;
  int id=chart_destination();
  int trip=ferry_for(id,place(id));
  if(trip<0) return false;
  if(can_call_ferry(p)) {
    route_line(TEAL,"ATLAS SEL+L1   X FERRY TO %s",((const char*[]){"HOME","EAST","FAR","SOUTH"})[trip]);
  } else {
    WalkGoal leg=boarding_goal(p->pos);
    WalkCue cue=walk_toward(p,v(leg.x+.5f,leg.y,leg.z+.5f),leg.reach);
    const char *stop=leg.y==18 ? "CAMP" : leg.y==16 ? "DOCK" : "LIGHTHOUSE";
    if(hudStyle==HUD_TEXT) route_line(GOLD,"%s FERRY   %s %dM",stop,
        fabsf(cue.turn)<.18f ? "AHEAD" : cue.turn<0 ? "LEFT" : "RIGHT",cue.steps);
    else route_line(GOLD,"%s FERRY   %dM",stop,cue.steps);
  }
  return true;
}
static int atlas_trail(Player *p,WalkGoal goal) {
  int status=route_walk(p,goal,WALK_ATLAS);
  if(status!=WALK_READY) return status;
  // Outline, then paint the uninterrupted centre line. Decimate the
  // highlights along with the map when a wide world is zoomed out.
  for(int pass=0;pass<2;pass++) {
    for(int i=walkRoute.at;i<walkRoute.count;i++) {
      D tile=walkRoute.steps[i];
      int x=tile&255,z=tile>>8&255;
      if(!chart_visible(x,z)) continue;
      int u=17+chart_x(x),v=38+chart_z(z);
      if(!pass) box(u-1,v-1,3,3,INK);
      else {
        int beat=(walkRoute.count-i)/chartScale;
        pixels[v][u]=beat%5 ? GOLD : WHITE;
        if(beat%5==0) box(u,v,2,2,WHITE);
      }
    }
  }
  return status;
}
static void trail_caption(Player *p,WalkGoal goal,int status,bool crossing,bool salt) {
  if(hideLights) text(161,130,DIM,1,"R2 TRAIL LIGHTS   OFF");
  else if(crossing && can_call_ferry(p)) text(161,130,TEAL,1,"R2 LIGHTS  SEL+L1 FERRY");
  else if(status==WALK_READY) {
    int d=walk_length(p->pos,v(goal.x+.5f,goal.y,goal.z+.5f));
    text(161,130,GOLD,1,"R2 LIGHTS ON  %dM %s",d,crossing ? "BOAT" : salt ? "VEIN" : "WALK");
  } else text(161,130,DIM,1,"R2 LIGHTS ON  %s",status==WALK_SEARCH ? "MAPPING" : "COMPASS");
}
static void change_place(int dir) {
  // Ordinary destinations wrap into live animals and lodges. Trials
  // and fishing locations are still reached through their own books.
  if (selectedPlace>=HERD_ROUTE) selectedPlace=LANDMARK_ROUTE+selectedPlace-HERD_ROUTE;
  else if (selectedPlace>=FISH_ROUTE) {
    int id=catch_shore(selectedPlace-FISH_ROUTE);
    selectedPlace=id>=0 ? OUTLAND+id : PIER;
  } else if (selectedPlace>=LANDMARK_ROUTE) selectedPlace=OUTLAND+(selectedPlace-LANDMARK_ROUTE)/TASKS;
  int n=selectedPlace;
  do {
    int count=LANDMARK_ROUTE+HERD+LODGERS+POSTS+1;
    n=(n+dir+count)%count;
    selectedPlace=n<LANDMARK_ROUTE ? n : HERD_ROUTE+n-LANDMARK_ROUTE;
  } while (!place(selectedPlace).name);
}
static void open_chart(void) {
  marking=chartZoom=false;
  mineMap=mine_here(self())>=0;
  vaultPage=false;
  selectedPlace=chart_destination();
  if(below_roost(self())) vault_page();
  // Offer the return trip once. Leave the current route untouched until X.
  if (s.lastFall[me].cause && lastShownDeath!=self()->deaths) {
    mineMap=vaultPage=false;
    selectedPlace=LAST_FALL;
    lastShownDeath=self()->deaths;
  }
  if (mineMap) selectedPlace=CAVES;
  if (!place(selectedPlace).name) selectedPlace=CAMP;
}
static void chart_input(int dy,int dx,int ok,int back,int tab) {
  if (mineMap) {
    if (tab) tracking=tracking==3 ? 0 : 3;
    if (ok) { tracking=TRACK_PLACE+CAVES; openpage(PLAY); freeze=1; }
    return;
  }
  if (marking) {
    if (back) { marking=false; return; }
    int stride=tab ? 0 : 1;
    markX=max(0,min(W-1,markX+dx*stride));
    markZ=max(0,min(W-1,markZ+dy*stride));
    if (tab) { markX=fl(self()->pos.x); markZ=fl(self()->pos.z); }
    if (ok) {
      marking=false;
      tracking=TRACK_PLACE+MY_PIN;
      openpage(PLAY);
      sendop(MARK,1+markX+markZ*W);
      freeze=1;
    }
  } else if (ok) {
    Place pt=place(selectedPlace);
    markX=pt.x; markZ=pt.z;
    marking=true;
  } else if (tab) {
    tracking=tracking==TRACK_PLACE+selectedPlace || active_hollow(selectedPlace) ? 0 : TRACK_PLACE+selectedPlace;
  } else if (dy) change_place(dy);
}
static void chart_special(int b) {
  if (b==3 && !marking && selectedPlace==CAVES && glowdeep()) {
    mineMap=!mineMap;
    return;
  }
  if (mineMap) return;
  if (b==8) {
    if (s.far.layout) { chartZoom=!chartZoom;lesson_pass(ZOOM_LESSON); }
    return;
  }
  if (b==9 || b==10) {
    if (marking) markX=max(0,min(W-1,markX+(b==9 ? -8 : 8)));
    else change_place(b==9 ? -1 : 1);
    return;
  }
  if (marking) return;
  int op=0, arg=0;
  if (selectedPlace==MY_PIN) op=MARK;
  if (selectedPlace==LAST_FALL) op=CLEAR_FALL;
  if (selectedPlace<4 && s.court[selectedPlace] && s.won && s.seals==4) {
    op=WAYFARE; arg=selectedPlace;
  }
  if (op) {
    if (op==WAYFARE || tracking==TRACK_PLACE+selectedPlace) tracking=0;
    openpage(PLAY);
    sendop(op,arg);
    freeze=1;
  }
}
static void map_dot(int x,int z,D color) {
  if (!chart_visible(x,z)) return;
  x=chart_x(x); z=chart_z(z);
  box(14+x,37+z,7,3,INK);
  box(16+x,35+z,3,7,INK);
  box(15+x,38+z,5,1,color);
  box(17+x,36+z,1,5,color);
  box(16+x,37+z,3,3,color);
}
static D atlas_tile(int x,int z) {
  int k=x+z*W,h=skyline[k];
  int west=x ? skyline[k-1] : h,north=z ? skyline[k-W] : h;
  int shade=216+min(39,max(-70,17*(2*h-north-west)));
  return h ? lit(map_tint(terrain_style(&s),world[k+(h-1)*W*W],h>1 ? world[k+(h-2)*W*W] : ROCK),shade) : INK;
}
static void atlas_relief(int x,int z,bool zoom) {
  panel(12,33,138,138);
  chartScale=zoom ? 1 : W/HOME_SIDE;
  int excess=W-HOME_SIDE*chartScale;
  chartX=max(0,min(excess,x-64));
  chartZ=max(0,min(excess,z-64));
  // Static relief is shared across frames while the dots can move.
  static D relief[HOME_SIDE][HOME_SIDE],version;
  static int oldX,oldZ,oldScale;
  if (oldScale!=chartScale || oldX!=chartX || oldZ!=chartZ || version!=terrainRevision) {
    oldScale=chartScale; oldX=chartX; oldZ=chartZ; version=terrainRevision;
    for(int j=0;j<HOME_SIDE;j++) for(int i=0;i<HOME_SIDE;i++) {
      int x0=chartX+i*chartScale, z0=chartZ+j*chartScale;
      relief[j][i]=atlas_tile(x0,z0);
    }
  }
  for(int j=0;j<HOME_SIDE;j++) memcpy(&pixels[38+j][17],relief[j],sizeof relief[j]);
}
static void chart(void) {
  if (vaultPage && has_halls(&s)) { vault_chart();return; }
  if (mineMap && glowdeep()) { mine_chart(); return; }
  Player *p=self();
  if (!place(selectedPlace).name) selectedPlace=CAMP;
  Place pt=place(selectedPlace);
  int x=marking ? markX : pt.x, z=marking ? markZ : pt.z;
  D c=marking ? PINK : pt.color;
  box(0,0,SW,SH,0x091423);
  text(14,10,GOLD,2,"ATLAS");
  text(98,14,DIM,1,"%s  %06u",home_name(&s),s.seed);
  text(252,14,TEAL,1,"SEALS %d/4",s.seals);
  atlas_relief(x,z,chartZoom);
  WalkGoal goal=marking ? (WalkGoal){x,0,z,0} : atlas_goal(selectedPlace,pt);
  bool crossing=!marking && ferry_for(selectedPlace,pt)>=0;
  bool salt=!crossing && (goal.x!=x || goal.z!=z);
  if(crossing) goal=boarding_goal(p->pos);
  int status=crossing && can_call_ferry(p) ? WALK_IDLE : atlas_trail(p,goal);
  for(int j=0;j<POSTS;j++) if(s.posts[j].base) {
    Place b=place(POST_ROUTE+j);
    map_dot(b.x,b.z,b.color);
  }
  if (selectedPlace>=FISH_ROUTE && selectedPlace<GUEST_ROUTE) map_dot(pt.x,pt.z,pt.color);
  for(int j=0;j<LODGERS;j++) if(s.guests[j].cot) {
    Place b=place(GUEST_ROUTE+j);
    map_dot(b.x,b.z,b.color);
  }
  for(int i=0;i<FISH_ROUTE;i++) {
    if (i>=LANDMARK_ROUTE && i!=selectedPlace && !chartZoom) continue;
    Place t=place(i);
    if(t.name) map_dot(t.x,t.z,t.color);
  }
  for(int j=0;j<N;j++) if(s.p[j].active) {
    V pos=s.p[j].pos;
    map_dot(fl(pos.x),fl(pos.z),j==me ? WHITE : TEAL);
  }
  FallSite fall=s.lastFall[me];
  if (fall.cause && chart_visible(fall.x,fall.z)) {
    // The orange cross stays distinguishable beside the camp and crew.
    int u=17+chart_x(fall.x),w=38+chart_z(fall.z);
    for (int j=-2;j<=2;j++) {
      box(u+j-1,w+j-1,3,3,INK);
      box(u+j-1,w-j-1,3,3,INK);
    }
    for (int j=-2;j<=2;j++) {
      box(u+j,w+j,1,1,0xff764c);
      box(u+j,w-j,1,1,0xff764c);
    }
  }
  if (chart_visible(fl(p->pos.x),fl(p->pos.z)))
    box(16+chart_x(fl(p->pos.x))+5*sinf(p->yaw),37+chart_z(fl(p->pos.z))-5*cosf(p->yaw),2,2,WHITE);
  for(int a=-1;a<=1;a+=2) for(int b=-1;b<=1;b+=2) {
    int u=17+chart_x(x)+a*5,w=38+chart_z(z)+b*5;
    box(u-(a>0 ? 2 : 0),w,3,1,WHITE);
    box(u,w-(b>0 ? 2 : 0),1,3,WHITE);
  }
  text(161,38,DIM,1,"L1 R1  DESTINATION");
  text(161,53,c,1,"%s",marking ? "SET WAYPOINT" : active_hollow(selectedPlace) ? "MOONWING HOLLOW" : pt.name);
  text(161,66,WHITE,1,"X%d Z%d   %d AWAY",x,z,(int)hypotf(x+.5f-p->pos.x,z+.5f-p->pos.z));
  box(161,80,143,1,0x28465f);
  if(!marking && selectedPlace==UNDER_PLACE) {
    text(161,89,GOLD,1,"PAST THE EAST ROOST");
    text(161,104,TEAL,1,"DELVER BEATEN %d",s.under.wins[me]);
    text(161,119,s.under.gear[me]==7 ? GOLD : DIM,1,"DEEP GEAR %d/3",__builtin_popcount(s.under.gear[me]));
  } else if(!marking && selectedPlace==KEEPER_PLACE) {
    text(161,89,GOLD,1,"%s",wardens[s.land.style-EMBERFALL].name);
    text(161,104,TEAL,1,"BEACONS %d/3",wicks_lit());
    text(161,119,s.land.gift[me] ? GOLD : DIM,1,"%s",wardens[s.land.style-EMBERFALL].gift);
  } else if(!marking && selectedPlace>=POST_ROUTE) {
    const TrailPost *m=s.posts+(selectedPlace-POST_ROUTE);
    text(161,89,GOLD,1,"%s   %s   Y%d",postIcon[m->sign],postWay[m->arrow],(int)(m->base>>16));
    text(161,102,WHITE,1,"Y VIEW ALL POSTS");
    text(161,119,TEAL,1,"EDIT AT THE POST");
  } else if(!marking && selectedPlace>=GUEST_ROUTE) {
    int j=selectedPlace-GUEST_ROUTE;
    const Lodger *g=s.guests+j;
    const Wish *w=guest_wish(j);
    text(161,89,GOLD,1,"LODGE   Y%d   %s",(int)(g->cot>>16),g->orders>=3 ? "FRIEND" : "GUEST");
    text(161,102,WHITE,1,"%s",w->title);
    text(161,119,TEAL,1,"Y WISH LIST   %d/3",min(3,(int)g->orders));
  } else if (!marking && selectedPlace>=HERD_ROUTE) {
    int i=selectedPlace-HERD_ROUTE;
    const Bond *b=s.herd+i;
    text(161,89,GOLD,1,"GRAZER   %s   Y%d",grazer_order(b),fl(s.crit[i].pos.y));
    text(161,102,WHITE,1,"%s",!b->order ? "Y NEARBY WITH A BERRY" : b->order==POINTING ?
         "L2 AT THE DIG SITE" : b->gifts ? "FLEECE READY" :
         b->walked==TRAIL_FULL ? "SCENT READY" : "WALK TOGETHER");
    text(161,119,TEAL,1,"Y VIEW GRAZER");
  } else if (!marking && (selectedPlace==PIER || selectedPlace>=FISH_ROUTE)) {
    int kind=selectedPlace==PIER ? -1 : selectedPlace-FISH_ROUTE;
    text(161,89,GOLD,1,"TIDE LOG   %d/%d",tide_count(&s),s.far.layout ? 7 : 4);
    text(161,102,WHITE,1,"%s",kind<0 ? "EQUIP SEEDS TO FISH" :
         in_season(kind) ? "L2 CAST WITH SEEDS" : kind==MOON_EEL ? "RETURN AT NIGHT" : "RETURN IN DAYLIGHT");
    text(161,119,TEAL,1,"Y OPEN TIDE LOG");
  } else if (!marking && s.far.layout && (selectedPlace==CAMP || selectedPlace>=OUTLAND)) {
    int i=selectedPlace<OUTLAND ? -1 : selectedPlace<LANDMARK_ROUTE ?
          selectedPlace-OUTLAND : (selectedPlace-LANDMARK_ROUTE)/TASKS;
    text(161,89,GOLD,1,"%s",i<0 ? isles[s.far.layout-1] : coasts[coast_kind(s.far.layout,i)].name);
    if (i<0) text(161,102,WHITE,1,"LIGHTHOUSES  %d/3",three_count(s.far.lights));
    else if(active_hollow(selectedPlace)) {
      if(!moon_ready(&s,3*i)) text(161,102,WHITE,1,"FIRST  SALT MINE LENS");
      else if(moon_stars(&s,i)==3) text(161,102,moonHue[i],1,"MOONWING FREED");
      else text(161,102,moonHue[i],1,"%s   %d/3",pt.name,moon_stars(&s,i));
    } else text(161,102,WHITE,1,"LENSES %d/3   %s",three_count(s.far.trials[i]),
         s.far.lights&(1<<i) ? "LIT" : "UNLIT");
    text(161,119,TEAL,1,"Y FERRIES AND TRIALS");
  } else if (!marking && selectedPlace==LAST_FALL) {
    text(161,89,GOLD,1,"%s   AT Y%d",cause_name[fall.cause],fall.y);
    text(161,102,WHITE,1,"PACK KEPT");
    text(161,119,TEAL,1,"Y CLEAR FALL MARKER");
  } else if (!marking && selectedPlace==PARCELS && next_parcel()>=0) {
    Parcel g=supplies[next_parcel()];
    text(161,89,GOLD,1,"PARCELS FOUND  %d/4",parcel_count());
    text(161,102,WHITE,1,"%d %s  %d %s",g.amount,names[g.item],g.quantity,names[g.extra]);
    text(161,119,TEAL,1,"FIND 4 TO MEET CINDER");
  } else if (!marking && selectedPlace<4 && s.court[selectedPlace]) {
    int i=selectedPlace;
    text(161,89,GOLD,1,"%s",boon(i) ? "CREW BLESSING" : locked_court(i) ? "TRIAL" : "BELL LIT");
    text(161,102,WHITE,1,"%s",boon(i) ? boons[i] : locked_court(i) ? trials[i] : "L2 TAKE THE SEAL");
    text(161,119,TEAL,1,"%s",s.won && s.seals==4 ? "Y FAST TRAVEL" :
         boon(i) ? "DAWN + 4 TO TRAVEL" : boons[i]);
  } else {
    text(161,89,TEAL,1,"DEEDS %d/6  MOTHS %d/2",badges(),glow_rank());
    text(161,102,WHITE,1,"SCORE %d",p->score);
    text(161,119,GOLD,1,"%s",!marking && selectedPlace==CAVES ? "Y OPEN TUNNEL MAP" :
       !marking && selectedPlace==MY_PIN ? "Y REMOVE WAYPOINT" :
       !s.court[0] ? "X TRACK DESTINATION" : s.won && s.seals==4 ? "Y TRAVEL AT COURTS" : "DAWN + 4 TO TRAVEL");
  }
  trail_caption(p,goal,status,crossing,salt);
  text(161,142,DIM,1,"YOU  X%d Y%d Z%d",fl(p->pos.x),fl(p->pos.y),fl(p->pos.z));
  if (s.far.layout) text(161,155,DIM,1,"SEL+R1 %s  DEATHS %d",chartZoom ? "ALL" : "ZOOM",p->deaths);
  else text(161,155,DIM,1,"DEATHS %d",p->deaths);
  box(12,179,296,15,0x21354d);
  if (marking) {
    text(-1,183,PINK,1,"ARROWS MOVE   L1 R1 SKIP 8   X CENTER ON ME");
    text(-1,201,WHITE,1,"A SAVE WAYPOINT AND TRACK    B CANCEL");
    text(-1,218,DIM,1,s.far.layout ? "SEL+R1 ZOOM   ONE PERSONAL WAYPOINT PER WORLD" :
      "ONE PERSONAL WAYPOINT PER ISLAND");
  } else {
    text(-1,183,TEAL,1,"X %s    A PLACE WAYPOINT    B BACK",
         tracking==TRACK_PLACE+selectedPlace || active_hollow(selectedPlace) ? "UNTRACK" : "TRACK");
    bool animals=false;
    for(int i=0;i<HERD;i++) animals|=grazer_id(i);
    if (coach.active && coach.stage==ZOOM_LESSON) text(-1,201,GOLD,1,"LESSON   HOLD SELECT AND TAP R1 TO ZOOM");
    else if (coach.active && coach.stage==JOURNAL_LESSON) text(-1,201,GOLD,1,"LESSON   PRESS RIGHT FOR YOUR CREW JOURNAL");
    else text(-1,201,WHITE,1,"LEFT BEACON    RIGHT JOURNAL    %s",animals ? "L2 GRAZERS" : "UP DOWN PICK");
    text(-1,218,DIM,1,"%s",crossing ? "SEL+L1 FAR SHORES   X RIDE THE FERRY" : s.far.layout ? "SEL+L1 FAR SHORES   FERRIES AND LIGHTHOUSES" : fall.cause ? "ORANGE X LAST FALL   PINK CAMP   WHITE YOU" :
         "GOLD SEALS    PINK CAMP    WHITE YOU");
  }
}
static void bearing(Player *p,Place t) {
  if (!t.name) return;
  WalkGoal goal=atlas_goal(tracks_hollow(tracking) ? chart_destination() : tracking==LINE_ROUTE ? CAVES : tracking-TRACK_PLACE,t);
  bool salt=goal.x!=t.x || goal.z!=t.z;
  WalkCue cue=walk_toward(p,v(goal.x+.5f,goal.y,goal.z+.5f),goal.reach);
  float angle=cue.turn;
  int d=cue.steps;
  if(!hideLights && tracking==TRACK_PLACE+PARCELS && d<=8) {
    int n=next_parcel();
    if(n>=0) needle.focus=s.parcel[n]+1;
  }
  if(salt) {
    if(d<4) { route_line(GOLD,"R2 MINE THE SALT   CLEAR 3 HIGH");return; }
    t.name="SALT VEIN";
  }
  const char *turn=d<3 ? "HERE" : fabsf(angle)<.18f ? "AHEAD" : angle<0 ? "LEFT" : "RIGHT";
  int kind=tracking-TRACK_PLACE-FISH_ROUTE;
  int pet=tracking-TRACK_PLACE-HERD_ROUTE;
  int guestID=tracking-TRACK_PLACE-GUEST_ROUTE;
  int post=tracking-TRACK_PLACE-POST_ROUTE;
  if((unsigned)post<POSTS && s.posts[post].base) {
    if(d<=4 && post_base(aim(p).k)==s.posts[post].base) needle.guided=false;
    if(!hideLights && d>4 && d<=8) needle.focus=post_bottom(s.posts[post].base,W)+W*W+1;
    route_line(t.color,"%s  %s %dM  Y%d",t.name,turn,d,goal.y);
  } else if((unsigned)guestID<LODGERS && s.guests[guestID].cot) {
    if(!hideLights && d<=8) needle.focus=tie_index(s.guests[guestID].cot,W)+1;
    route_line(t.color,"%s   %s %dM   Y%d   %s",t.name,turn,d,goal.y,guest_wish(guestID)->title);
  } else if (grazer_id(pet))
    route_line(t.color,"%s  %s %dM   Y%d",t.name,turn,d,fl(s.crit[pet].pos.y));
  else if ((unsigned)kind<FISH_KINDS && !in_season(kind))
    route_line(t.color,"%s  %s  %dM",t.name,kind==MOON_EEL ? "NIGHT" : "DAY",d);
  else if (hudStyle!=HUD_TEXT && d>=3) {
    if (tracking==TRACK_PLACE+LAST_FALL) route_line(t.color,"%s  %dM   Y%d",t.name,d,s.lastFall[me].y);
    else route_line(t.color,"%s  %dM",t.name,d);
  } else if (tracking==TRACK_PLACE+LAST_FALL)
    route_line(t.color,"%s   %s  %d   Y%d",t.name,turn,d,s.lastFall[me].y);
  else route_line(t.color,"%s   %s  %d",t.name,turn,d);
}
