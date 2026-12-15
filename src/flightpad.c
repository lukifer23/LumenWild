// End-to-end flight check. Simulate controller events in SDL, including
// a held trigger across the finish and a brake during the run.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 18
#define main lumenwild_entry
#include "main.c"
#undef main
#include "testpad.h"
static int stage,cleared,frames,braked,guarded,firstLap;
static D startRun;
static void throttle(bool on,bool brake) {
  test_axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT,on ? 32767 : -32768);
  test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,brake ? 32767 : -32768);
}
static void steer(float angle) {
  float a=limit(.36f*fabsf(angle)/(.015f*sense),0,1);
  float t=(sqrtf(.37f*.37f+4*.63f*a)-.37f)/1.26f;
  float x=a<.01f ? 0 : (.16f+.81f*t)*(angle<0 ? -1 : 1);
  test_axis(SDL_CONTROLLER_AXIS_RIGHTX,(int)(32767*x));
}
static void duel_frame(double hz) {
  static D start,wait;
  static int tick=-1;
  D now=millis();
  if(!start) start=now;
  assert(now-start<52000);
  if (stage==3 && !sky.over && !sky.waiting) {
    if (!startRun) startRun=now;
    frames++;
  }
  if (stage==5 && now-wait<350) {
    assert(page==SKY_MAP && !sky.active && axis(5)>.95f && !next.bits);
    if(now-wait>140) assert(!freeze);
    guarded++;
    return;
  }
  if (stage==5 && axis(5)>.95f) throttle(false,false);
  if (freeze) return;
  assert(pad && stick==SDL_GameControllerGetJoystick(pad));
  switch(stage) {
  case 0:
    assert(page==TITLE && !savefile[0]);
    if (now-start<450) return;
    tap(3); break;
  case 1:
    assert(page==SKY_MAP && !selectedCourse);
    if(now-wait<1150) return;
    tap(0); break;
  case 2:
    assert(sky.active && sky.waiting && !sky.ticks && !savefile[0]);
    if(now-wait<1100) return;
    throttle(true,false); break;
  case 3: {
    assert(page==PLAY && sky.active && !sky.paused && !savefile[0]);
    if (sky.ticks==tick) return;
    tick=sky.ticks;
    if (sky.over) {
      assert(!sky.writeFailed && sky.lap.split[7]==tick && cleared==7);
      if (!firstLap) assert(sky.record);
      else assert(!sky.record && showGhost && tick>firstLap && best_ticks(0)==firstLap);
      printf("Flight%s %d frames in %u ms (%.2f fps target %.2f), best %d ticks\n",firstLap ? " vs kite" : "",frames,
             now-startRun,frames*1000./(now-startRun),hz,best_ticks(0));
      steer(0);
      break;
    }
    if (cleared<sky.next-1) {
      ++cleared;
      printf("Gate %d at tick %d\n",cleared,tick);
    }
    if (tick>=11 && tick<(firstLap ? 31 : 19)) {
      if (tick>=17) { assert(fabsf(sky.speed.z)<.035f); braked++; }
      throttle(true,true);
      return;
    }
    V d=gate_delta(self());
    float a=gate_angle(self(),d);
    steer(a);
    throttle(fabsf(a)<.69f,false);
    return;
  }
  case 4:
    if (now-wait<1800) return;
    assert(sky.over && !swingCues && !hitCues && !self()->mine);
    tap(1); break;
  case 5:
    assert(page==SKY_MAP && !sky.active);
    if (now-wait<600) return;
    if (!firstLap && getenv("LW_GHOST_TEST")) {
      firstLap=best_ticks(0);
      assert(firstLap && guarded && braked);
      startRun=cleared=frames=guarded=braked=0;
      tick=-1;
      stage=1;
      tap(0); break;
    }
    tap(1); break;
  case 6: {
    assert(page==TITLE && !dirty && !training && !sky.active);
    SDL_Event quit={.type=SDL_QUIT};
    assert(SDL_PushEvent(&quit)==1);
    break;
  }
  default: return;
  }
  stage++; wait=now;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  test_pad_init();
  SDL_AtomicSet(&progress,3);
  if (getenv("LW_CAPTURE")) {
    movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);
    assert(movie);
  }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));
  write_clip(argv[1]);
  load_times();
  assert(stage==7 && cleared==7 && guarded && braked && best_ticks(0) && fxPeak>2000);
  for(int i=1;i<=SLOTS;i++) assert(empty_slot(argv[1],i));
  puts("PASS title Y, controller steering, R2 boost and release, L2 brake, eight gates, cues, best on disk and no save slot");
}
