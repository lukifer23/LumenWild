#pragma once
// Read the authoritative result, including when a guest receives a tick
// after the button was released. Never synthesize a hit from intent.
static bool fight_target(int j) {
  return j>=0 && !fern(j) && !companion(j) && s.crit[j].kind<=2 && visible_mob(s.crit+j);
}
static const char *cause_tip[]={"","USE BOOTS OR GLIDE WITH A","HOLD A TO SWIM UP BEFORE AIR RUNS OUT",
  "Y EATS PIES THEN FRUIT OR BERRIES","R2 ATTACK   LANTERNS WARD OFF WISPS","DODGE THE FLASH THEN STRIKE"};
static void respawn_card(Player *p) {
  Impact h=s.impact[me];
  bool cot=p->homeX!=64 || p->homeY!=18 || p->homeZ!=66;
  V dest=spawn_position(p);
  cot=cot && at(p->homeX,p->homeY-1,p->homeZ)==BED &&
      abs(fl(dest.x)-p->homeX)<=4 && abs(fl(dest.z)-p->homeZ)<=4;
  dim(162);
  panel(24,37,272,166);
  box(31,44,258,2,PINK);
  text(-1,55,PINK,2,"%s",cause_name[h.cause]);
  text(-1,79,WHITE,1,"FELL AT X%d Y%d Z%d",fl(p->pos.x),fl(p->pos.y),fl(p->pos.z));
  text(-1,93,GOLD,1,"PACK KEPT    SCORE -%d",h.lost);
  text(-1,112,TEAL,1,"%s",cause_tip[h.cause]);
  box(40,130,240,24,0x244858);
  text(-1,138,WHITE,1,"A RESPAWN   %s  X%d Z%d",cot ? "COT" : "CAMP",fl(dest.x),fl(dest.z));
  text(-1,165,DIM,1,"%s",client ? "START LEAVE WORLD" : "START SAVE AND LEAVE");
  text(-1,182,TEAL,1,"%s",client || listenfd>=0 ? "CREW WORLD STILL RUNNING" : "WORLD PAUSED");
}
static void charm_meter(void) {
  Charm f=s.journey.charm[me];
  if (!f.equipped || (training && arena.paused)) return;
  int choice=f.equipped;
  D hue=focusBook[choice].color;
  bool ward=choice==TIDE_WARD;
  int total=ward ? WARD_TICKS : choice==STAR_ROD ? 15 : 13;
  int wait=ward ? f.guard : self()->cool;
  int x=5,y=204;
  plate(x,y,26,32,hue);
  D rim=wait ? 0x536588 : hue;
  for(int i=-6;i<=6;i++) {
    int size=choice==STAR_ROD ? 7-abs(i) : ward ? 6-i*i/9 : 5+i/3;
    if (choice==GALE_BELL && i>4) size=i>5 ? 1 : 7;
    box(x+12-size,y+12+i,2*size+1,1,rim);
    if (size>=4) box(x+14-size,y+12+i,2*size-3,1,lit(hue,92));
  }
  if (choice==STAR_ROD) box(x+11,y+9,3,7,WHITE);
  else box(x+10,y+10,4,4,wait ? DIM : GOLD);
  box(x+3,y+24,18,3,PURPLE);
  box(x+3,y+24,18*(total-min(wait,total))/total,3,wait ? DIM : hue);
}
static void combat_hud(int target,AimPixel cursor) {
  Impact h=s.impact[me];
  D age=s.tick-h.hurtTick;
  // A charging wisp can be outside the narrow handheld field of view.
  // Only point toward an imminent, unshielded attack with a clear path.
  Player *p=self();
  if (sun()<.36f && !s.won && !hearth_shelter(p->pos) && !p->hurt) {
    for (int j=0;j<M;j++) {
      Mob *m=s.crit+j;
      if (m->kind!=2 || !visible_mob(m) || !wisp_flare(j) ||
          dist(m->pos,p->pos)>2.4f || !can_reach(m,p) || nearby(p,LAMP)) continue;
      V d=add(m->pos,mul(p->pos,-1));
      float angle=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
      if (fabsf(angle)<.6f) continue;
      int x=angle<0 ? 5 : 241;
      box(x,112,74,16,0x5e2142);
      text(x+5,116,WHITE,1,"%s",angle<0 ? "< WISP LEFT" : "WISP RIGHT >");
      break;
    }
  }
  if (h.cause && age<30) {
    if (age<10) {
      int width=5-(int)age/2;
      box(0,0,SW,width,PINK); box(0,SH-width,SW,width,PINK);
      box(0,0,width,SH,PINK); box(SW-width,0,width,SH,PINK);
    }
    box(74,168,172,13,0x501f3c);
    text(-1,171,WHITE,1,"%s   -%d HP",cause_name[h.cause],h.pain);
  }
  bool hit=h.target && s.tick-h.hitTick<10;
  if (hit) {
    for(int i=6;i<=9;i++) for(int a=-1;a<=1;a+=2) for(int b=-1;b<=1;b+=2)
      box(cursor.x+a*i,cursor.y+b*i,2,2,GOLD);
    target=h.target-1;
  }
  if (!hit && (!fight_target(target) || (grazer_id(target) && !p->cool && !stroke.following))) return;
  if (guardian_id(target)) {
    if (hit && s.hunt.points[me]) {
      box(172,107,20,11,INK);
      text(175,109,GOLD,1,"-%d",s.hunt.points[me]);
    }
    if (p->cool>0 && challenging(me)) {
      int f=s.journey.charm[me].equipped;
      int ticks=f==GALE_BELL ? 13 : f==STAR_ROD ? 15 : relic_on(me,ECHO) ? 7 : 10;
      box(142,130,37,3,INK);
      box(143,131,35*(ticks-min(ticks,p->cool))/ticks,1,TEAL);
    }
    return;
  }
  Mob *m=s.crit+target;
  box(120,94,80,14,INK);
  text(124,97,hit ? GOLD : WHITE,1,"%s",m->hp<=0 ? "CLEAR" : hit ? "HIT" : stroke.following ? "AIM" : "R2");
  for(int j=0;j<3;j++) box(158+13*j,98,11,6,j<m->hp ? PINK : 0x443450);
  if (p->cool>0 && m->hp>0) {
    int focus=s.journey.charm[me].equipped;
    int ticks=focus==GALE_BELL ? 13 : focus==STAR_ROD ? 15 : 10;
    box(121,106,78*(ticks-min(ticks,p->cool))/ticks,2,TEAL);
  }
}
