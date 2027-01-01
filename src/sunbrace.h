#pragma once
// Select the same target for movement, the warning, and the final hit.
// An explorer behind a camp ward or on a sky flight can't lure a wisp.
static Player *wisp_prey(Mob *m,float *range) {
  Player *best=NULL;
  float d=1000;
  for(int i=0;i<N;i++) {
    Player *p=s.p+i;
    if(!present_player(i) || aloft(i) || hearth_shelter(p->pos)) continue;
    float q=dist(m->pos,p->pos);
    if(q<d) { best=p;d=q; }
  }
  *range=d;
  return best;
}
static bool brace_free(Player *p) {
  int i=p-s.p;
  return s.brace[i].worn && !p->fly && !riding(i) && !aloft(i) &&
         !s.far.sailing[i] && !s.anglers[i].timer && get(p->pos)!=SEA && get(eyes(p))!=SEA;
}
static bool face_wisp(Player *p,Mob *m) {
  V d=add(m->pos,mul(p->pos,-1));
  // Sixty degrees either way. Aim horizontally even on a stair.
  float ahead=d.x*sinf(p->yaw)-d.z*cosf(p->yaw);
  return ahead>0 && 4*ahead*ahead>=d.x*d.x+d.z*d.z;
}
// A wisp cannot strike through a dock guide, a resident or another
// explorer. Use the same terrain and body sweep as a travelling spark.
static bool wisp_lane(int i,Player *p) {
  V from=add(s.crit[i].pos,v(0,.62f,0));
  V delta=add(add(p->pos,v(0,.8f,0)),mul(from,-1));
  int hit;
  return light_path(p-s.p,from,delta,i,1,&hit)>=1;
}
static int wisp_beat(int i);
static bool wisp_flare(int i);
static int strike_left(int i);
static float foe_reach(int i);
static bool spit_near(Player *p);
// How far away a blow in this many ticks can still connect.
static float blow_range(int i,int left) {
  int b=s.wild.breed[i];
  return foe_reach(i)+(b==BRUTE ? 0 : b ? 2.f : .034f*left);
}
// During the flash prefer the soonest blow. Pressing B outside the
// flash still raises the shield early, but only near a real threat.
static int wisp_threat(Player *p,bool flashing) {
  if(s.loss || !p->hp || !spirits_about() || hearth_shelter(p->pos)) return -1;
  float best=1000;
  int pick=-1;
  for(int i=0;i<M;i++) {
    Mob *m=s.crit+i;
    if(m->kind!=2 || guardian_id(i) || m->hp<=0 || (flashing && !wisp_flare(i))) continue;
    // The last invulnerable tick is followed immediately by a live
    // hit. Show the warning before recovery ends for that exact beat.
    int left=strike_left(i);
    if(left>54 || (!s.wild.breed[i] && sun()>=.36f)) continue;
    if(p->hurt>left || m->wait>left) continue;
    if(dist(p->pos,m->pos)>(flashing && !s.wild.breed[i] ? 2.4f : 4.f) ||
       hearth_shelter(m->pos) || !wisp_lane(i,p)) continue;
    float d;
    if(wisp_prey(m,&d)!=p) continue;
    // A nearby wisp which will connect takes priority over a more
    // distant flash that cannot close the gap in time.
    float order=d+4*left;
    if(d>blow_range(i,left)) order+=256;
    if(order<best) { best=order;pick=i; }
  }
  return pick>=0 && (raiding() || !nearby(p,LAMP)) ? pick : -1;
}
static void brace_tick(Player *p,int bits) {
  Sunbrace *b=s.brace+(p-s.p);
  if(!b->worn) return;
  if(b->cool) b->cool--;
  if(b->window) b->window--;
  if(b->flash && !--b->flash) b->target=b->grade=0;
  if(!b->window && (!(bits&BRACE_TAP) || b->cool)) return;
  if(!brace_free(p)) { b->window=0;return; }
  if((bits&BRACE_TAP) && !b->cool && p->hurt<=BRACE_OPEN && (wisp_threat(p,false)>=0 || spit_near(p))) {
    b->window=BRACE_OPEN;
    b->cool=BRACE_WAIT;
  }
}
static bool turn_wisp(Player *p,int i) {
  Sunbrace *b=s.brace+(p-s.p);
  Mob *m=s.crit+i;
  if(!b->window || p->hurt || !p->hp || !brace_free(p) || !face_wisp(p,m)) return false;
  bool perfect=b->window>BRACE_OPEN-BRACE_GOLD;
  bool unlock=!training && sunrise_count(&s)==SUN_GOAL-1;
  b->window=0;
  b->target=i+1;
  b->grade=perfect ? 2 : 1;
  b->flash=BRACE_SPARK;
  if(b->catches<UINT16_MAX) b->catches++;
  int old=p->hp;
  if(perfect) {
    if(b->perfect<UINT16_MAX) b->perfect++;
    p->hp=min(10,p->hp+1);
    b->cool=BRACE_SPARK;
  }
  // One catch per press, with a short grace period against swarms.
  p->hurt=10;
  float away=atan2f(m->pos.x-p->pos.x,p->pos.z-m->pos.z);
  land_blow(p,i,perfect ? 3 : 1,8,away);
  if(m->hp>0) m->wait=24;
  msg(p,unlock ? "SIX CATCHES   DAYBREAK OUTFIT EARNED" :
        !perfect ? "CAUGHT   WISP KNOCKED BACK" :
        old<p->hp ? "PERFECT CATCH   +1 HP" : "PERFECT CATCH");
  if(unlock) milestone=true;
  return true;
}
