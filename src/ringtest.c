// Run the real game and drive a scripted pad. Only read the game state in the callback.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define main lumenwild_entry
#include "main.c"
#undef main
#include "testpad.h"
static int stage=0,trialCharm;
static Uint64 frameFirst,frameLast;
static int measured,longFrames;
static double targetRate;
static void turn(float yaw,float pitch) {
  float x=.42f*yaw/(.015f*sense),y=-.42f*pitch/(.012f*sense);
  float l=hypotf(x,y);
  if(l>.01f) {
    float t=(sqrtf(.37f*.37f+4*.63f*fminf(.81f,l))-.37f)/1.26f;
    float g=(.16f+.81f*t)/l;
    x*=g;
    y*=g;
  } else x=y=0;
  test_axis(SDL_CONTROLLER_AXIS_RIGHTX,(int)(32767*x));
  test_axis(SDL_CONTROLLER_AXIS_RIGHTY,(int)(32767*y));
}
static void fire(bool shoot) {
  test_axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT,shoot ? 32767 : -32768);
}
static void move(float y) {
  test_axis(SDL_CONTROLLER_AXIS_LEFTY,(int)(32767*y));
}
static void duel_frame(double hz) {
  if (stage==2 && arena.ticks && !ring_over()) {
    Uint64 stamp=SDL_GetPerformanceCounter();
    if (!frameFirst) frameFirst=stamp;
    else {
      measured++;
      if ((stamp-frameLast)*hz>1.5*SDL_GetPerformanceFrequency()) longFrames++;
    }
    targetRate=hz;
    frameLast=stamp;
  }
  static D start,wait;
  static int before=-1,wave=0,cleared=0,snack=-80;
  D now=millis();
  if (!start) start=now;
  assert(now-start<34000);
  if(freeze) return;
  assert(pad && stick==SDL_GameControllerGetJoystick(pad));
  if(stage==0) {
    assert(page==TITLE);
    SDL_LockAudioDevice(audio);
    capture=false;
    SDL_UnlockAudioDevice(audio);
    if(now-start<1800) return;
    tap(2);wait=now;stage++;return;
  }
  if(stage==1) {
    assert(page==PLAY && training && !arena.ticks);
    if (trialCharm && ringLoadout<trialCharm) {
      if (now-wait>145) { tap(10); wait=now; }
      return;
    }
    if(now-wait<1700) return;
    assert(s.journey.charm[0].equipped==trialCharm);
    assert(victim(self(),4)==FIRST_WISP);
    fire(true);
    stage++;
    return;
  }
  if(stage==2) {
    assert(page==PLAY && training && !savefile[0]);
    if(!arena.ticks || before==arena.ticks) return;
    before=arena.ticks;
    Player *p=self();
    if(cleared!=arena.cleared || wave!=arena.wave || ring_over()) {
      wave=arena.wave;cleared=arena.cleared;
      printf("Time %.1f wave %d cleared %d HP %d hits %u hurt %u\n",arena.ticks/30.f,wave,cleared,p->hp,hitCues,hurtCues);
    }
    if(ring_over()) {
      turn(0,0);move(0);fire(false);
      wait=now;stage++;return;
    }
    if(p->hp<=6 && arena.ticks-snack>=30 && p->inv[BUSH]) {tap(3);snack=arena.ticks;}
    static int tracked=-1;
    int target=-1;
    float near=500;
    for(int i=FIRST_WISP;i<FIRST_WISP+6;i++) {
      Mob *m=&s.crit[i];
      float d=dist(p->pos,m->pos);
      if(m->hp>0 && d<near) {target=i; near=d;}
    }
    if(tracked>=0 && s.crit[tracked].hp>0) {
      target=tracked;
      near=dist(p->pos,s.crit[tracked].pos);
    }
    tracked=target;
    if(target<0) {
      fire(false);turn(0,0); move(0);
      if(arena.wave==1 && arena.delay>22) {
        turn(-p->yaw,-.48f-p->pitch);
        test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,arena.delay<=74 && arena.delay>=68 ? 32767 : -32768);
        if(arena.delay==62) assert(p->inv[BOARD]==11);
        if(arena.delay<=55 && p->inv[BOARD]<12) fire(true);
      } else {
        assert(p->inv[BOARD]==12);
        turn(remainderf((arena.wave==1 ? -.58f : -2.00f)-p->yaw,2*PI),-.22f-p->pitch);
      }
      return;
    }
    V d=add(add(s.crit[target].pos,v(0,.65f,0)),mul(eyes(p),-1));
    float yaw=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
    float pitch=atan2f(d.y,hypotf(d.x,d.z))-p->pitch;
    turn(yaw,pitch);
    move(fabsf(yaw)<.45f ? near<2.00f ? .57f : near>4.0f ? -.42f : 0 : 0);
    fire(attack_target(p,aim(p))==target || (fabsf(yaw)<.16f && near<3.8f));
    return;
  }
  if(stage==3) {
    if(now-wait<2100) return;
    tap(1);stage++;wait=now;
    return;
  }
  if(stage==4) {
    assert(page==TITLE && !training && !dirty && !savefile[0]);
    SDL_Event quit={.type=SDL_QUIT};
    assert(SDL_PushEvent(&quit)==1);
    stage++;
  }
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && !mkdir(argv[1],0700));
  if (getenv("LW_RING_FOCUS")) trialCharm=atoi(getenv("LW_RING_FOCUS"));
  assert((unsigned)trialCharm<FOCUS_COUNT);
  test_pad_init();
  SDL_AtomicSet(&progress,3);
  if (getenv("LW_CAPTURE")) {
    movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);
    assert(movie);
  }

  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));
  write_clip(argv[1]);
  printf("stage %d swing %u hit %u hurt %u record %d frames %d best %d\n",stage,swingCues,hitCues,hurtCues,recorded,frame_count,bestRing);
  assert(stage==5 && bestRing>0 && fxPeak>2000);
  assert(frameLast>frameFirst && measured);
  printf("Fight %.2f fps target %.2f, %d long intervals of %d\n",
         measured*(double)SDL_GetPerformanceFrequency()/(frameLast-frameFirst),targetRate,longFrames,measured);
  if (trialCharm==GALE_BELL || trialCharm==STAR_ROD)
    assert(hitCues>=6 && hitCues<=12);
  else assert(hitCues==18);
  printf("PASS Title X training with %s, scripted sticks, all waves, %u impacts, title B, no save\n",focusBook[trialCharm].name,hitCues);
}
