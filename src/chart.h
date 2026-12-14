#pragma once
// All selection and bearings stay local. Only a committed pin or a journey
// is sent to the host. Keep map controls independent of the journal tabs.
enum { TRACK_PLACE=4, CAMP=4, CAVES, GROVE, PIER, WEST_TOWN, EAST_TOWN, PARCELS, MY_PIN, RALLY, LAST_FALL, PLACES };
typedef struct { int x,z; D color; const char *name; } Place;
static int selectedPlace, markX, markZ;
static bool marking, mineMap;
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
static Place place(int n) {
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
      int c=s.waypoint[me]-1;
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
  do selectedPlace=(selectedPlace+dir+PLACES)%PLACES;
  while (!place(selectedPlace).name);
}
static void open_chart(void) {
  marking=false;
  mineMap=mine_here(self())>=0;
  selectedPlace=tracking>=TRACK_PLACE ? tracking-TRACK_PLACE : CAMP;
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
  box(14+x,37+z,7,3,INK);
  box(16+x,35+z,3,7,INK);
  box(15+x,38+z,5,1,color);
  box(17+x,36+z,1,5,color);
  box(16+x,37+z,3,3,color);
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
  panel(12,33,138,138);
  for(int j=0;j<W;j++) for(int i=0;i<W;i++) {
    int k=i+j*W,h=skyline[k];
    int west=i ? skyline[k-1] : h,north=j ? skyline[k-W] : h;
    int shade=216+min(39,max(-70,17*(2*h-north-west)));
    pixels[38+j][17+i]=h ? lit(terrain_tint(terrain_style(&s),world[k+(h-1)*W*W]),shade) : INK;
  }
  for(int i=0;i<PLACES;i++) {
    Place t=place(i);
    if(t.name) map_dot(t.x,t.z,t.color);
  }
  for(int j=0;j<N;j++) if(s.p[j].active) {
    V pos=s.p[j].pos;
    map_dot(fl(pos.x),fl(pos.z),j==me ? WHITE : TEAL);
  }
  FallSite fall=s.lastFall[me];
  if (fall.cause) {
    // The orange cross stays distinguishable beside the camp and crew.
    int u=17+fall.x,w=38+fall.z;
    for (int j=-2;j<=2;j++) {
      box(u+j-1,w+j-1,3,3,INK);
      box(u+j-1,w-j-1,3,3,INK);
    }
    for (int j=-2;j<=2;j++) {
      box(u+j,w+j,1,1,0xff764c);
      box(u+j,w-j,1,1,0xff764c);
    }
  }
  box(16+p->pos.x+5*sinf(p->yaw),37+p->pos.z-5*cosf(p->yaw),2,2,WHITE);
  for(int a=-1;a<=1;a+=2) for(int b=-1;b<=1;b+=2) {
    int u=17+x+a*5,w=38+z+b*5;
    box(u-(a>0 ? 2 : 0),w,3,1,WHITE);
    box(u,w-(b>0 ? 2 : 0),1,3,WHITE);
  }
  text(161,38,DIM,1,"L1 R1  DESTINATION");
  text(161,53,c,1,"%s",marking ? "SET WAYPOINT" : pt.name);
  text(161,66,WHITE,1,"X%d Z%d   %d AWAY",x,z,(int)hypotf(x+.5f-p->pos.x,z+.5f-p->pos.z));
  box(161,80,143,1,0x28465f);
  if (!marking && selectedPlace==LAST_FALL) {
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
  text(161,155,DIM,1,"DEATHS %d",p->deaths);
  box(12,179,296,15,0x21354d);
  if (marking) {
    text(-1,183,PINK,1,"ARROWS MOVE   L1 R1 SKIP 8   X CENTER ON ME");
    text(-1,201,WHITE,1,"A SAVE WAYPOINT AND TRACK    B CANCEL");
    text(-1,218,DIM,1,"ONE PERSONAL WAYPOINT PER ISLAND");
  } else {
    text(-1,183,TEAL,1,"X %s    A PLACE WAYPOINT    B BACK",
         tracking==TRACK_PLACE+selectedPlace ? "UNTRACK" : "TRACK");
    text(-1,201,WHITE,1,"LEFT BEACON    RIGHT JOURNAL    UP DOWN PICK");
    text(-1,218,DIM,1,"%s",fall.cause ? "ORANGE X LAST FALL   PINK CAMP   WHITE YOU" :
         "GOLD SEALS    PINK CAMP    WHITE YOU");
  }
}
static void bearing(Player *p,Place t) {
  if (!t.name) return;
  float dx=t.x+.5f-p->pos.x,dz=t.z+.5f-p->pos.z;
  float angle=remainderf(atan2f(dx,-dz)-p->yaw,2*PI);
  int d=(int)hypotf(dx,dz);
  const char *turn=d<3 ? "HERE" : fabsf(angle)<.18f ? "AHEAD" : angle<0 ? "LEFT" : "RIGHT";
  box(49,50,222,15,INK);
  if (tracking==TRACK_PLACE+LAST_FALL)
    text(-1,53,t.color,1,"%s   %s  %d   Y%d",t.name,turn,d,s.lastFall[me].y);
  else text(-1,53,t.color,1,"%s   %s  %d",t.name,turn,d);
  box(54,62,212,1,0x435577);
  box(158+(d<3 ? 0 : (int)(angle*103/PI)),61,5,3,t.color);
}
