#pragma once
static int gateSource,gateDestination,awaitingGate=-1;
static D shownGates,requestedGate;
static void open_gates(int source) {
  openpage(WAYGATES);
  gateSource=source;
  shownGates=gateRevision;
  cur=0;
  for (int i=0;i<gateCount;i++) if (waystones[i]==source) { cur=i; break; }
  if (gateCount>1) cur=(cur+1)%gateCount;
  gateDestination=gateCount ? waystones[cur] : -1;
  freeze=1;
}
static bool gate_use(Player *p,Hit h,Cmd *c,int npc) {
  if (npc>=0 || (c->bits&DOWN) || s.anglers[me].timer || training || cast_cell(p,h)>=0) return false;
  int k=gate_aim(p,h);
  if (k<0) return false;
  c->bits&=~USE;
  if (s.far.sailing[me]) msg(p,"STEP ASHORE FIRST");
  else if (in_sight(p,h,6)>=0) msg(p,"CLEAR THE VIEW TO THE WAYGATE");
  else open_gates(k);
  return true;
}
static void gate_action(int dy,int dx,int ok,int back,int tab) {
  if (back) { openpage(PLAY); freeze=1; return; }
  if (shownGates!=gateRevision) {
    if (!gate_stride(gateSource)) { openpage(PLAY); msg(self(),"WAYGATE DISMANTLED"); freeze=1; }
    else { open_gates(gateSource); warn("GATES CHANGED   CHECK NEW DESTINATION"); }
    return;
  }
  if ((dx || dy) && gateCount>1) {
    int step=(dy ? dy : dx)>0 ? 1 : -1;
    do cur=(cur+step+gateCount)%gateCount; while(waystones[cur]==gateSource && gateCount>1);
    gateDestination=waystones[cur];
    notice[0]=0;
  }
  if (tab && gateDestination>=0) {
    openpage(PLAY);
    sendop(MARK,gateDestination%(W*W)+1);
    tracking=TRACK_PLACE+MY_PIN;
    freeze=1;
  } else if (ok && gateCount>1) {
    const char *error=gate_exit(self(),gateDestination,NULL);
    if (error) { warn(error); return; }
    awaitingGate=gateDestination;
    requestedGate=s.tick;
    if (tracking==TRACK_PLACE+MY_PIN && pin_column(&s,me)==gateDestination%(W*W)+1)
      tracking=0;
    openpage(PLAY);
    sendop(WAY_TRIP,gateDestination);
    freeze=1;
  }
}
static void gate_panel(void) {
  int k=gateDestination;
  box(0,0,SW,SH,0x091423);
  text(13,9,GOLD,2,"WAYGATES");
  text(181,13,TEAL,1,"%d BUILT",gateCount);
  text(264,13,DIM,1,"B BACK");
  if (shownGates!=gateRevision || (unsigned)k>=SZ) {
    panel(20,78,280,80);
    text(-1,100,GOLD,1,"GATES CHANGED WHILE YOU WERE HERE");
    text(-1,127,WHITE,1,"A REFRESH   B BACK");
    return;
  }
  int x=k%W,z=k/W%W;
  atlas_relief(x,z,false);
  for(int i=0;i<gateCount;i++) map_dot(waystones[i]%W,waystones[i]/W%W,TEAL);
  int ax=chart_x(gateSource%W),az=chart_z(gateSource/W%W);
  int bx=chart_x(x),bz=chart_z(z);
  int span=max(abs(ax-bx),abs(az-bz));
  for(int i=1;i<span;i+=5) {
    int x0=17+ax+(bx-ax)*i/span,z0=38+az+(bz-az)*i/span;
    box(x0-1,z0-1,4,4,INK); box(x0,z0,2,2,GOLD);
  }
  map_dot(gateSource%W,gateSource/W%W,WHITE);
  if (k!=gateSource) map_dot(x,z,GOLD);
  text(14,178,WHITE,1,"HERE  X%d Z%d",gateSource%W,gateSource/W%W);
  if (gateCount==1) {
    text(161,40,GOLD,1,"BUILD A SECOND GATE");
    text(161,59,WHITE,1,"1 SUNSTONE   2 LANTERNS");
    text(161,74,WHITE,1,"4 PLANKS   3 CUT STONE");
    Blueprint b=blueprint(WAYGATE);
    for(int i=0;i<b.n;i++) {
      int u=217+17*b.parts[i].x, v0=150-16*b.parts[i].y;
      box(u,v0,16,15,tint[b.parts[i].block]);
      box(u,v0,16,3,lit(tint[b.parts[i].block],170));
    }
    text(-1,197,TEAL,1,"START THEN L1   SELECT THE WAYGATE PLAN");
    text(-1,219,WHITE,1,"L2 ON A FRAME TO TRAVEL   X PIN HERE");
    return;
  }
  int from=max(0,min(cur-2,gateCount-6));
  text(161,37,DIM,1,"X     Y    Z     BLOCKS");
  for(int i=from;i<min(from+6,gateCount);i++) {
    int y=51+18*(i-from),t=waystones[i];
    int blocks=(int)dist(threshold(gateSource),threshold(t));
    if (i==cur) { box(154,y-4,155,15,0x20445a); box(154,y-4,2,15,GOLD); }
    text(160,y,i==cur ? GOLD : t==gateSource ? WHITE : DIM,1,"%3d   %2d   %3d",t%W,t/(W*W),t/W%W);
    if (t==gateSource) text(269,y,WHITE,1,"HERE");
    else text(264,y,i==cur ? GOLD : TEAL,1,"%4d",blocks);
  }
  text(161,163,DIM,1,"UP DOWN   %d OF %d",cur+1,gateCount);
  const char *error=gate_exit(self(),k,NULL);
  if (error || notice[0]) text(-1,197,PINK,1,"%s",error ? error : notice);
  else {
    int i=coast_at(threshold(k));
    text(-1,197,GOLD,1,"%s   %d BLOCKS",i<0 ? "HOME ISLAND" : coasts[coast_kind(s.far.layout,i)].name,
         (int)dist(threshold(gateSource),threshold(k)));
  }
  box(0,211,320,29,0x182a41);
  text(-1,221,WHITE,1,"A TRAVEL   X PIN DESTINATION   B CANCEL");
}
