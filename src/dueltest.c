// A disposable encounter. The driver below only operates the scripted
// controller once --play starts. All HP changes come from the game.
#define LW_PAD_TEST
#define LW_DUEL_TEST
#define main lumenwild_entry
#include "main.c"
#undef main
#include "testpad.h"
static bool shortPress;
static int stage=-9;
static D firstFrame;
static Uint64 sentAt;
static unsigned frames;
static void r2(int down) {
  test_axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT,down ? 32767 : -32768);
}
// Deliver both edges before the game can poll. The next step has to
// consume the event even though the physical axis is already at rest.
static void squeeze(SDL_GameControllerAxis trigger) {
  assert(axis(trigger)<.05f);
  test_axis(trigger,32767);
  SDL_JoystickUpdate();
  assert(axis(trigger)>.95f);
  test_axis(trigger,-32768);
  SDL_JoystickUpdate();
  assert(axis(trigger)<.05f);
}
static void duel_frame(double hz) {
  static D start,wait,lastImpact;
  D now=millis();
  if (page==PLAY) {
    if (!firstFrame) firstFrame=now;
    frames++;
  }
  if (!start) start=now;
  if(now-start>18000) {
    fprintf(stderr,"Timeout stage %d tick %u HP %d foe %d range %.2f target %d\n",stage,s.tick,self()->hp,
      s.crit[11].hp,dist(s.crit[11].pos,self()->pos),victim(self(),4));
    abort();
  }
  if (stage==14 && page==VAULT && freeze)
    test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,-32768);
  // Timestamp the first presented hit before the driver's 90 ms delay
  // between inputs. This measures event-to-present, not physical latency.
  if (sentAt && hitCues) {
    printf("Queued R2 to first hit present %.2f ms\n",elapsed_ms(sentAt,SDL_GetPerformanceCounter()));
    sentAt=0;
  }
  if (freeze || now-wait<90) return;
  assert(pad && SDL_GameControllerGetJoystick(pad)==stick);
  Mob *m=&s.crit[11];
  switch(stage) {
    case -9: case -8: tap(11); break;
    case -7: tap(0); break;
    case -6:
      assert(page==OPTIONS);
      tap(3); break;
    case -5:
      assert(page==PAD);
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,16384);
      test_axis(SDL_CONTROLLER_AXIS_RIGHTY,-8192);
      r2(1); break;
    case -4:
      assert(page==PAD && axis(5)>.95f && axis(0)>.49f && axis(3)<-.24f);
      grab(basepath,"pad");
      r2(0);
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,0);
      test_axis(SDL_CONTROLLER_AXIS_RIGHTY,0);
      break;
    case -3:
      assert(axis(5)<.05f);
      tap(1); break;
    case -2: assert(page==OPTIONS); tap(1); break;
    case -1: assert(page==TITLE); break;
    case 0: tap(0); break;
    case 1: tap(11); break;
    case 2: tap(0); break;
    case 3:
      if (page!=PLAY || dist(m->pos,self()->pos)>3.1f) return;
      assert(victim(self(),4)==11);
      grab(basepath,"target");
      sentAt=SDL_GetPerformanceCounter();
      if (shortPress) squeeze(SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
      else r2(1);
      break;
    case 4:
      if (m->hp==3) return;
      assert(m->hp==2 && hitCues==1);
      if (shortPress && (self()->cool || now-wait<430)) return;
      assert(shortPress || self()->cool);
      lastImpact=s.impact[me].hitTick;
      printf("R2 tick %u target HP 3 -> 2\n",lastImpact);
      grab(basepath,"hit");
      if (shortPress) tap(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
      break;
    case 5:
      if (m->hp==2) return;
      assert(m->hp==1 && hitCues==2);
      if (shortPress && (self()->cool || now-wait<430)) return;
      assert(s.impact[me].hitTick-lastImpact>=10);
      lastImpact=s.impact[me].hitTick;
      printf("%s tick %u target HP 2 -> 1\n",shortPress ? "D-pad" : "R2",lastImpact);
      if (shortPress) squeeze(SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
      break;
    case 6:
      if (m->hp==1) return;
      assert(!m->hp && hitCues==3 && self()->inv[STAR]==2 && self()->score==20);
      assert(s.impact[me].hitTick-lastImpact>=10);
      printf("R2 tick %u target HP 1 -> 0, 2 sunstone and 20 score\n",s.impact[me].hitTick);
      r2(0);
      grab(basepath,"clear");
      break;
    case 7:
      if (self()->hp==4) return;
      assert(self()->hp==2 && hurtCues==1);
      grab(basepath,"hurt");
      break;
    case 8:
      if (self()->hp) return;
      assert(hurtCues==2 && down(me) && self()->deaths==1 && s.impact[me].cause==WISP);
      assert(self()->pos.x>70 && s.impact[me].lost==20);
      grab(basepath,"defeat");
      break;
    case 9:
      if(now-wait<1600) return;
      assert(down(me) && self()->pos.x>70);
      tap(0); break;
    case 10:
      if(down(me) || now-wait<1100) return;
      assert(self()->hp==10 && self()->inv[STAR]==2 && self()->score==0);
      assert(fl(self()->pos.x)==64 && fl(self()->pos.z)==66);
      grab(basepath,"back");
      assert(aim(self()).k==idx(64,19,63));
      printf("Encounter %u frames over %u ms (%.2f fps)\n",frames,now-firstFrame,
        (frames-1)*1000.0/(now-firstFrame));
      if (getenv("LW_HALF_TEST") && !strcmp(SDL_GetCurrentVideoDriver(),"dummy")) {
        double budget=(now-firstFrame)*hz/2000.0;
        assert(frames<=budget+3);
      }
      tap(4);
      break;
    case 11:
      assert(page==MAP && !cur && selectedPlace==LAST_FALL);
      if (now-wait<350) return;
      tap(2);
      break;
    case 12:
      assert(tracking==TRACK_PLACE+LAST_FALL && s.lastFall[me].cause==WISP);
      if (now-wait<950) return;
      grab(basepath,"return");
      tap(1);
      break;
    case 13:
      assert(page==PLAY && tracking==TRACK_PLACE+LAST_FALL);
      if (now-wait<350) return;
      if (shortPress) squeeze(SDL_CONTROLLER_AXIS_TRIGGERLEFT);
      else test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,32767);
      break;
    case 14:
      if (page!=VAULT) return;
      assert(self()->inv[BOARD]==16 && s.vault[BOARD]==3);
      assert(axis(4)<.1f);
      tap(1);
      break;
    case 15:
      assert(page==PLAY);
      SDL_Event quit={.type=SDL_QUIT};
      assert(SDL_PushEvent(&quit)==1);
      break;
    default: return;
  }
  wait=now;
  stage++;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  shortPress=getenv("LW_TAP_TEST")!=NULL;
  assert(argc==2 && !mkdir(argv[1],0700));
  int requested=getenv("LW_HALF_TEST") ? FPS_HALF : FPS_NATIVE;
  if (requested!=FPS_NATIVE) {
    assert(strlen(argv[1])<sizeof basepath);
    strcpy(basepath,argv[1]);
    frameRate=requested;
    prefs(true);
    frameRate=FPS_NATIVE;
  }
  assert(openworld(argv[1],1,0,1701)==0);
  s.tick=7400;
  Player *p=self();
  p->pos=v(75.5f,18.01f,64.5f);
  p->hp=4; p->food=5; p->hurt=0; p->pitch=-.3f;
  put(64,19,63,CHEST);
  s.vault[BOARD]=3;
  for(int z=49;z<=66;z++) for(int x=72;x<=78;x++)
    for(int y=17;y<28;y++) put(x,y,z,y==17 ? GRASS : AIR);
  for(int i=11;i<M;i++) {
    s.crit[i].hp=i<13 ? 3 : 0;
    s.crit[i].wait=i<13 ? 0 : 1200;
    s.crit[i].pos=v(75.5f,18,i==11 ? 59.5f : 55.5f);
    s.crit[i].a=PI;
  }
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
  assert(frameRate==requested);
  write_clip(argv[1]);
  printf("stage %d swing %u hit %u hurt %u\n",stage,swingCues,hitCues,hurtCues);
  assert(stage==16 && swingCues>=3 && hitCues==3 && hurtCues==2 && fxPeak>2000);
  if (shortPress) {
    assert(swingCues==3);
    puts("PASS R2, D-pad Right, R2 and L2 released before polling, one action each");
  }
  assert(openworld(argv[1],1,0,0)==1 && self()->deaths==1 && self()->inv[STAR]==2 && !down(0));
  assert(s.lastFall[me].cause==WISP && s.lastFall[me].x==75 && s.lastFall[me].z==64);
  closeworld();
  puts("PASS scripted pad, R2, three real hits, two incoming hits, defeat, A respawn, return route, L2 vault and save");
}
