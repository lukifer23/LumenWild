// Title to results to retry and back, through SDL only. The game runs
// its regular clock, terrain, look curve, audio mixer and damage rules.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 55
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
static int stage;
static bool filming;
static void duel_frame(double hz) {
  (void)hz;
  static D start,last;
  static int armed=-1,shown=-1;
  static Uint64 before;
  static int late,frames;
  D now=millis();
  if(!start) start=last=now;
  assert(now-start<67000 && !savefile[0] && !client && listenfd<0);
  if(freeze) return;
  D wait=now-last;
  if(stage==3) {
    Uint64 stamp=SDL_GetPerformanceCounter();
    if(before) {
      frames++;
      if((stamp-before)*hz>1.5*SDL_GetPerformanceFrequency()) late++;
    }
    before=stamp;
    Player *p=self();
    assert(mirror_trial() && arena.ready && !arena.paused);
    if(arena.ticks>=10 && axis(5)>.9f) fire(false);
    if(ring_over()) {
      printf("Catches %d perfect %d missed %d ticks %d late frames %d of %d\n",
        arena.cleared,s.brace[me].perfect,arena.mistakes,arena.ticks,late,frames);
      assert(arena.cleared==6 && s.brace[me].perfect>=4 && !arena.mistakes);
      assert(arena.newBest && !arena.recordError && ringBook.ticks==(D)arena.ticks);
      grab(basepath,"win");
      last=now;stage++;return;
    }
    assert(fabsf(p->pos.x-RING_X-.5f)<.01f && fabsf(p->pos.z-RING_Z-.5f)<.01f);
    if(arena.delay) {
      float delta=remainderf(gate_heading(arena.cleared)-p->yaw,2*PI);
      if(arena.cleared==5) {
        turn(0,0);
        static bool assisted;
        if(!assisted && arena.delay<32) { tap(0);assisted=true; }
      } else if(arena.delay<=37+arena.cleared*2-10) turn(delta,-.46f-p->pitch);
      else turn(0,0);
      if(arena.cleared==1 && s.brace[0].flash==14) grab(basepath,"return");
      return;
    }
    int j=FIRST_WISP+arena.cleared;
    Mob *m=s.crit+j;
    V d=add(m->pos,mul(p->pos,-1));
    float a=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
    if(arena.cleared==5) turn(0,0);else turn(a,-.47f-p->pitch);
    int left=54-wisp_beat(j);
    if(left<=10 && face_wisp(p,m) && wisp_threat(p,true)==j && dist(m->pos,p->pos)<1.26f) {
      if(shown!=j) { shown=j; if(j==FIRST_WISP) grab(basepath,"flash"); }
      if(armed!=j && left<=6) {
        printf("Catch %d  %d ticks  bearing %.2f\n",arena.cleared+1,left,a);
        tap(1);armed=j;
      }
    }
    if(j==FIRST_WISP && s.brace[0].window==BRACE_OPEN-3) grab(basepath,"raised");
    return;
  }
  if(wait<(filming ? (stage==2 || stage==4 ? 2260u : 1030u) : 270u)) return;
  switch(stage) {
    case 0: assert(page==TITLE);tap(2);break;
    case 1: assert(training && !mirror_trial() && !arena.ticks);tap(2);fire(true);break;
    case 2:
      assert(mirror_trial() && !arena.ready && !arena.ticks && !s.impact[me].target);
      assert(axis(5)>.9f && !freeze);grab(basepath,"welcome");tap(0);break;
    case 4: assert(ring_over());tap(0);break;
    case 5:
      assert(mirror_trial() && !arena.ready && ringBook.ticks && !s.brace[0].catches);
      tap(6);break;
    case 6: assert(arena.paused);tap(1);break;
    case 7: {
      assert(page==TITLE && !training);
      SDL_Event close={.type=SDL_QUIT};
      assert(SDL_PushEvent(&close)==1);break;
    }
    default: assert(false);
  }
  last=now;
  stage++;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && !mkdir(argv[1],0700));
  filming=getenv("LW_CAPTURE")!=NULL;
  test_pad_init();SDL_AtomicSet(&progress,3);
  if(filming) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));
  write_clip(argv[1]);
  assert(stage==8 && braceCues>=5 && returnCues==6 && fxPeak>2000 && hitCues==6);
  TrialBook read;
  assert(read_trials(&read) && read.ticks && read.perfect>=4 && !read.misses);
  assert(empty_slot(argv[1],1));
  puts("PASS Sunbrace trial, all six gates, SDL buttons, aiming, six impact sounds, retry, record and no island");
}
