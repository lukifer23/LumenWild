#pragma once
static const D medalHue[]={0x41607b,0xe09060,0xbcdfff,GOLD};
static const char *medalName[]={"OPEN","BRONZE","SILVER","GOLD"};
static void watch_badge(int x,int y,int grade) {
  D c=medalHue[grade];
  box(x-4,y+3,3,7,grade ? PINK : INK);
  box(x+2,y+3,3,7,grade ? 0xb54165 : INK);
  for(int j=-6;j<=6;j++) {
    int half=6-abs(j);
    box(x-half,y+j,half*2+1,1,c);
    if(half>1) box(x-half+2,y+j,half*2-3,1,grade ? lit(c,135) : INK);
  }
  if(grade) { box(x,y-3,1,7,WHITE);box(x-2,y,5,1,WHITE); }
}
static void watch_selector(void) {
  LanternWatch w=watchRun;
  const WatchSite *yard=watchSites+w.site;
  WatchSite t=*yard;
  for(int y=0;y<SH;y++) box(0,y,SW,1,w.eclipse ? mix(0x361638,0x101027,y) : mix(0x0b142b,0x18263d,y));
  if(w.eclipse) { t.light=PINK;t.ink=0x93426b; }
  text(10,10,w.eclipse ? 0xffb3c9 : GOLD,2,"LANTERN WATCH");
  text(185,14,w.eclipse ? PINK : DIM,1,"%s",w.eclipse ? "ECLIPSE   12 WISPS" : "SOLO   3 WAVES   2 MIN");
  plate(9,34,119,135,t.light);
  for(int j=-10;j<=10;j++) for(int i=-10;i<=10;i++) {
    int x=16+(i+10)*5,y=41+(j+10)*5,k=watch_tile(yard,i,0,j);
    D ground=tint[watch_tile(yard,i,-1,j)];
    box(x,y,5,5,lit(ground,!i || !j ? 172 : (i^j)&1 ? 92 : 99));
    if(k) {
      box(x,y,5,5,lit(tint[k],133));
      box(x,y,4,3,tint[k]);
    }
  }
  for(int j=0;j<4;j++) {
    int x=68+gateX[j]*47,y=93+gateZ[j]*47;
    box(x-2,y-2,5,5,INK);box(x-1,y-1,3,3,PINK);
  }
  box(63,88,11,11,INK);icon(65,90,BEAM,1);
  text(24,155,WHITE,1,"LEFT RIGHT  MAP");
  text(137,40,t.light,1,"%d/4   %s",w.site+1,t.name);
  for(int j=0;j<WATCH_SITES;j++) {
    int grade=0;
    for(int f=0;f<FOCUS_COUNT;f++)
      grade=max(grade,watch_medal(watchBook.best[j+(w.eclipse ? WATCH_SITES : 0)][f]));
    D shade=medalHue[grade];
    int x=264+12*j;
    for(int k=-3;k<=3;k++) box(x-3+abs(k),43+k,7-abs(k)*2,1,shade);
    if(j==w.site) box(x-4,49,9,1,WHITE);
  }
  plate(135,55,175,44,t.ink);
  text(142,62,WHITE,1,"L1 R1   %s",focusBook[w.focus].name);
  for(int j=0;j<FOCUS_COUNT;j++) {
    int x=143+j*41;
    D color=focusBook[j].color;
    if(w.focus==j) {
      box(x,72,35,21,lit(color,61));
      box(x,94,35,2,color);
    }
    // The real equipped model, fitted to a miniature display stand.
    for(int y=70;y<96;y++) for(int n=x;n<x+35;n++) depth[y][n]=100;
    Lens l={v(0,0,0),v(1,0,0),v(0,1,0),v(0,0,-1),NULL};
    V q=v((x+17-160)/100.f,(120-(j==PLAIN ? 88 : 84))/100.f,-focal/100);
    Joint prop=upright(q,PI+.18f);
    focus_model(l,prop,j,j==PLAIN ? .38f : j==STAR_ROD ? .19f : .255f,.16f,0);
  }
  WatchScore r=watchBook.best[watch_row()][w.focus];
  int grade=watch_medal(r);
  watch_badge(147,114,grade);
  if(grade) text(162,111,medalHue[grade],1,"%s  %d.%dS   LAMP %d/6",medalName[grade],r.ticks/30,r.ticks/3%10,r.flame);
  else text(162,111,DIM,1,"NO CLEAR WITH THIS KIT");
  text(138,133,GOLD,1,"EMBER SEEKS THE LAMP");
  text(138,147,0xe896ff,1,"VIOLET CHASES YOU");
  text(138,161,WHITE,1,"HIT EMBER TO DRAW IT AWAY");
  plate(9,178,301,32,0x425574);
  text(-1,184,TEAL,1,"%s",w.recordError ? "CHECK PROFILE   RECORDS NOT SAVED" :
       w.recovered ? "PREVIOUS WATCH RECORDS RESTORED" :
       w.eclipse ? "DOUBLE LAMP DAMAGE   GUARD THE SIDES" : t.tip);
  text(-1,197,DIM,1,"R2 ATTACK   L2 COVER   B BRACE   Y EAT");
  text(-1,221,WHITE,1,"A BEGIN    X RING    %s    B TITLE",watch_open(w.site) ?
       w.eclipse ? "Y NORMAL" : "Y ECLIPSE" : "WIN FOR ECLIPSE");
}

static void watch_map(void) {
  LanternWatch *w=&watchRun;
  int x=290,y=57;
  plate(x-24,y-24,49,49,watchSites[w->site].light);
  for(int a=-10;a<=10;a++) for(int b=-10;b<=10;b++) {
    int k=at(RING_X+a,RING_Y,RING_Z+b);
    if (k!=AIR) box(x+2*a,y+2*b,2,2,k==BOARD ? 0xd49a61 : 0x495676);
  }
  box(x-2,y-2,5,5,w->hit ? PINK : GOLD);
  box(x-1,y-1,3,3,WHITE);
  for(int j=0;j<WATCH_SLOTS;j++) {
    Mob m=s.crit[FIRST_WISP+j];
    if (!w->gates[j] && !m.hp) continue;
    V p=w->gates[j] ? watch_marker(j) : m.pos;
    int u=x+roundf((p.x-RING_X-.5f)*2),v=y+roundf((p.z-RING_Z-.5f)*2);
    D c=j&1 ? 0xff9237 : 0xe08aff;
    if(w->gates[j] && w->delay%24<10) c=WHITE;
    if(m.hp && wisp_flare(FIRST_WISP+j)) c=PINK;
    box(u-1,v-1,3,3,c);
    if (j&1) { box(u-2,v,5,1,c);box(u,v-2,1,5,c); }
  }
  Player *p=self();
  int u=x+roundf((p->pos.x-RING_X-.5f)*2),v=y+roundf((p->pos.z-RING_Z-.5f)*2);
  for(int n=2;n<=4;n++) box(u+roundf(n*sinf(p->yaw)),v-roundf(n*cosf(p->yaw)),1,1,WHITE);
  box(u-1,v-1,3,3,TEAL);box(u,v,1,1,INK);
}
static void watch_result(void) {
  LanternWatch w=watchRun;
  WatchScore best=watchBook.best[watch_row()][w.focus];
  D color=w.won ? GOLD : arena.paused ? TEAL : PINK;
  dim(176);
  plate(14,15,292,210,color);
  text(-1,27,color,2,"%s",arena.paused ? "WATCH PAUSED" : w.won ? "LIGHT KEPT" :
        !w.health ? "LAMP OUT" : down(me) ? "WISP STRIKE" : "TIME UP");
  text(-1,50,WHITE,1,"%s   %s%s",watchSites[w.site].name,focusBook[w.focus].name,w.eclipse ? "   ECLIPSE" : "");
  box(29,65,262,1,0x415777);
  if (arena.paused) {
    text(-1,77,GOLD,1,"EMBER ATTACKS THE LAMP   HIT TO LURE");
    text(-1,90,WHITE,1,"L1 FACE LAMP   R1 FACE WISP   B BRACE");
    text(-1,103,WHITE,1,"R2 HIT OR MINE   L2 BUILD   Y EAT");
    text(-1,116,TEAL,1,"X BY LAMP   4 SUNSTONE MEND TWO LIGHTS");
    text(-1,140,GOLD,1,"GOLD   KEEP ALL SIX LIGHTS UNTOUCHED");
    text(-1,153,DIM,1,"SILVER   FINISH WITH FOUR OR MORE");
  } else {
    int grade=w.won ? watch_medal(watch_score()) : 0;
    if (grade) {
      watch_badge(69,82,grade);
      text(86,79,medalHue[grade],1,"%s    %s",medalName[grade],w.newBest ? "PERSONAL BEST" : "WATCH COMPLETE");
    } else text(-1,79,TEAL,1,"%s",!w.health ? "X NEAR THE LAMP TO MEND" :
               down(me) ? "Y EAT   B CATCH ON THE FLASH" : "UP SKIPS THE BUILD COUNTDOWN");
    text(-1,102,WHITE,1,"%d/%d WISPS   %d.%dS   LAMP %d/6",w.cleared,watch_total(),w.elapsed/30,w.elapsed/3%10,w.health);
    text(-1,115,WHITE,1,"MENDED %d   BRACES %d   LIGHTS LOST %d",w.repairs,s.brace[me].catches,w.lost);
    if(best.ticks) text(-1,140,TEAL,1,"%s   %s   %d.%dS    LAMP %d/6",
       w.recordError ? "SESSION" : "BEST",medalName[watch_medal(best)],best.ticks/30,best.ticks/3%10,best.flame);
    else text(-1,140,TEAL,1,"CLEAR THREE WAVES FOR A MEDAL");
    text(-1,155,w.recordError ? PINK : DIM,1,"%s",w.recordError ? "CHECK PROFILE   RECORD NOT SAVED" :
         w.unlocked ? "ECLIPSE OPEN   Y ON THE MAP TO TRY" :
         grade==3 ? "THE LAMP TOOK NO DAMAGE" : "GOLD   KEEP ALL SIX LIGHTS UNTOUCHED");
  }
  box(29,173,262,1,0x415777);
  text(-1,185,WHITE,1,"%s    Y MAPS    B TITLE",arena.paused ? "A RESUME" : "A RETRY");
  text(-1,203,w.won ? GOLD : DIM,1,"%s",w.won ? "X NEXT COURT" : "NO ISLAND SAVE USED");
}
static void watch_hud(void) {
  LanternWatch *w=&watchRun;
  if (arena.paused || watch_over()) { watch_result();return; }
  if (w->choosing) { watch_selector();return; }
  Player *p=self();
  int left=(WATCH_LIMIT-w->elapsed+29)/30;
  D c=w->hit ? PINK : w->restore ? TEAL : GOLD;
  plate(220,4,95,25,w->eclipse ? PINK : c);
  text(226,9,left<16 ? PINK : WHITE,1,"%s %d/3 %02d:%02d",w->eclipse ? "DARK" : "WAVE",w->wave,left/60,left%60);
  for(int k=0;k<WATCH_HEALTH;k++) {
    box(226+k*14,19,12,5,k<w->health ? c : 0x4f3451);
    if (k<w->health) box(227+k*14,19,10,1,WHITE);
  }
  watch_map();
  if (w->delay) {
    plate(14,35,239,32,watchSites[w->site].light);
    text(24,42,GOLD,1,"WAVE %d IN %d    UP TO START NOW",w->wave,(w->delay+29)/30);
    if(w->gates[1]) text(24,54,WHITE,1,"L2 BUILD   FIRST EMBER FROM %s",watchWind[w->gates[1]-1]);
  } else if(w->hit || w->restore || w->breach) {
    plate(81,36,158,15,c);
    text(-1,40,c,1,"%s",w->hit ? (w->eclipse ? "LAMP HIT   -2" : "LAMP HIT   -1") : w->restore ? "LAMP MENDED" : "COVER BROKEN");
  }
  plate(34,205,280,31,watchSites[w->site].ink);
  text(42,211,WHITE,1,"L2 COVER %2d   Y EAT %2d   SUNSTONE %2d   %2d/%d",p->inv[BOARD],p->inv[BUSH],p->inv[STAR],w->cleared,watch_total());
  bool mend=w->health<WATCH_HEALTH && p->inv[STAR]>=REPAIR_COST;
  text(42,223,mend ? TEAL : DIM,1,"%s",mend ? (beside_lamp() ?
      "X MEND LAMP  4 SUNSTONE    R1 FACE WISP" : "L1 FACE LAMP    X MEND WHEN NEAR") :
      "L1 FACE LAMP    R1 FACE WISP    B BRACE");
}
