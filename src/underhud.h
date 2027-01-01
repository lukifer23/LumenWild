#pragma once
// The room's name and one line of advice as you enter. In the deep hall
// the Delver's health and next move take their place.
static const char *const underTip[UNDER_ROOMS]={
  "THE WAY DOWN   EACH ROOM HAS A RHYTHM","STAND BY THE PILLARS   CROSS AFTER A VOLLEY",
  "PLANKS DROP BEHIND YOU   KEEP JUMPING","WHEN A BLOCK RISES   WALK UNDER IT",
  "L2 LIGHT THE BRAZIER TO OPEN A WAY BACK","LURE ITS DRILL INTO A PILLAR","TAKE ONE PIECE OF GEAR FOR EACH WIN"};
static bool under_hud(Player *p) {
  static int shown=-1;
  static D since;
  int room=under_room(p->pos);
  const Under *u=&s.under;
  if (room<0) { shown=-1;return false; }
  if (room!=shown) { shown=room;since=s.tick; }
  if (room==DEEP_HALL && u->hp) {
    bool open=u->phase==OPENS,warn=u->phase==WINDS,cast=u->phase==RUSHES || u->phase==QUAKES;
    D accent=warn || cast ? 0xff8863 : open ? GOLD : TEAL;
    int next=delver_move();
    plate(220,4,95,25,accent);
    text(225,9,WHITE,1,"DELVER");
    text(292,9,WHITE,1,"%3d",u->hp);
    box(225,19,85,6,0x46314e);
    box(225,19,(85*u->hp+u->full-1)/u->full,6,u->flash>3 ? WHITE : accent);
    box(65,49,190,17,cast ? 0x683448 : INK);
    text(-1,53,accent,1,"%s",open ? "CORE OPEN   R2 NOW" : u->phase==STALKS ? "ARMORED   KEEP MOVING" :
         next==DO_RUSH ? "RUSH   STEP ASIDE LATE" : next==DO_QUAKE ? "QUAKE   A JUMP THE RING" : "ROCKFALL   LEAVE THE MARKS");
    int total=warn ? wind_time() : open ? 54 : cast ? 60 : 44;
    box(66,63,188*min(total,u->timer)/total,2,accent);
    return true;
  }
  if (s.tick-since<110 && !s.loss) {
    box(21,46,278,25,INK);
    text(-1,49,GOLD,1,"%s",underRooms[room].name);
    text(-1,60,WHITE,1,"%s",room==DEEP_HALL && u->rest>(D)s.days ? "THE DELVER SLEEPS UNTIL TOMORROW" :
         room==BRAZIER_ROOM && (u->opened&WAY_OPEN) ? "THE STAIRS LEAD BACK TO THE GATEHOUSE" : underTip[room]);
  }
  return false;
}
