#pragma once
// All selection and bearings stay local. Only a committed pin or a journey
// is sent to the host. Keep map controls independent of the journal tabs.
enum { TRACK_PLACE=4, CAMP=4, CAVES, GROVE, PIER, WEST_TOWN, EAST_TOWN, PARCELS, MY_PIN, RALLY, LAST_FALL, OUTLAND, LANDMARK_ROUTE=OUTLAND+SHORES, FISH_ROUTE=LANDMARK_ROUTE+SHORES*TASKS, HERD_ROUTE=FISH_ROUTE+FISH_KINDS, PLACES=HERD_ROUTE+HERD };
typedef struct { int x,z; D color; const char *name; } Place;
_Static_assert(TRACK_PLACE+PLACES<=VISIT_ROUTE && TRIP_ROUTE+TRIP_COUNT<=256,"notebook routes");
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
static Place shore_place(int i,int task) {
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
  if (n>=HERD_ROUTE && n<PLACES) {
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
static void change_place(int dir) {
  // The ordinary destinations wrap straight into live animals. Trials
  // and fishing locations are still reached through their own books.
  if (selectedPlace>=HERD_ROUTE) selectedPlace=LANDMARK_ROUTE+selectedPlace-HERD_ROUTE;
  else if (selectedPlace>=FISH_ROUTE) {
    int id=catch_shore(selectedPlace-FISH_ROUTE);
    selectedPlace=id>=0 ? OUTLAND+id : PIER;
  } else if (selectedPlace>=LANDMARK_ROUTE) selectedPlace=OUTLAND+(selectedPlace-LANDMARK_ROUTE)/TASKS;
  int n=selectedPlace;
  do {
    n=(n+dir+LANDMARK_ROUTE+HERD)%(LANDMARK_ROUTE+HERD);
    selectedPlace=n<LANDMARK_ROUTE ? n : HERD_ROUTE+n-LANDMARK_ROUTE;
  } while (!place(selectedPlace).name);
}
static void open_chart(void) {
  marking=chartZoom=false;
  mineMap=mine_here(self())>=0;
  selectedPlace=visit_route(tracking) ? ((tracking-VISIT_ROUTE)/2 ? EAST_TOWN : WEST_TOWN) :
                tracking==LINE_ROUTE ? CAVES : outing_route(tracking) ? trip_place(tracked_trip()) : tracking>=TRACK_PLACE ? tracking-TRACK_PLACE : CAMP;
  // Offer the return trip once. Leave the current route untouched until X.
  if (s.lastFall[me].cause && lastShownDeath!=self()->deaths) {
    mineMap=false;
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
    tracking=tracking==TRACK_PLACE+selectedPlace ? 0 : TRACK_PLACE+selectedPlace;
  } else if (dy) change_place(dy);
}
static void chart_special(int b) {
  if (b==3 && !marking && selectedPlace==CAVES && glowdeep()) {
    mineMap=!mineMap;
    return;
  }
  if (mineMap) return;
  if (b==8) { if (s.far.layout) chartZoom=!chartZoom; return; }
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
      int k=x0+z0*W,h=skyline[k];
      int west=x0 ? skyline[k-1] : h,north=z0 ? skyline[k-W] : h;
      int shade=216+min(39,max(-70,17*(2*h-north-west)));
      relief[j][i]=h ? lit(terrain_tint(terrain_style(&s),world[k+(h-1)*W*W]),shade) : INK;
    }
  }
  for(int j=0;j<HOME_SIDE;j++) memcpy(&pixels[38+j][17],relief[j],sizeof relief[j]);
}
static void chart(void) {
  if (mineMap && glowdeep()) { mine_chart(); return; }
  Player *p=self();
  if (!place(selectedPlace).name) selectedPlace=CAMP;
  Place pt=place(selectedPlace);
  int x=marking ? markX : pt.x, z=marking ? markZ : pt.z;
  D c=marking ? PINK : pt.color;
  box(0,0,SW,SH,0x091423);
  text(14,10,GOLD,2,"ATLAS");
  text(98,14,DIM,1,"%s  %06u",s.court[0] ? island_name(s.seed) : "CLASSIC",s.seed);
  text(252,14,TEAL,1,"SEALS %d/4",s.seals);
  atlas_relief(x,z,chartZoom);
  if (selectedPlace>=FISH_ROUTE) map_dot(pt.x,pt.z,pt.color);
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
  text(161,53,c,1,"%s",marking ? "SET WAYPOINT" : pt.name);
  text(161,66,WHITE,1,"X%d Z%d   %d AWAY",x,z,(int)hypotf(x+.5f-p->pos.x,z+.5f-p->pos.z));
  box(161,80,143,1,0x28465f);
  if (!marking && selectedPlace>=HERD_ROUTE) {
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
    else text(161,102,WHITE,1,"LENSES %d/3   %s",three_count(s.far.trials[i]),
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
  text(161,142,DIM,1,"YOU  X%d Y%d Z%d",fl(p->pos.x),fl(p->pos.y),fl(p->pos.z));
  if (s.far.layout) text(161,155,DIM,1,"R3 %s   DEATHS %d",chartZoom ? "ALL" : "ZOOM",p->deaths);
  else text(161,155,DIM,1,"DEATHS %d",p->deaths);
  box(12,179,296,15,0x21354d);
  if (marking) {
    text(-1,183,PINK,1,"ARROWS MOVE   L1 R1 SKIP 8   X CENTER ON ME");
    text(-1,201,WHITE,1,"A SAVE WAYPOINT AND TRACK    B CANCEL");
    text(-1,218,DIM,1,s.far.layout ? "R3 ZOOM   ONE PERSONAL WAYPOINT PER WORLD" :
      "ONE PERSONAL WAYPOINT PER ISLAND");
  } else {
    text(-1,183,TEAL,1,"X %s    A PLACE WAYPOINT    B BACK",
         tracking==TRACK_PLACE+selectedPlace ? "UNTRACK" : "TRACK");
    bool animals=false;
    for(int i=0;i<HERD;i++) animals|=grazer_id(i);
    text(-1,201,WHITE,1,"LEFT BEACON    RIGHT JOURNAL    %s",animals ? "L2 GRAZERS" : "UP DOWN PICK");
    text(-1,218,DIM,1,"%s",s.far.layout ? "L3 FAR SHORES   FERRIES AND LIGHTHOUSES" : fall.cause ? "ORANGE X LAST FALL   PINK CAMP   WHITE YOU" :
         "GOLD SEALS    PINK CAMP    WHITE YOU");
  }
}
static void bearing(Player *p,Place t) {
  if (!t.name) return;
  float dx=t.x+.5f-p->pos.x,dz=t.z+.5f-p->pos.z;
  float angle=remainderf(atan2f(dx,-dz)-p->yaw,2*PI);
  if (dx*dx+dz*dz>.16f) route_mark(angle);
  int d=(int)hypotf(dx,dz);
  const char *turn=d<3 ? "HERE" : fabsf(angle)<.18f ? "AHEAD" : angle<0 ? "LEFT" : "RIGHT";
  int kind=tracking-TRACK_PLACE-FISH_ROUTE;
  int pet=tracking-TRACK_PLACE-HERD_ROUTE;
  if (grazer_id(pet))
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
