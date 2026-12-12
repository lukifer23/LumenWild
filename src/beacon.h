#pragma once
// Derive the route from the authoritative blocks and the local backpack.
// No quest flags to drift out of sync after a trade or a co-op pickup.
static bool sealed(int i) {
  for(int y=1;y<H;y++) if(at(px[i],y,pz[i])==RELIC) return true;
  return false;
}
static void beacon_journal(void) {
  Player *p=self();
  bool core=p->inv[CORE] || s.won;
  if (s.won) {
    text(-1,48,GOLD,2,"DAWN RESTORED");
    text(-1,75,WHITE,1,"THE LANTERN ISLES ARE SAFE");
    text(-1,90,TEAL,1,"WISPS NO LONGER HUNT AT NIGHT");
    text(-1,113,GOLD,1,"DAY %d   SCORE %d   DEATHS %d",s.days+1,p->score,p->deaths);
    text(-1,128,WHITE,1,"DEEDS %d/6   SEALS %d/4",badges(),s.seals);
    text(-1,153,TEAL,1,"%s",badges()==6 ? "ISLE KEEPER   UP TO FLY" : "FINISH THE JOURNAL TO FLY");
    text(-1,181,DIM,1,"B RETURN TO YOUR ISLAND");
    return;
  }
  text(-1,44,GOLD,1,"RESTORE THE CAMP BEACON");
  text(-1,59,WHITE,1,"%s",glowdeep() ? "CAVE 68 58   R2 MINE BOTH ROOSTS" : "R2 MINE COPPER AND SUNSTONE BELOW");
  text(-1,72,TEAL,1,"DOWN FOR WORKBENCH");
  text(-1,86,p->inv[PICK] || core ? TEAL : WHITE,1,"DRILL   3 COPPER + 4 PLANKS");
  text(-1,99,core ? TEAL : WHITE,1,"CORE    3 COPPER + 3 SUNSTONE");
  text(-1,112,DIM,1,"PACK   %d COPPER   %d SUNSTONE",p->inv[COPPER],p->inv[STAR]);
  text(-1,131,GOLD,1,"L2 TAKE ANY THREE GOLD SEALS");
  for(int i=0;i<4;i++) {
    bool live=sealed(i);
    text(56+108*(i%2),145+13*(i/2),live ? WHITE : TEAL,1,"%3d %3d  %s",px[i],pz[i],live ? "OPEN" : "TAKEN");
  }
  text(-1,175,s.seals>=3 && core ? TEAL : WHITE,1,"L2 USE CORE AT CAMP 64 64");
  text(-1,193,GOLD,1,"X ROUTE GUIDE   %s",tracking==3 ? "ON" : "OFF");
}
static void beacon_course(Player *p) {
  if (s.won || s.loss) return;
  int x=64,z=64;
  const char *goal="CAMP ALTAR";
  if (!p->inv[CORE]) {
    bool drill=p->inv[PICK];
    if (p->inv[COPPER]>=3 && (drill ? p->inv[STAR]>=3 : p->inv[BOARD]>=4)) {
      text(-1,53,TEAL,1,"DOWN   CRAFT %s",drill ? "STAR CORE" : "DRILL");
      return;
    }
    if (!drill && p->inv[BOARD]<4) {
      text(-1,53,GOLD,1,"MINE CEDAR   CRAFT 4 PLANKS");
      return;
    }
    if (!glowdeep() || p->pos.y<14) {
      text(-1,53,GOLD,1,"R2 MINE   COPPER %d/3   SUNSTONE %d/3",min(3,p->inv[COPPER]),min(3,p->inv[STAR]));
      return;
    }
    goal="CAVE"; x=MOUTH; z=58;
  } else if (s.seals<3) {
    float nearest=1000;
    for(int i=0;i<4;i++) if (sealed(i)) {
      float d=hypotf(px[i]+.5f-p->pos.x,pz[i]+.5f-p->pos.z);
      if(d<nearest) { nearest=d; x=px[i]; z=pz[i]; }
    }
    goal="SEAL";
  }
  float dx=x+.5f-p->pos.x,dz=z+.5f-p->pos.z;
  float angle=remainderf(atan2f(dx,-dz)-p->yaw,2*PI);
  int distance=(int)hypotf(dx,dz);
  const char *turn=distance<3 ? (z==58 ? "DESCEND" : "L2 USE") :
    fabsf(angle)<.18f ? "AHEAD" : angle<0 ? "LEFT" : "RIGHT";
  text(-1,53,GOLD,1,"%s %d %d   %s   %d",goal,x,z,turn,distance);
}
