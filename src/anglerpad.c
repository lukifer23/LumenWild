// Drive every action through SDL on a Haven pier. The test starts with
// an empty glass display. The player must land both fish during play.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 30
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
static int stage,shown,frames,late;
static D start,when,initial;
static Uint64 last;
static void trigger_l(bool on) { test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,on ? 32767 : -32768); }
static bool face_spot(V target) {
  Player *p=self();
  V delta=add(target,mul(eyes(p),-1));
  float angle=remainderf(atan2f(delta.x,-delta.z)-p->yaw,2*PI);
  float pitch=atan2f(delta.y,hypotf(delta.x,delta.z))-p->pitch;
  if (fabsf(angle)+fabsf(pitch)<.014f) { turn(0,0);return true; }
  turn(angle,pitch);return false;
}
static void duel_frame(double hz) {
  D now=millis();
  if (!start) start=now;
  Player *p=self();
  Angler a=s.anglers[0];
  if(now-start>47000) {
    fprintf(stderr,"Timeout %d page %d at %.2f %.2f %.2f timer %d angle %.3f %.3f\n",
            stage,page,p->pos.x,p->pos.y,p->pos.z,a.timer,p->yaw,p->pitch);
    abort();
  }
  if (a.timer && page==PLAY) {
    Uint64 tick=SDL_GetPerformanceCounter();
    if (last) { frames++;late+=(tick-last)*hz/SDL_GetPerformanceFrequency()>1.5; }
    last=tick;
    if (a.timer<=REEL_TICKS) shown++;
  } else last=0;
  if (freeze) return;
  assert(pad && SDL_GameControllerGetJoystick(pad)==stick);
  int k=idx(63,19,83);
  D elapsed=now-when;
  if (stage!=10 && stage!=18 && stage!=20 && stage!=24 && elapsed<206) return;
  switch(stage) {
    case 0: assert(page==TITLE);tap(0);break;
    case 1: assert(page==CREATE && occupied);tap(11);break;
    case 2: tap(0);break;
    case 3: assert(page==PLAY && !a.fish && p->inv[BEAN]==2);tap(6);break;
    case 4: assert(page==PAUSED);tap(4);break;
    case 5: assert(page==TIDE_LOG && cur==0);if (elapsed<640)return;tap(14);break;
    case 6: if (elapsed<490)return;tap(10);break;
    case 7: if (elapsed<980)return;assert(page==TIDE_LOG && cur==GLASSRAY);tap(0);break;
    case 8: if (elapsed<460)return;
      assert(page==PLAY && p->slot==6 && cast_cell(p,aim(p))==idx(70,17,85));
      trigger_l(true);break;
    case 9: if(elapsed<810)return;
      assert(a.timer>REEL_TICKS && p->inv[BEAN]==1 && p->mine==0 && s.tides.bag[0].line==GLASSRAY);
      trigger_l(false);break;
    case 10: if (a.timer>GOLD_TICK+1)return;
      assert(great_catch(a.timer) && lineTip.z>0);trigger_l(true);break;
    case 11: if(elapsed<477)return;
      assert(!a.timer && a.fish==1 && basket(&s,0,GLASSRAY) && s.tides.gold==(1<<GLASSRAY));
      assert(catchFx[0].live && catchFx[0].gold && catchFx[0].kind==GLASSRAY);
      trigger_l(false);break;
    case 12: if(elapsed<584)return;tap(3);break;
    case 13: if(elapsed<975)return;
      assert(page==TIDE_LOG && cur==GLASSRAY);tap(9);break;
    case 14: if(elapsed<380)return;tap(9);break;
    case 15: if(elapsed<410)return;assert(cur==SUNFIN);tap(2);break;
    case 16: if(!face_spot(v(64.5f,18,86.5f)))return;break;
    case 17: if(elapsed<356)return;
      assert(page==PLAY && tracking==TRACK_PLACE+FISH_ROUTE+SUNFIN && !a.timer);
      trigger_l(true);break;
    case 18:
      if(elapsed<565)return;
      assert(a.timer>REEL_TICKS && p->inv[BEAN]==0 && s.tides.bag[0].line==SUNFIN);
      trigger_l(false);break;
    case 19: if(elapsed<428)return;break;
    case 20: if(a.timer>40)return;assert(a.timer>32);trigger_l(true);break;
    case 21: assert(!a.timer && a.fish==2 && s.tides.gold==(1<<GLASSRAY));
      assert(catchFx[0].live && !catchFx[0].gold && catchFx[0].kind==SUNFIN);
      trigger_l(false);break;
    case 22: if(elapsed<434)return;tap(6);break;
    case 23: assert(page==PAUSED);tap(4);break;
    case 24: if(elapsed<450)return;assert(cur==SUNFIN);tap(2);break;
    case 25: if(!face_spot(v(63.5f,19.57f,83.5f)))return;break;
    case 26: if(elapsed<488)return;
      assert(page==PLAY && !tracking && aim(p).k==k && tank_fish(k)<0);tap(3);break;
    case 27: if(elapsed<560)return;
      assert(page==TIDE_LOG && tide.tank==k && !cur);tap(0);break;
    case 28: if(elapsed<1025)return;
      assert(page==PLAY && tank_fish(k)==SUNFIN && a.fish==1);tap(3);break;
    case 29:
      if(elapsed<719)return;
      assert(page==TIDE_LOG && tide.old==SUNFIN && cur==GLASSRAY); tap(0);break;
    case 30: if(elapsed<590)return;
      assert(page==PLAY && tank_fish(k)==GLASSRAY && basket(&s,0,SUNFIN)==1);
      fire(true);break;
    case 31: if(elapsed<488)return;
      assert(!p->mine && tank_glass(k));fire(false);break;
    case 32: if(elapsed<491)return;
      assert(tank_fish(k)==GLASSRAY && digest(world,SZ)==initial);
      SDL_Event quit={.type=SDL_QUIT};assert(SDL_PushEvent(&quit)==1);break;
    default: return;
  }
  stage++;
  when=now;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<512 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  assert(!openworld(argv[1],1,1,1701));
  pier_walk();
  walk_to(65.63f,83.4f);
  put(63,18,83,LAMP);put(63,19,83,GLASS);
  look_at(v(70.5f,18,85.5f));act_tick((Cmd){.slot=0});
  assert(!blocked(self()->pos) && valid(&s) && savegame());
  initial=digest(world,SZ);
  closeworld();
  test_pad_init();
  SDL_AtomicSet(&progress,3);
  if(getenv("LW_CAPTURE")) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));
  write_clip(argv[1]);
  printf("Pier %d intervals, %d over 1.5 frames, %d bite frames\n",frames,late,shown);
  assert(stage==33 && scorePeak>1000 && fxPeak>1100 && frames>20 && shown>2);
  assert(openworld(argv[1],1,0,1)==1 && !movedOnLoad && valid(&s));
  assert(tank_fish(idx(63,19,83))==GLASSRAY && basket(&s,0,SUNFIN)==1 && tide_count(&s)==2);
  assert(digest(world,SZ)==initial && !self()->inv[BEAN]);
  closeworld();
  puts("PASS SDL Tide Log, seeds, two held L2 casts, precision reel, tracking, two fish, display, swap, guarded R2, game audio and reopen");
}
