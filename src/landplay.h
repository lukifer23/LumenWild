#pragma once
// Rules of the two new lands. Every entry point returns at once on the
// four older lands, which keep an all-zero record.
enum { BURN_EVERY=18, BREATH_TIME=210, BREATH_LIFT=135, DRAUGHT_TOP=21 };
typedef struct { U item,count; const char *title; } Offering;
static const Offering offerings[2][WICKS]={
  {{COPPER,6,"RIM BEACON"},{CHAR,8,"TUBE BEACON"},{STAR,2,"LAKE BEACON"}},
  {{GLASS,4,"CROWN BEACON"},{JADE,2,"CRYPT BEACON"},{WOOL,2,"REED BEACON"}}
};
static const struct { const char *name,*role,*landmark,*gift,*power; D hue,cloth; } wardens[2]={
  {"BRANNA","LAST SMITH","THE GREAT FORGE","HEART OF EMBER","NO BURNS   +1 DAMAGE TO NIGHT CREATURES",0xff9a4a,0x6a2f2c},
  {"OONA","FEN KEEPER","THE HOLLOW OAK","FEN CLOAK","SWIFT IN WATER AND PEAT   HUNTERS LOSE YOU",0x8fe8b4,0x35543f}
};
static const Offering *wick_fee(int i) { return &offerings[s.land.style-EMBERFALL][i]; }
static bool gifted(int seat,int style) { return s.land.style==style && s.land.gift[seat]; }
static Mob *warden_mob(void) {
  static Mob m;
  m=(Mob){.pos=warden_spot(s.land.style),.a=PI,.kind=TRADER,.hp=3,.wait=60};
  // Turn toward the nearest visitor.
  float near=36;
  for (int j=0;j<N;j++) if (s.p[j].active && s.p[j].hp) {
    V d=add(s.p[j].pos,mul(m.pos,-1));
    if (dot(d,d)<near) { near=dot(d,d);m.a=atan2f(d.x,-d.z); }
  }
  return &m;
}
static bool warden_aim(Player *p) {
  int seat=p-s.p;
  if (!new_land() || s.loss || aloft(seat) || riding(seat)) return false;
  V q=warden_spot(s.land.style),o=eyes(p),d=dir(p);
  if (fabsf(q.x-o.x)>6 || fabsf(q.z-o.z)>6 || fabsf(q.y-o.y)>5) return false;
  float t=target_range(o,d,warden_mob(),4.6f);
  return t>=0 && trace(o,d,t,BODY_RAY).k<0 && clip_players(seat,o,d,t)>=t;
}
static bool warden_near(Player *p) {
  return new_land() && dist(p->pos,warden_spot(s.land.style))<6.5f;
}
static int floor_under(Player *p) {
  int y=fl(p->pos.y-.08f);
  return inside(fl(p->pos.x),y,fl(p->pos.z)) ? at(fl(p->pos.x),y,fl(p->pos.z)) : AIR;
}
// The whole mountain breathes together, so one look at any vent is
// enough to time a climb.
static bool breathing(void) { return s.tick%BREATH_TIME<BREATH_LIFT; }
static bool draught(Player *p) {
  if (s.land.style!=EMBERFALL || !breathing()) return false;
  int x=fl(p->pos.x),y=fl(p->pos.y+.02f),z=fl(p->pos.z);
  for (int j=0;j<=DRAUGHT_TOP && y-j>0;j++) {
    int a=at(x,y-j,z);
    if (a==FUMAROLE) return true;
    if (a!=AIR) return false;
  }
  return false;
}
static void land_hazard(Player *p) {
  if (s.land.style!=EMBERFALL || p->fly || !p->hp) return;
  int seat=p-s.p;
  U *heat=&s.land.burn[seat];
  if (floor_under(p)!=MAGMA || !p->ground || gifted(seat,EMBERFALL)) { *heat=*heat>0 ? *heat-1 : 0;return; }
  // A third of a second to jump clear, then it burns in steps.
  if (++*heat>=BURN_EVERY) { *heat=BURN_EVERY/2;damage(p,2,BURN); }
}
static float land_pace(Player *p,bool water) {
  if (s.land.style!=MIREFEN) return 1;
  bool cloak=gifted(p-s.p,MIREFEN);
  if (water) return cloak ? 1.3f : 1;
  return !cloak && p->ground && !p->fly && floor_under(p)==PEAT ? .64f : 1;
}
// A cloaked explorer is only noticed close by or after striking first.
static bool unseen(Player *p,Mob *m,float d) {
  return s.land.style==MIREFEN && s.land.gift[p-s.p] && d>7.5f && !m->wait;
}
static void light_wick(Player *p,int i) {
  const Offering *o=wick_fee(i);
  char note[44];
  if (wick_lit(i)) { snprintf(note,sizeof note,"%s   LIT",o->title);msg(p,note);return; }
  if (s.mode!=2 && p->inv[o->item]<o->count) {
    snprintf(note,sizeof note,"%s NEEDS %d %s",o->title,o->count,names[o->item]);
    msg(p,note);
    return;
  }
  if (!change(wick_cell(i),WICK_LIT)) { msg(p,"BUSY - USE AGAIN");return; }
  if (s.mode!=2) p->inv[o->item]-=o->count;
  p->score+=150;
  milestone=true;
  int n=wicks_lit();
  if (n==WICKS) snprintf(note,sizeof note,"ALL THREE LIT   RETURN TO %s",wardens[s.land.style-EMBERFALL].name);
  else snprintf(note,sizeof note,"%s LIT   %d/3",o->title,n);
  allmsg(note);
  // After dark the nearest hunters come to look at a new fire.
  if (sun()<.36f && (s.mode==0 || s.mode==3) && !spirits_gone()) {
    int sent=0;
    for (int j=0;j<GUARDIAN && sent<2;j++) {
      Mob *m=s.crit+j;
      if (m->kind!=2 || m->hp<=0 || s.wild.breed[j]==BURROWER) continue;
      float a=(rnd()%628)*.01f;
      settle_mob(m,fl(p->pos.x+cosf(a)*9),fl(p->pos.z+sinf(a)*9));
      sent++;
    }
  }
}
static void warden_gift(Player *p) {
  int seat=p-s.p;
  if (!new_land() || !warden_near(p)) { msg(p,"RETURN TO THE KEEPER");return; }
  if (wicks_lit()<WICKS) { msg(p,"LIGHT ALL THREE BEACONS FIRST");return; }
  if (s.land.gift[seat]) { msg(p,"THE GIFT IS ALREADY YOURS");return; }
  s.land.gift[seat]=1;
  s.land.burn[seat]=0;
  p->score+=400;
  milestone=dirty=true;
  char note[44];
  snprintf(note,sizeof note,"%s IS YOURS",wardens[s.land.style-EMBERFALL].gift);
  msg(p,note);
}
