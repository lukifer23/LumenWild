#pragma once
#include <stddef.h>
// Each court keeps one record. Clearing it gives the whole party a
// wearable relic. Leaving the arena never moves the player or their pack.
typedef struct {
  const char *name,*warning,*prize,*power;
  D glow,coat,trim;
} Keeper;
static const Keeper keepers[]={
  {"RIME STAG","A JUMP THE ICE RING","RIME TREAD","TAP A AGAIN IN THE AIR TO LEAP",
   0x89fffc,0x3465a4,0xe4fdff},
  {"CHORUS OWL","SIDESTEP THE BEAM","ECHO GLOVE","FASTER STRIKES   +1 MELEE DAMAGE",
   0xffcc6b,0x633987,0xf4c8ff},
  {"TIDE RAY","LEAVE THE RIPPLE","PEARL MASK","BREATHE UNDERWATER WITHOUT LIMIT",
   0xff97c4,0x095f80,0x54fccc},
  {"THORN KING","DODGE DIAGONALLY","BRIAR BUCKLE","1 BERRY SAVES A LIFE   45S RECHARGE",
   0xcaff64,0x235445,0xffb754}
};
static bool peaceful_hunt(void) { return s.mode==1 || s.mode==2; }
static V altar(int i) { return v(px[i]+.5f,s.court[i],pz[i]+.5f); }
static bool near_court(Player *p,int i) { return dist(p->pos,altar(i))<8; }
static bool in_arena(Player *p) {
  return s.hunt.area && present_player(p-s.p) &&
         dist(p->pos,altar(s.hunt.area-1))<=17;
}
static void toggle_relic(Player *p,int i) {
  int id=p-s.p;
  if ((unsigned)i>=4 || !(s.hunt.won&(1<<i))) return;
  s.hunt.relic[id].off^=1<<i;
  char note[44];
  snprintf(note,sizeof note,"%s   %s",keepers[i].prize,relic_on(id,i) ? "WORN" : "STOWED");
  msg(p,note);
  milestone=true;
}
static void relic_tick(Player *p) {
  if (!s.hunt.won) return;
  int id=p-s.p;
  Relics *r=&s.hunt.relic[id];
  if (r->burst) r->burst--;
  if (r->saved) r->saved--;
  if (r->briar) r->briar--;
  if (r->echo) r->echo--;
  if (r->bubbles) r->bubbles--;
  if (relic_on(id,PEARL) && !r->bubbles && get(eyes(p))==SEA) r->bubbles=15;
}
static bool save_with_briar(Player *p) {
  int id=p-s.p;
  Relics *r=s.hunt.relic+id;
  if (!relic_on(id,WEIR) || r->briar || !p->inv[BUSH]) return false;
  p->inv[BUSH]--;
  p->hp=2;
  r->briar=BRIAR_WAIT;
  r->saved=25;
  msg(p,"BRIAR SAVED YOU   -1 BERRY   2 HP");
  milestone=true;
  return true;
}
static void hunt_end(void) {
  Hunt *h=&s.hunt;
  memset(&h->area,0,sizeof *h - offsetof(Hunt,area));
  s.crit[GUARDIAN].hp=0;
  s.crit[GUARDIAN].wait=1300;
  milestone=true;
}
static void hunt_finished(void) {
  Hunt *h=&s.hunt;
  int i=h->area-1;
  bool unlocked=!h->best[i];
  D ticks=h->age ? h->age : 1;
  bool faster=unlocked || ticks<h->best[i];
  if (faster) h->best[i]=ticks;
  h->won|=1<<i;
  h->cleared=s.tick;
  for (int j=0;j<N;j++) {
    Player *p=s.p+j;
    if (challenging(j) && in_arena(p) && unlocked) p->score+=200;
    char line[44];
    if (unlocked)
      snprintf(line,sizeof line,"%s EARNED   %s",keepers[i].prize,challenging(j) ? "+200 SCORE" : "CREW REWARD");
    else
      snprintf(line,sizeof line,"%s   %u.%u S   %s",keepers[i].name,
               ticks/30,ticks%30/3,faster ? "NEW BEST" : "CLEARED");
    msg(p,line);
  }
  hunt_end();
}
static void leave_hunt(int id,const char *note) {
  Hunt *h=&s.hunt;
  h->party&=~(1<<id);
  h->struck&=h->party;
  h->vitality[id]=0;
  if (note) msg(s.p+id,note);
  if (!h->party) hunt_end();
}
// Never clear a floor, edit a player build or displace an actor to fit
// the model. The replacement wisp is excluded from its own spawn test.
static bool summon_site(Player *p,int i,V *pos) {
  Mob *m=s.crit+GUARDIAN;
  for (int n=0;n<19;n++) {
    int k=n-1;
    V q=add(altar(i),n ? v(k%3-1,.05f,outward(i)*((k/3%3+1)*(k<9 ? 1 : -1))) :
                         v(0,1.05f,0));
    if (terrain_overlap(q,guardianBody) || get(q)==SEA ||
        actor_collision(q,guardianBody,NULL,m)) continue;
    V target=add(q,v(0,.9f,0));
    if (trace(eyes(p),add(target,mul(eyes(p),-1)),1,BODY_RAY).k>=0) continue;
    *pos=q;
    return true;
  }
  return false;
}
static void hunt_command(Player *p,int i) {
  Hunt *h=&s.hunt;
  int id=p-s.p;
  if (training || s.loss || !present_player(id)) return;
  if (i>=4 && i<8) {
    if (challenging(id) && i-4==h->area-1) leave_hunt(id,"LEFT THE CHALLENGE");
    return;
  }
  if ((unsigned)i>=4 || !boon(i)) { msg(p,"CLAIM THE COURT SEAL FIRST"); return; }
  if (!near_court(p,i)) { msg(p,"GO TO THE MARKED COURT"); return; }
  if (get(eyes(p))==SEA || s.far.sailing[id]) { msg(p,"START ON DRY LAND"); return; }
  if (raiding()) { msg(p,"THE RAID COMES FIRST"); return; }
  Mob *m=s.crit+GUARDIAN;
  if (h->area) {
    if (h->area!=i+1) { msg(p,"ANOTHER GUARDIAN IS AWAKE"); return; }
    if (h->roster&(1<<id)) { msg(p,"WAIT FOR THE NEXT CHALLENGE"); return; }
    h->capacity+=22;
    m->hp+=22;
    // A newcomer gets a full warning before the first attack.
    if (h->phase==WINDUP || h->phase==RELEASING) h->struck|=1<<id;
  } else {
    V q;
    if (m->kind!=2 || !summon_site(p,i,&q)) { msg(p,"CLEAR SPACE AROUND THE ALTAR"); return; }
    h->area=i+1;
    h->entered|=1<<i;
    h->phase=ROAMING;
    h->timer=34;
    h->capacity=62+14*i;
    *m=(Mob){.pos=q,.kind=2,.a=atan2f(p->pos.x-q.x,q.z-p->pos.z),.hp=h->capacity};
  }
  h->party|=1<<id;
  h->roster|=1<<id;
  h->vitality[id]=3;
  msg(p,peaceful_hunt() ? "3 CHANCES   R2 STRIKE WHEN OPEN" : "STAY NEAR   R2 STRIKE WHEN OPEN");
  milestone=true;
}
