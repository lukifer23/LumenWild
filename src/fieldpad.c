// Exercise the same Start, SEL+L1, stick, shutter, album and resume events
// that a player uses. The island and its photographs are disposable.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 20
#define main lumenwild_entry
#include "main.c"
#undef main
#include "testpad.h"
static int stage,sight,frames,slow;
static Uint64 startTick,previous;
static double targetHz,maxMs;
static void watch_finder(double hz) {
  Uint64 now=SDL_GetPerformanceCounter();
  if (!previous) startTick=now;
  else {
    double dt=(now-previous)/(double)SDL_GetPerformanceFrequency();
    frames++;
    if (dt*hz>1.5) slow++;
    if (1000*dt>maxMs) maxMs=1000*dt;
  }
  previous=now;
  targetHz=hz;
}
static void duel_frame(double hz) {
  static D start,wait,tick;
  static float firstYaw,turned;
  static V feet;
  D now=millis();
  if (!start) start=now;
  if (now-start>27000) {
    fprintf(stderr,"Timeout at %d page %d view %d freeze %d\n",stage,page,film.screen,freeze);
    abort();
  }
  if (stage==6 || stage==7) watch_finder(hz);
  if (freeze || now-wait<175) return;
  assert(pad && stick==SDL_GameControllerGetJoystick(pad));
  if (stage>4 && stage<=20) {
    assert(page==FIELD_LENS);
    assert(s.tick==tick && dist(feet,self()->pos)==0);
  }
  switch(stage) {
    case 0: assert(page==TITLE); tap(0); break;
    case 1: assert(page==CREATE && occupied); tap(11); break;
    case 2: assert(page==CREATE); tap(0); break;
    case 3:
      if (now-wait<1740) return;
      assert(page==PLAY && !down(me)); tap(6); break;
    case 4:
      assert(page==PAUSED);
      if (now-wait<460) return;
      feet=self()->pos; tick=s.tick; tap(7); break;
    case 5:
      if (now-wait<600) return;
      assert(film.screen==COMPOSE);
      firstYaw=film.yaw;
      test_axis(SDL_CONTROLLER_AXIS_RIGHTX,14000);
      break;
    case 6:
      if (now-wait<720) return;
      turned=film.yaw;
      assert(turned>firstYaw+.03f);
      test_axis(SDL_CONTROLLER_AXIS_RIGHTX,0);
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,-17000);
      break;
    case 7:
      if (now-wait<730) return;
      assert(film.yaw<turned-.025f);
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,0);
      tap(8); break;
    case 8: tap(10); break;
    case 9: assert(film.zoom==1); tap(10); break;
    case 10: assert(film.zoom==2); tap(14); break;
    case 11:
      if (now-wait<960) return;
      if (getenv("LW_CAPTURE")) grab(basepath,"livefinder");
      printf("Camera %.1f %.1f %.1f angles %.2f %.2f nests %d\n",self()->pos.x,self()->pos.y,self()->pos.z,film.yaw,film.pitch,roost.n);
      printf("Finder subject %d area %d score %d\n",film.sight.id,film.sight.area,film.sight.score);
      assert(film.tone==1 && film.sight.id==STUDY_JAY);
      sight=film.sight.score;
      tap(0); break;
    case 12:
      if (now-wait<1190) return;
      assert(s.book.best[STUDY_JAY]==sight && album[0].status==1);
      tap(3); break;
    case 13:
      if (now-wait<1330) return;
      assert(film.screen==FIELD_NOTES && film.note==STUDY_JAY); tap(1); break;
    case 14: tap(2); break;
    case 15:
      if (now-wait<820) return;
      assert(film.screen==CONTACT_SHEET); tap(0); break;
    case 16: assert(film.screen==REVIEW); tap(0); break;
    case 17:
      if (now-wait<900) return;
      assert(!film.showPrint); tap(1); break;
    case 18: tap(1); break;
    case 19: tap(8); tap(7); break;
    case 20:
      if (now-wait<1130) return;
      assert(film.screen==COMPOSE && film.portrait);
      tap(6); break;
    case 21: {
      if (now-wait<1370) return;
      assert(page==PLAY && s.tick>tick && !self()->mine && !self()->cool);
      SDL_Event quit={.type=SDL_QUIT}; assert(SDL_PushEvent(&quit)==1);
      break;
    }
    default: return;
  }
  wait=now; stage++;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  assert(!openworld(argv[1],1,0,1701));
  Player *p=self();
  p->pos=v(65.5f,18,67.5f); p->slot=6;
  p->yaw=0; p->pitch=.17f;
  for(int y=18;y<H;y++) put(65,y,63,y==19 ? LEAF : y==18 ? BOARD : AIR);
  refresh_sky();
  assert(savegame()); closeworld();
  test_pad_init();
  SDL_AtomicSet(&progress,3);
  if (getenv("LW_CAPTURE")) {
    movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);
    assert(movie);
  }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));
  write_clip(argv[1]);
  assert(stage==22 && sight>0 && frames>2 && previous>startTick && fxPeak>1000);
  printf("Lens pan %.2f fps target %.2f, %d long intervals of %d, max %.2f ms\n",
         frames*(double)SDL_GetPerformanceFrequency()/(previous-startTick),targetHz,slow,frames,maxMs);
  assert(targetHz>40 && frames*SDL_GetPerformanceFrequency()/(double)(previous-startTick)>targetHz*.60);
  assert(openworld(argv[1],1,0,0)==1 && s.book.best[STUDY_JAY]==sight);
  assert(read_print(0)==1 && album[0].data.score==sight);
  printf("PASS live controller, paused time, two sticks, zoom, dye, shutter, sound, album, resume, verified score %d\n",sight);
  closeworld();
}
