// Start the actual SDL loop on a disposable profile beside a claimed
// altar. Once --play starts all changes come from controller input.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
static int stage,court;
static V startPos;
static Uint64 firstFrame,prevFrame;
static int intervals[7],frames;
static float hzTarget,slowest;
static void pace_frame(double hz) {
  Uint64 now=SDL_GetPerformanceCounter();
  if (!firstFrame) firstFrame=now;
  else {
    double dt=(now-prevFrame)/(double)SDL_GetPerformanceFrequency();
    int n=min(6,fl(dt*hz+.5));
    intervals[n]++;
    frames++;
    if (dt>slowest) slowest=dt;
  }
  prevFrame=now; hzTarget=hz;
}
static void steer(Player *p,V d) {
  float a=cosf(p->yaw),b=sinf(p->yaw);
  float x=a*d.x+b*d.z,y=a*d.z-b*d.x;
  float length=hypotf(x,y);
  float norm=length<.035f ? 0 : (.16f+.8f*limit(length*1.4f,0,.93f))/length;
  test_axis(SDL_CONTROLLER_AXIS_LEFTX,fl(norm*x*32767));
  test_axis(SDL_CONTROLLER_AXIS_LEFTY,fl(norm*y*32767));
}
static void duel_frame(double hz) {
  static D start,wait,before;
  static int lastPhase;
  D now=millis();
  if (!start) start=now;
  if (now-start>=49000) {
    fprintf(stderr,"Timeout stage %d tick %u pos %.2f %.2f %.2f phase %d enemy %d\n",
            stage,s.tick,self()->pos.x,self()->pos.y,self()->pos.z,s.hunt.phase,s.crit[GUARDIAN].hp);
    abort();
  }
  if (freeze) return;
  assert(pad && stick==SDL_GameControllerGetJoystick(pad));
  if (stage!=5 && now-wait<125) return;
  Player *p=self(); Hunt *h=&s.hunt;
  switch(stage) {
    case 0:
      assert(page==TITLE);
      if (now-start<650) return;
      tap(0); break;
    case 1: assert(page==CREATE); tap(11); break;
    case 2: assert(page==CREATE && occupied); tap(0); break;
    case 3:
      assert(page==PLAY && !training && altar_focus(aim(p))==court);
      if (now-wait<770) return;
      tap(3); break;
    case 4:
      assert(page==GUARDIANS && cur==court);
      if (now-wait<1440) return;
      tap(0); break;
    case 5: {
      assert(page==PLAY && !training);
      if (!h->area) {
        steer(p,v(0,0,0)); fire(false); turn(0,0);
        printf("End HP %d  %s\n",p->hp,p->note);
        assert((h->won&(1<<court)) && !down(me));
        break;
      }
      pace_frame(hz);
      if (before==s.tick) return;
      before=s.tick;
      Mob *m=s.crit+GUARDIAN;
      if (lastPhase!=h->phase) {
        printf("Tick %d phase %d guardian %d HP %d strikes %u\n",h->age,h->phase,m->hp,p->hp,hitCues);
        lastPhase=h->phase;
      }
      V d=add(spirit_center(m),mul(eyes(p),-1));
      float r=hypotf(d.x,d.z);
      float yaw=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
      if (h->age<19) {
        // Squeeze before adjusting the stick. Aim starts on the altar
        // block and should follow the guardian without a single edit.
        assert(!p->mine && world[court_cell(court,0,0,0)]==LAMP);
        fire(true);
        return;
      }
      if (h->age==19) assert(m->hp<h->capacity);
      turn(yaw,atan2f(d.y,r)-p->pitch);
      V goal=v(0,0,0);
      if (court==FROST && h->phase==WINDUP && h->timer==5) tap(0);
      if (court!=FROST && h->phase==WINDUP && h->timer<32) {
        V q=startPos;
        q.x+=h->round&1 ? -1.12f : 1.12f;
        if (court>=PEARL && !(h->round&1)) q.z-=outward(court)*1.96f;
        goal=add(q,mul(p->pos,-1));
      } else if (r>3.59f && h->phase!=WINDUP && h->phase!=RELEASING) goal=mul(d,.52f);
      steer(p,goal);
      fire(attack_target(p,aim(p))==GUARDIAN);
      return;
    }
    case 6: {
      if(now-wait<1530) return;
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
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  if (getenv("LW_COURT")) court=atoi(getenv("LW_COURT"));
  assert((unsigned)court<4);
  for (int i=0;i<N;i++) peers[i].fd=-1;
  assert(!openworld(argv[1],1,1,1701));
  visit_shrine(court);
  assert(boon(court) && altar_focus(aim(self()))==court);
  startPos=self()->pos;
  s.mode=0;
  self()->inv[PICK]=1;
  self()->inv[COAT]=1;
  command(self(),TUNE,PLAIN);
  if (getenv("LW_GUARD_WIDE")) assert(expand_world(2,0));
  assert(savegame());
  closeworld();
  test_pad_init();
  SDL_AtomicSet(&progress,3);
  if (getenv("LW_CAPTURE")) {
    movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);
    assert(movie);
  }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));
  write_clip(argv[1]);
  printf("Stage %d swing %u hit %u hurt %u peak %d\n",stage,swingCues,hitCues,hurtCues,fxPeak);
  assert(stage==7 && frames && hitCues>=10 && swingCues>=hitCues && prevFrame>firstFrame && fxPeak>2000);
  printf("Fight %.2f fps target %.2f, %d long intervals of %d; max %.2f ms\n",
         frames*(double)SDL_GetPerformanceFrequency()/(prevFrame-firstFrame),hzTarget,
         frames-intervals[0]-intervals[1],frames,slowest*1000);
  assert(openworld(argv[1],1,0,0)==1 && s.hunt.best[court] && !s.hunt.area);
  printf("PASS live controller %s in %.2f seconds, autosave, reopen with %s\n",
         keepers[court].name,s.hunt.best[court]/30.f,keepers[court].prize);
  closeworld();
}
