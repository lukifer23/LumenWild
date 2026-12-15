#pragma once
// Give the center to the approaching face and the timing mark. This
// trial has no inventory, mining or world hints competing for space.
static void catch_row(int y) {
  for(int i=0;i<6;i++) {
    int x=82+i*26;
    int grade=arena.marks[i];
    bool active=i==arena.cleared && !ring_over();
    D c=grade==2 ? GOLD : grade ? TEAL : active ? WHITE : 0x476080;
    for(int v=-6;v<=6;v++) {
      int w=6-abs(v);
      box(x+13-w,y+v,2*w+1,1,c);
      if(w>1) box(x+15-w,y+v,2*w-3,1,grade ? lit(c,150) : INK);
    }
    if(grade==2) { box(x+13,y-2,1,5,WHITE);box(x+11,y,5,1,WHITE); }
    else if(grade) box(x+12,y-1,3,3,WHITE);
    else if(active && s.tick%24<16) box(x+12,y-1,3,3,PINK);
  }
}
static void mirror_hud(void) {
  Player *p=self();
  if(arena.paused || ring_over()) {
    bool win=arena.cleared==6;
    int n=s.brace[me].perfect;
    dim(159);
    panel(18,25,284,191);
    text(-1,40,win ? GOLD : TEAL,2,"%s",arena.paused ? "TRIAL PAUSED" :
         win ? n==6 && !arena.mistakes ? "FLAWLESS" : "SUNBRACE" : down(me) ? "WISP STRIKE" : "TIME UP");
    catch_row(74);
    text(-1,91,WHITE,1,"%d CAUGHT   %d PERFECT   %d MISSED",arena.cleared,n,arena.mistakes);
    text(-1,108,TEAL,1,"%d.%d SECONDS",arena.ticks/30,arena.ticks/3%10);
    if(ringBook.ticks)
      text(-1,130,GOLD,1,"%s   %u GOLD   %u MISSES   %u.%u S",arena.newBest ? "NEW BEST" : "BEST",
           ringBook.perfect,ringBook.misses,ringBook.ticks/30,ringBook.ticks/3%10);
    else text(-1,130,TEAL,1,"TAP B WHEN THE EYES FLASH");
    text(-1,160,WHITE,1,"%s    B TITLE",arena.paused ? "A RESUME" : "A TRY AGAIN");
    text(-1,190,arena.recordError ? PINK : DIM,1,"%s",arena.recordError ?
         "CHECK PROFILE   BEST NOT SAVED" : "PRACTICE   NO ISLAND SAVED");
    return;
  }
  if(!arena.ready) {
    panel(24,10,272,58);
    text(-1,20,GOLD,2,"SUNBRACE");
    text(-1,45,WHITE,1,"FACE SIX WISPS   DEFENSE ONLY");
    if(ringBook.ticks) text(-1,56,TEAL,1,"BEST  %u GOLD   %u MISSES   %u.%u S",
          ringBook.perfect,ringBook.misses,ringBook.ticks/30,ringBook.ticks/3%10);
    else text(-1,56,DIM,1,"PRACTICE   NO ISLAND REQUIRED");
    panel(22,155,276,77);
    text(-1,164,WHITE,1,"RIGHT STICK   TURN ON THE GOLD TILE");
    text(-1,179,TEAL,1,"TAP B ON FLASH    RELEASE TO REARM");
    text(-1,193,GOLD,1,"A GOLD CATCH RESTORES ONE HEART");
    text(-1,215,WHITE,1,"A BEGIN   X RING   Y LANTERN WATCH");
    return;
  }
  vitals(p);
  int seconds=(RING_TIME-arena.ticks+29)/30;
  plate(220,4,95,25,GOLD);
  text(225,9,GOLD,1,"SUNBRACE %d/6",arena.cleared);
  text(225,18,seconds<15 ? PINK : WHITE,1,"%02d:%02d   %d GOLD",seconds/60,seconds%60,s.brace[me].perfect);
  plate(79,32,162,21,0x617398);
  catch_row(42);
  Mob *m=s.crit+FIRST_WISP+arena.cleared;
  int j=wisp_threat(p,true);
  if(arena.delay) {
    bool gold=arena.marks[arena.cleared-1]==2;
    plate(88,61,144,18,gold ? GOLD : TEAL);
    text(-1,66,gold ? GOLD : TEAL,1,"%s",gold ? "PERFECT CATCH" : "CAUGHT");
    float turn=remainderf(gate_heading(arena.cleared)-p->yaw,2*PI);
    bool ready=fabsf(turn)<.41f;
    plate(100,86,120,16,ready ? TEAL : PINK);
    text(-1,90,ready ? TEAL : WHITE,1,"%s",ready ? "NEXT   AHEAD" :
         turn<0 ? "< NEXT LEFT" : "NEXT RIGHT >");
  } else {
    V d=add(m->pos,mul(p->pos,-1));
    float angle=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
    bool centered=fabsf(angle)<.48f;
    const char *guide=angle<0 ? "< TURN LEFT" : "TURN RIGHT >";
    if(centered) guide=j>=0 ? "FLASH" : "HOLD STEADY";
    if(j<0 || !face_wisp(p,m)) {
      plate(101,61,118,17,centered ? TEAL : PINK);
      text(-1,66,centered ? TEAL : WHITE,1,"%s",guide);
    }
  }
  if(s.impact[me].cause && s.tick-s.impact[me].hurtTick<29) {
    plate(97,152,126,16,PINK);
    text(-1,156,PINK,1,"MISS   -%d HP",s.impact[me].pain);
  }
  brace_meter(p,j);
  plate(24,203,272,31,TEAL);
  text(-1,209,WHITE,1,"RIGHT STICK TURN   A FACE   B CATCH");
  text(-1,221,GOLD,1,"GOLD TIMING   +1 HP     START PAUSE");
}
