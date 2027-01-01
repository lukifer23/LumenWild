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
    text(-1,90,spirits_gone() ? TEAL : PINK,1,"%s",spirits_gone() ? "WISPS NO LONGER HUNT AT NIGHT" : "DANGER NIGHTS ARE ON");
    text(-1,113,GOLD,1,"DAY %d   SCORE %d   DEATHS %d",s.days+1,p->score,p->deaths);
    text(-1,128,WHITE,1,"DEEDS %d/6   SEALS %d/4",badges(),s.seals);
    text(-1,153,TEAL,1,"%s",badges()==6 ? "ISLE KEEPER   UP TO FLY" : "FINISH THE JOURNAL TO FLY");
    if (!s.court[0]) text(-1,181,DIM,1,"B RETURN TO YOUR ISLAND");
    else if (s.seals==4) text(-1,181,TEAL,1,"ATLAS   L1 R1 PICK A COURT   Y TRAVEL");
    else {
      text(-1,175,WHITE,1,"FOUR SEALS UNLOCK FAST TRAVEL");
      text(-1,190,GOLD,1,"X GUIDE TO LAST SEAL   %s",tracking==3 ? "ON" : "OFF");
    }
    return;
  }
  text(-1,44,GOLD,1,"RESTORE THE CAMP BEACON");
  text(-1,59,WHITE,1,"%s",core ? "STAR CORE READY" : glowdeep() ? "CAVE 68 58   R2 MINE BOTH ROOSTS" : "R2 MINE COPPER AND SUNSTONE BELOW");
  text(-1,72,TEAL,1,"%s",glowdeep() ? "SELECT CAVE MAP   DOWN WORKBENCH" : "DOWN FOR WORKBENCH");
  text(-1,86,p->inv[PICK] || core ? TEAL : WHITE,1,"DRILL   3 COPPER + 4 PLANKS");
  text(-1,99,core ? TEAL : WHITE,1,"CORE    3 COPPER + 3 SUNSTONE");
  text(-1,112,DIM,1,"PACK   %d COPPER   %d SUNSTONE",p->inv[COPPER],p->inv[STAR]);
  text(-1,131,GOLD,1,"%s",s.court[0] && s.mode!=2 ? "L2 RING BELLS   TAKE ANY THREE SEALS" : "L2 TAKE ANY THREE GOLD SEALS");
  for(int i=0;i<4;i++) {
    bool live=sealed(i);
    text(56+108*(i%2),145+13*(i/2),live ? WHITE : TEAL,1,"%3d %3d  %s",px[i],pz[i],
         !live ? "TAKEN" : locked_court(i) ? "BELL" : "OPEN");
  }
  text(-1,175,s.seals>=3 && core ? TEAL : WHITE,1,"L2 USE CORE AT CAMP 64 64");
  text(-1,193,GOLD,1,"X ROUTE GUIDE   %s",tracking==3 ? "ON" : "OFF");
}
static void beacon_course(Player *p) {
  if (s.loss || (s.won && (!s.court[0] || s.seals==4))) return;
  int x=64,y=18,z=64;
  const char *goal="CAMP ALTAR";
  int recipe=beacon_recipe(p);
  if (recipe>=0) {
    route_line(TEAL,"%s   CRAFT %s",bench_focus(p)==recipe ? "DOWN" : "DOWN   FIND",names[recipes[recipe].out]);
    return;
  }
  int needs=mine_needs(p);
  if (mine_here(p)>=0 && !(needs==WANT_EXIT && at_mine_exit(p))) {
    mine_bearing(p,needs);
    return;
  }
  if (!s.won && !p->inv[CORE]) {
    if (!p->inv[PICK] && p->inv[BOARD]<4) {
      route_line(GOLD,"MINE CEDAR   CRAFT 4 PLANKS");
      return;
    }
    if (!glowdeep() || p->pos.y<14) {
      route_line(GOLD,"R2 MINE   COPPER %d/3   SUNSTONE %d/3",min(3,p->inv[COPPER]),min(3,p->inv[STAR]));
      return;
    }
    goal="CAVE"; x=MOUTH; z=58;
  } else if (s.seals<3 || s.won) {
    float nearest=1000;
    goal="SEAL";
    for(int i=0;i<4;i++) if (sealed(i)) {
      float d=hypotf(px[i]+.5f-p->pos.x,pz[i]+.5f-p->pos.z);
      if(d<nearest) { nearest=d; x=px[i]; y=s.court[i]; z=pz[i]; if(s.court[i]) goal=courts[i]; }
    }
  }
  WalkCue cue=walk_toward(p,v(x+.5f,y,z+.5f),z!=58);
  float angle=cue.turn;
  int distance=cue.steps;
  const char *turn=distance<3 ? (z==58 ? "DESCEND" : "L2 USE") :
    fabsf(angle)<.18f ? "AHEAD" : angle<0 ? "LEFT" : "RIGHT";
  if (hudStyle!=HUD_TEXT && distance>=3) route_line(GOLD,"%s  %dM",goal,distance);
  else route_line(GOLD,"%s %d %d   %s   %d",goal,x,z,turn,distance);
}
