#pragma once
#include "watchyard.h"
static void watch_plan(int wave) {
  // First light always comes down the north road on the introductory
  // green. Later waves fan out. Each gate has three reserved arrivals.
  static const int order[WATCH_SITES][WATCH_WAVES][4]={
    {{0,1},{1,0,3},{0,3,2,1}},
    {{1,3},{3,2,0},{1,0,2,3}},
    {{3,0},{2,1,3},{2,3,0,1}},
    {{2,0},{0,1,2},{3,1,0,2}}
  };
  LanternWatch *w=&watchRun;
  w->wave=wave;
  w->delay=wave==1 ? 270 : 210;
  w->count=wave+1+w->eclipse;
  w->alive=0;
  memset(w->gates,0,sizeof w->gates);
  for(int j=0;j<w->count;j++) {
    int k=j==3 && !w->eclipse && w->site>=2 ? 5 : j^1;
    int dir=order[w->site][wave-1][j%4];
    if(w->eclipse) {
      // Fill the spare lane, then double the first assault in wave 3.
      if(j==wave+1 && wave<3) {
        int used=0;
        for(int m=0;m<j;m++) used|=1<<order[w->site][wave-1][m];
        dir=0;
        while(used&(1<<dir)) dir++;
      }
      dir=(5+w->site-dir)%4;
    }
    w->gates[k]=1+dir;
  }
}
static void open_watch(int site,int focus,bool choose) {
  if (savefile[0] || client || listenfd>=0) return;
  front();
  training=true;
  arena=(Ring){0};
  bool dark=site>=WATCH_SITES;
  site%=WATCH_SITES;
  watchRun=(LanternWatch){.active=true,.choosing=choose,.site=site,.focus=focus,.health=WATCH_HEALTH};
  watch_load();
  watchRun.eclipse=dark && watch_open(site);
  s.tick=watchRun.eclipse ? 6600 : 6280;
  s.days=0;
  for(int i=0;i<N;i++) in[i]=(Cmd){.slot=-1};
  for(int i=0;i<M;i++) s.crit[i]=(Mob){.kind=2,.wait=WATCH_LIMIT+60};
  build_watch(site);
  Player *p=self();
  p->pos=watch_gate(2,3,2);
  p->pos.y=RING_Y+.01f;
  p->yaw=.38f;
  p->pitch=-.10f;
  p->hurt=0;
  p->slot=0;
  memset(p->inv,0,sizeof p->inv);
  p->inv[BOARD]=watchRun.eclipse ? 6 : 10;
  p->inv[BUSH]=watchRun.eclipse ? 1 : 2;
  s.fitted[0]=HEADLAMP;
  s.brace[0].worn=1;
  if(focus) tune_charm(p,focus);
  p->ttl=0;
  watch_plan(1);
  next=(Cmd){.slot=-1};
  openpage(PLAY);
  resume_combat();
  freeze=1;
}
static void watch_arrive(void) {
  LanternWatch *w=&watchRun;
  for(int k=0;k<WATCH_SLOTS;k++) if(w->gates[k]) {
    Mob *m=s.crit+FIRST_WISP+k;
    // A traveler across a seam can occupy two candidates. Six reserved
    // cells leave space for both arrivals on the double Eclipse gate.
    for(int j=0;j<6;j++) {
      V q=watch_gate(w->gates[k]-1,WATCH_WALL-1-j/3,j%3==0 ? 0 : j%3==1 ? 1 : -1);
      if(mob_blocked(m,q)) continue;
      V target=k%2 ? watch_center() : self()->pos;
      // Even a player waiting inside a gate gets a full warning
      // before a newcomer can deal damage on its first contact.
      *m=(Mob){.kind=2,.hp=3,.pos=q,.a=atan2f(target.x-q.x,q.z-target.z),.wait=16};
      w->taunt[k]=0;
      w->alive++;
      w->spawned++;
      w->cues|=LAMP_GATE;
      w->gates[k]=0;
      break;
    }
  }
}
static bool beside_lamp(void) {
  V eye=eyes(self()),center=watch_center();
  if(dist(self()->pos,center)>2.85f) return false;
  V delta=add(add(center,v(0,1,0)),mul(eye,-1));
  Hit h=trace(eye,delta,1,BODY_RAY);
  return h.k==idx(RING_X,RING_Y+1,RING_Z) || h.k==idx(RING_X,RING_Y,RING_Z);
}
static void watch_repair(void) {
  LanternWatch *w=&watchRun;
  Player *p=self();
  if(w->health>=WATCH_HEALTH) { msg(p,"LAMP FULL");return; }
  if(p->inv[STAR]<REPAIR_COST) { msg(p,"NEED 4 SUNSTONE   CLEAR TWO WISPS");return; }
  if(!beside_lamp()) { msg(p,"STAND BY THE LAMP TO MEND");return; }
  p->inv[STAR]-=REPAIR_COST;
  w->repairs++;
  w->cues|=LAMP_MEND;
  w->restore=26;
  w->health=min(WATCH_HEALTH,w->health+2);
  msg(p,"LAMP MENDED");
}
// A tap can bring either a threat or the beacon into view. Manual
// camera input cancels the turn. Neither action ever fires a shot.
static void watch_look(bool enemy) {
  LanternWatch *w=&watchRun;
  w->look=-1;
  if(!enemy) return;
  float nearest=1000;
  for(int j=FIRST_WISP;guard_row(j);j++) {
    Mob *m=s.crit+j;
    if(!m->hp) continue;
    float d=dist(m->pos,self()->pos);
    float rank=d+(can_reach(m,self()) ? 0 : 30);
    if(rank<nearest) { nearest=rank;w->look=j+1; }
  }
}
static bool watch_input(Cmd *c) {
  LanternWatch *w=&watchRun;
  if (arena.paused || w->choosing || watch_over()) return false;
  if (w->mend) {
    w->mend=false;
    watch_repair();
    c->bits&=~(ACT|USE|DIG|(DIG<<TAP_SHIFT));
  }
  if(c->bits&USE) w->building=11;
  c->slot=-1;
  if (fabsf(c->yaw)+fabsf(c->pit)>.0001f || (w->look>0 && s.crit[w->look-1].hp<=0)) w->look=0;
  if (w->look) {
    V aimAt=w->look<0 ? add(watch_center(),v(0,1,0)) : spirit_center(s.crit+w->look-1);
    Player *p=self();
    V delta=add(aimAt,mul(eyes(p),-1));
    float horizontal=hypotf(delta.x,delta.z);
    float turn=horizontal<.01f ? 0 : remainderf(atan2f(delta.x,-delta.z)-p->yaw,2*PI);
    float rise=limit(atan2f(delta.y,horizontal),-1.54f,1.54f)-p->pitch;
    c->yaw=limit(turn*.42f,-.19f,.19f);
    c->pit=limit(rise*.42f,-.09f,.09f);
    if (fabsf(turn)+fabsf(rise)<.018f) w->look=0;
  }
  return true;
}
static void watch_advance(void) {
  LanternWatch *w=&watchRun;
  ++arena.ticks;
  ++w->elapsed;
  // Stow the planks as the arrivals count down. Wait long enough
  // after L2 for each placement to finish before drawing the charm.
  if(w->building) w->building--;
  if(self()->mine) w->building=9;
  if(w->building || w->delay>48) w->draw=max(0,w->draw-1);
  else w->draw=min(8,w->draw+1);
  if(w->hit) w->hit--;
  if(w->breach) w->breach--;
  if(w->restore) w->restore--;
  if(!w->health || down(me)) return;
  if(w->delay && --w->delay) {
    if(w->delay<=90 && !(w->delay%30)) w->cues|=LAMP_COUNT;
    return;
  }
  watch_arrive();
  int left=0;
  for(int k=0;k<WATCH_SLOTS;k++) left+=s.crit[FIRST_WISP+k].hp>0;
  w->alive=left;
  w->cleared=w->spawned-left;
  if(w->cleared<w->wave*(w->wave+3+2*w->eclipse)/2) return;
  w->look=0;
  if(w->wave==WATCH_WAVES) {
    w->won=true;
    w->cues|=LAMP_WIN;
    watch_finish();
  } else {
    w->cues|=LAMP_REST;
    watch_plan(w->wave+1);
    give(self(),BOARD,4);
    give(self(),BUSH,1);
    msg(self(),"CLEAR   +4 PLANKS   +1 BERRY");
  }
}
static void watch_tick(void) {
  watch_advance();
  if(!watchRun.won && watch_over()) watchRun.cues|=LAMP_OUT;
}
