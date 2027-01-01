#pragma once
// Rest is a deliberate solo action. The ordinary cot command remains
// available on a host, guest or timed run, even when resting is unavailable.
static int restBed=-1;
static D sleepStart;
static bool dozing;
enum { MORNING=DAY/48, DAWN_MS=1550 };
static bool sleep_hour(void) {
  return !training && !sky.active && !client && listenfd<0 && s.mode!=3 &&
         !s.loss && !down(me) && sun()<.36f;
}
static bool own_cot(Player *p,int k) {
  return valid_cell(k) && world[k]==BED && k%W==p->homeX &&
         k/(W*W)+1==p->homeY && k/W%W==p->homeZ;
}
static const char *rest_check(Player *p) {
  if (s.hunt.area) return "FINISH THE GUARDIAN CHALLENGE FIRST";
  if (s.raid.phase) return "SEE THE RAID THROUGH FIRST";
  if (!sleep_hour() || !own_cot(p,restBed) || aim(p).k!=restBed)
    return "FACE YOUR COT AT NIGHT";
  if (s.far.sailing[me] || s.anglers[me].timer || get(p->pos)==SEA)
    return "STAND ON DRY LAND";
  if (!p->ground && !p->fly) return "LAND BESIDE YOUR COT";
  if (s.mode==0 && p->food<2) return "EAT FIRST   NEED 2 FOOD";
  V bed=v(p->homeX+.5f,p->homeY+.05f,p->homeZ+.5f);
  if (!dry_clear(p,bed)) return "CLEAR TWO DRY BLOCKS OVER YOUR COT";
  if (!hearth_shelter(p->pos) && !nearby(p,LAMP))
    for (int i=0;i<M;i++) {
      Mob *m=s.crit+i;
      if (m->kind==2 && visible_mob(m) && dist(m->pos,p->pos)<7 && can_reach(m,p))
        return "WISP NEARBY   PLACE A LANTERN";
    }
  return NULL;
}
static bool rest_use(Player *p,Hit h,Cmd *c,int npc) {
  if (npc>=0 || !own_cot(p,h.k) || !sleep_hour() || s.anglers[me].timer || cast_cell(p,h)>=0)
    return false;
  c->bits&=~USE;
  restBed=h.k;
  const char *error=rest_check(p);
  if (error) msg(p,error);
  else { openpage(REST); dozing=false; freeze=1; }
  return true;
}
static int harvests,baked;
// A night can span thousands of ticks and more edits than fit into a
// single network packet. Sweep the map once. Changes still invalidate
// undo and dirty pages, but there are no remote clients or break effects.
static void tend_night(D delta) {
  int band=(SZ+179)/180;
  harvests=baked=0;
  for (int k=0;k<SZ;k++) {
    int a=world[k];
    if (a!=BAKING && a!=BROWNING && a!=CANE && a!=BUD && a!=SPROUT && a!=BLOOM) continue;
    bool crop=a==SPROUT || a==BLOOM;
    int end=crop ? FRUIT : a==CANE || a==BUD ? RIPE : READY;
    D period=end==READY || (crop && fast_crop(k)) ? 180 : crop ? 360 : 540;
    D offset=k/band;
    D first=(offset+period-1-s.tick%period)%period+1;
    int stage=a;
    for (D step=first;step<=delta && stage!=end;step+=period) {
      if (crop) {
        if (!watered(k)) {
          // Rain may end in the first part of a short summer night.
          D now=(s.tick+step)/day_scale();
          bool rain=!(s.far.rules&FAIR_SKIES) && now%DAY-(3000+hash(s.seed+now/DAY)%1800)<1050;
          if (!(rain && outdoors(k)) && hash(k+s.seed+s.tick+step)%3) continue;
        }
        if (stage==BLOOM && occupied_by(k%W,k/(W*W),k/W%W)) break;
        stage=stage==SPROUT ? BLOOM : FRUIT;
      } else stage++;
    }
    if (stage==a) continue;
    if (stage==READY) baked++;
    if (stage==FRUIT || stage==RIPE) harvests++;
    build_changed(k);
    world[k]=stage;
    refresh_column(k);
  }
}
static void rise(void) {
  dozing=false;
  openpage(PLAY);
  freeze=1;
  msg(self(),"GOOD MORNING   06:30");
}
static void rest_action(int ok,int back,D now) {
  if (dozing) {
    if (ok || back || now-sleepStart>=DAWN_MS) rise();
    return;
  }
  if (back) { openpage(PLAY); freeze=1; return; }
  if (!ok) return;
  Player *p=self();
  const char *error=rest_check(p);
  if (error) { warn(error); return; }
  D span=DAY*day_scale(),delta=span-s.tick%span+MORNING*day_scale();
  tend_night(delta);
  s.tick+=delta; s.days++;
  herd_morning();
  s.victoryTicks=max(0,s.victoryTicks-(int)delta);
  s.pinTime=max(0,s.pinTime-(int)delta);
  for (int i=0;i<M;i++) s.crit[i].wait=max(0,s.crit[i].wait-(int)delta);
  Charm *c=&s.journey.charm[me];
  c->guard=c->flight=c->flash=c->ripple=c->burst=c->target=0;
  s.jump[me]=(JumpWindow){0};
  s.hunt.relic[me].briar=0;
  p->mine=p->cool=p->hurt=0;
  p->hp=min(10,p->hp+4);
  p->food-=s.mode==0;
  p->ttl=0;
  dozing=true;
  sleepStart=now;
  dirty=milestone=true;
}
