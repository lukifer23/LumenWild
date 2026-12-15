#pragma once
// A self-contained warm-up on the title screen. Use the same input,
// simulation, damage, sound and rendering paths as a normal island, with
// no save slot or network peer. Time only runs after the first strike.
enum { RING_TIME=90*30 };
typedef struct {
  int wave,cleared,ticks,delay;
  bool paused,mirror,ready,newBest,recordError,turning;
  int mistakes;
  U marks[6];
} Ring;
static Ring arena;
static int bestRing,ringBests[FOCUS_COUNT],ringLoadout;
typedef struct { D version,best[FOCUS_COUNT],ticks,perfect,misses,sum; } TrialBook;
static TrialBook ringBook;
typedef struct { D ticks,flame,lost,hp; } WatchScore;
typedef struct { D version,revision; WatchScore best[2*WATCH_SITES][FOCUS_COUNT]; D sum; } WatchBook;
static WatchBook watchBook;
static int watch_medal(WatchScore r);
static int watch_row(void) { return watchRun.site+(watchRun.eclipse ? WATCH_SITES : 0); }
static int watch_total(void) { return watchRun.eclipse ? 12 : 9; }
static bool watch_open(int site) {
  for(int i=0;i<FOCUS_COUNT;i++) if(watchBook.best[site][i].ticks) return true;
  return false;
}
static void watch_load(void);
static void watch_finish(void);
static void practice_cue(bool begin,float pitch);
static void read_ring_records(void);
static void finish_ring_record(void);
static void watch_hud(void);
static bool ring_over(void) {
  if(on_watch()) return watch_over();
  return arena.cleared>=6 || down(me) || arena.ticks>=RING_TIME;
}
static void ring_wave(void) {
  static const int gates[][2]={{0,-3},{-3,-4},{3,-4},{-4,2},{4,2},{0,-5}};
  for(int i=0;i<arena.wave;i++) {
    int index=arena.cleared+i;
    Mob *m=&s.crit[FIRST_WISP+index];
    // A barricade or explorer can occupy a gate. Try another open tile.
    for(int j=0;j<=121;j++) {
      int x=j ? (j-1)%11-5 : gates[index][0], z=j ? (j-1)/11-5 : gates[index][1];
      V q=v(RING_X+x+.5f,RING_Y+.12f,RING_Z+z+.5f);
      if (mob_blocked(m,q) || dist(q,self()->pos)<2) continue;
      m->pos=q;
      m->hp=3;
      m->wait=0;
      m->a=atan2f(self()->pos.x-q.x,q.z-self()->pos.z);
      break;
    }
  }
}
static float gate_heading(int i) {
  const float turn[]={0,.91f,-.76f,-2.15f,2.66f,.15f};
  return turn[i];
}
static void mirror_gate(void) {
  // First catch straight ahead. Learn quarter turns, then cross the
  // far side of the circle. No changes to the simulation attack clock.
  int i=arena.cleared;
  float angle=gate_heading(i);
  V p=self()->pos;
  Mob *m=s.crit+FIRST_WISP+i;
  V q=add(p,v(sinf(angle)*2.45f,.12f,-cosf(angle)*2.45f));
  *m=(Mob){.pos=q,.kind=2,.hp=1,.a=angle+PI};
  if(i) practice_cue(false,.92f+.078f*i);
}
static void start_practice(bool mirror) {
  if (savefile[0] || client || listenfd>=0) return;
  front();
  training=true;
  arena=(Ring){.wave=1,.mirror=mirror};
  read_ring_records();
  s.tick=6600;
  s.days=0;
  memset(in,0,sizeof in);
  for(int j=0;j<N;j++) in[j].slot=-1;
  for(int j=0;j<M;j++) s.crit[j]=(Mob){.kind=2,.wait=RING_TIME+60};
  // Four coloured gates, an inlaid floor and lights just above the arches.
  // Beacon blocks illuminate the ring without creating a lantern ward.
  for(int x=-7;x<=7;x++) for(int z=-7;z<=7;z++) {
    int r=max(abs(x),abs(z)),u=min(abs(x),abs(z));
    for(int y=-2;y<H-RING_Y;y++) {
      int tile=AIR;
      if (y<0) tile=y==-2 ? ROCK : r==5 || abs(x)+abs(z)==3 ? TILES :
                    r==0 ? BEAM : r>=6 || u==0 ? BLOCK : JADE;
      else if (r==6 && y<=5) {
        int gem=x==-6 ? ROSE : x==6 ? COPPER : z==-6 ? ICE : JADE;
        if (u==2 || u==5) tile=y==2 ? BEAM : y==4 ? gem : y==5 ? LEAF : LOG;
        else if (u<2) tile=y==4 || (!u && y!=2) ? gem :
                  y==2 && !u ? STAR : y==0 ? CHAR : y==5 ? LEAF : TILES;
        else tile=y==0 || y==4 ? BRICK : y==5 ? LEAF : GLASS;
      } else if (r==5 && u==2 && y==4) tile=LOG;
      put(RING_X+x,RING_Y+y,RING_Z+z,tile);
    }
  }
  refresh_sky();
  Player *p=self();
  p->pos=v(RING_X+.5f,RING_Y+.01f,RING_Z+.5f);
  p->pitch=-.27f;
  p->hurt=0;
  s.fitted[0]=HEADLAMP;
  p->inv[LAMP]=0;
  p->inv[BOARD]=12;
  p->inv[BUSH]=2;
  if(mirror) {
    s.brace[0].worn=1;
    p->inv[BOARD]=p->inv[BUSH]=0;
    p->food=6;
    p->pitch=-.44f;
    s.tick+=(56-wisp_beat(FIRST_WISP))%54;
    mirror_gate();
  } else {
    if (ringLoadout) tune_charm(p,ringLoadout);
    bestRing=ringBests[ringLoadout];
    ring_wave();
  }
  openpage(PLAY);
  freeze=1;
}
#include "watchplay.h"
static void begin_ring(void) { start_practice(false); }
static bool mirror_trial(void) { return training && arena.mirror; }
static bool practice_input(Cmd *c) {
  if(!training) return true;
  if(on_watch()) return watch_input(c);
  if(!arena.mirror) return arena.ticks || (c->bits&DIG);
  // A fixed stance on the gold tile keeps each run comparable.
  // Use the same look, button edges, telegraphs and catches as the island.
  *c=(Cmd){.slot=-1,.yaw=c->yaw,.pit=c->pit,.bits=c->bits&BRACE_TAP};
  // Optional face assist for low sensitivity. A fresh stick deflection
  // always wins, and catching still takes a separate, timed B press.
  if(fabsf(c->yaw)+fabsf(c->pit)>.0001f) arena.turning=false;
  if(arena.turning && arena.cleared<6) {
    Player *p=self();
    float heading=gate_heading(arena.cleared);
    if(!arena.delay) {
      V d=add(s.crit[FIRST_WISP+arena.cleared].pos,mul(p->pos,-1));
      heading=atan2f(d.x,-d.z);
    }
    float turn=remainderf(heading-p->yaw,PI*2),rise=-.46f-p->pitch;
    c->yaw=limit(turn*.36f,-.11f,.11f);c->pit=limit(rise*.36f,-.075f,.075f);
    if(fabsf(turn)+fabsf(rise)<.015f) arena.turning=false;
  }
  return arena.ready;
}
static void ring_progress(void) {
  if (on_watch()) { watch_tick();return; }
  ++arena.ticks;
  if(arena.mirror) {
    if(arena.delay) {
      if(!--arena.delay) mirror_gate();
      return;
    }
    Sunbrace *f=s.brace+me;
    if(s.impact[me].cause && s.impact[me].hurtTick==s.tick) arena.mistakes++;
    if(f->catches<=arena.cleared) return;
    arena.marks[arena.cleared++]=f->grade;
    arena.turning=false;
    if(arena.cleared==6) finish_ring_record();
    else arena.delay=37+arena.cleared*2;
    return;
  }
  if (arena.delay) {
    if (!--arena.delay) { arena.wave++; ring_wave(); }
    return;
  }
  int n=arena.wave*(arena.wave+1)/2;
  arena.cleared=0;
  for (int j=0;j<n;j++) arena.cleared+=s.crit[FIRST_WISP+j].hp<=0;
  if (arena.cleared<n) return;
  if (n==6) {
    finish_ring_record();
  } else arena.delay=90;
}
// B never exits while moving. Start pauses, so an accidental press is safe.
static bool ring_button(int b) {
  if (on_watch()) {
    LanternWatch *w=&watchRun;
    if (w->choosing && !arena.paused) {
      if (b==13 || b==14) {
        w->site=(w->site+(b==14 ? 1 : WATCH_SITES-1))%WATCH_SITES;
        if (!watch_open(w->site)) w->eclipse=false;
      } else if (b==3) {
        if (!watch_open(w->site)) { practice_cue(false,.54f);return true; }
        w->eclipse=!w->eclipse;
      } else if (b==9 || b==10) w->focus=(w->focus+(b==10 ? 1 : FOCUS_COUNT-1))%FOCUS_COUNT;
      else if (b==0 || b==6) {
        open_watch(watch_row(),w->focus,false);
        practice_cue(true,1.18f);
        return true;
      } else if (b==2) begin_ring();
      else if (b==1) front();
      else return true;
      practice_cue(false,.94f);
    } else if (watch_over()) {
      if (b==0) open_watch(watch_row(),w->focus,false);
      else if (b==3) open_watch(watch_row(),w->focus,true);
      else if (b==2 && w->won) open_watch((w->site+1)%WATCH_SITES,w->focus,true);
      else if (b==1 || b==6) front();
    } else if (arena.paused) {
      if (b==0 || b==6 || (w->choosing && b==3)) { arena.paused=false;freeze=1; }
      else if (b==1) front();
      else if (b==3) open_watch(watch_row(),w->focus,true);
    } else if (b==6) {
      arena.paused=true;
      w->look=0;
      w->mend=false;
      next=(Cmd){.slot=-1};
    } else if (b==2) w->mend=true;
    else if (b==9 || b==10) watch_look(b==10);
    else if (b==11 && w->delay>1) w->delay=1;
    else if (b==3) next.bits|=ACT;
    else return b!=0 && b!=1 && b!=7 && b!=13 && b!=14;
    return true;
  }
  if (!arena.ticks && !arena.paused && !arena.ready && b==3) {
    open_watch(0,ringLoadout ? ringLoadout : GALE_BELL,true);
    practice_cue(true,1);
    return true;
  }
  if(!arena.ticks && !arena.paused && !arena.ready && b==2) {
    start_practice(!arena.mirror);
    practice_cue(false,arena.mirror ? 1.19f : .87f);
  } else if (!arena.mirror && !arena.ticks && !arena.paused && (b==9 || b==10)) {
    ringLoadout=(ringLoadout+(b==9 ? FOCUS_COUNT-1 : 1))%FOCUS_COUNT;
    tune_charm(self(),ringLoadout);
    self()->ttl=0;
    bestRing=ringBests[ringLoadout];
  } else if (ring_over()) {
    if (b==0) start_practice(arena.mirror);
    else if (b==1 || b==6) front();
  } else if (arena.paused) {
    if (b==0 || b==6) { arena.paused=false; freeze=1; }
    else if (b==1) front();
  } else if (b==6) {
    arena.paused=true;
    next=(Cmd){.slot=-1};
  } else if(arena.mirror) {
    if(!arena.ready && b==0) {
      arena.ready=true;freeze=1;
      practice_cue(true,1.15f);
    } else if(arena.ready && b==0) arena.turning=true;
    else if(arena.ready && b==1) next.bits|=BRACE_TAP;
  } else return b!=0 && b!=1 && b!=3 && b!=13 && b!=14;
  return true;
}
static void ring_hud(void) {
  if(on_watch()) { watch_hud();return; }
  Player *p=self();
  if (arena.paused || ring_over()) {
    dim(165);
    panel(23,42,274,154);
    bool won=arena.cleared==6;
    text(-1,57,won ? GOLD : TEAL,2,"%s",arena.paused ? "RING PAUSED" :
         won ? "RING CLEARED" : down(me) ? "WISP STRIKE" : "TIME UP");
    text(-1,89,WHITE,1,"%d/6 WISPS   %d.%d SECONDS",arena.cleared,arena.ticks/30,arena.ticks/3%10);
    if (bestRing) text(-1,107,GOLD,1,"%s  %d.%d SECONDS",arena.recordError ? "SESSION BEST" :
                       arena.newBest ? "NEW BEST" : "BEST",bestRing/30,bestRing/3%10);
    else text(-1,107,TEAL,1,"HOLD R2   Y EAT   L2 PLACE COVER");
    text(-1,137,WHITE,1,"%s    B TITLE",arena.paused ? "A RESUME" : "A TRY AGAIN");
    text(-1,170,arena.recordError ? PINK : DIM,1,"%s",arena.recordError ?
         "CHECK PROFILE   BEST TIME NOT SAVED" : "PRACTICE   NO ISLAND SAVED");
    return;
  }
  int seconds=(RING_TIME-arena.ticks+29)/30;
  plate(220,4,95,25,TEAL);
  text(225,9,TEAL,1,"WAVE %d/3   %d/6",arena.wave,arena.cleared);
  text(225,18,seconds<=15 ? PINK : GOLD,1,"%02d:%02d    RING",seconds/60,seconds%60);
  box(32,205,256,31,INK);
  icon(40,212,BOARD,2);
  text(61,211,WHITE,1,"L2 PLACE %d",p->inv[BOARD]);
  text(61,223,DIM,1,"R2 MINE COVER");
  icon(164,212,BUSH,2);
  text(187,211,WHITE,1,"Y EAT  %d",p->inv[BUSH]);
  text(187,223,DIM,1,"START PAUSE");
  if (!arena.ticks) {
    box(30,38,260,47,INK);
    text(-1,44,GOLD,1,"HOLD R2 OR D PAD RIGHT TO START");
    text(-1,58,focusBook[ringLoadout].color,1,"L1 R1 CHARM   < %s >",focusBook[ringLoadout].name);
    text(-1,71,TEAL,1,"X SUNBRACE   Y LANTERN WATCH");
  } else if (arena.delay) {
    box(50,43,220,16,INK);
    text(-1,47,GOLD,1,"WAVE %d IN %d   Y EAT   L2 BUILD",arena.wave+1,(arena.delay+29)/30);
  } else {
    float nearest=1000;
    V d={0};
    for(int i=0;i<6;i++) {
      Mob *m=&s.crit[FIRST_WISP+i];
      if (m->hp>0 && dist(p->pos,m->pos)<nearest) {
        nearest=dist(p->pos,m->pos);
        d=add(m->pos,mul(p->pos,-1));
      }
    }
    if(nearest==1000) return;
    float angle=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
    if (fabsf(angle)>.45f || nearest>4) {
      box(95,42,130,15,INK);
      text(-1,46,GOLD,1,"WISP %s   %dM",fabsf(angle)<=.45f ? "AHEAD" : angle<0 ? "LEFT" : "RIGHT",
           (int)ceilf(nearest));
    }
  }
}
