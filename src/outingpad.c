// A returning Haven traveler has two stamps and the supplies for a
// shelter. From startup to save, every input passes through SDL.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 48
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
static int phaseId,frames,late,swims,steps;
static D start,when,pausedTick,initial;
static Uint64 last;
static void left_trigger(bool on) { test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,on ? 32767 : -32768); }
static bool face_point(V target) {
  Player *p=self();
  V delta=add(target,mul(eyes(p),-1));
  float angle=remainderf(atan2f(delta.x,-delta.z)-p->yaw,2*PI);
  float pitch=atan2f(delta.y,hypotf(delta.x,delta.z))-p->pitch;
  if (fabsf(angle)+fabsf(pitch)<.011f) { turn(0,0);return true; }
  turn(angle,pitch);return false;
}
static bool arrive(float x,float z) {
  V dest=v(x,18,z);
  Player *p=self();
  float d=dist(p->pos,dest);
  if (d>.1f) { walk_stick(dest);return false; }
  walk_stick(p->pos);return true;
}
static void duel_frame(double hz) {
  D now=millis();
  if (!start) start=now;
  Player *p=self();
  Angler a=s.anglers[0];
  if (now-start>54000) {
    fprintf(stderr,"Timeout phase %d page%d row%d %.2f %.2f %.2f target %d timer %d %s\n",
            phaseId,page,cur,p->pos.x,p->pos.y,p->pos.z,aim(p).k,a.timer,p->note);
    abort();
  }
  if (page==PLAY) {
    Uint64 tick=SDL_GetPerformanceCounter();
    if (last) { frames++; late+=(tick-last)*hz/SDL_GetPerformanceFrequency()>1.5; }
    last=tick;
    if (a.timer) swims++;
    if (phaseId==24) steps++;
  } else last=0;
  if (freeze) return;
  assert(pad && SDL_GameControllerGetJoystick(pad)==stick);
  D elapsed=now-when;
  if (phaseId!=20 && phaseId!=23 && phaseId!=24 && phaseId!=25 && phaseId!=26 &&
      phaseId!=33 && phaseId!=34 && phaseId!=35 && phaseId!=36 && phaseId!=37 && phaseId!=40 && elapsed<189) return;
  switch (phaseId) {
    case 0: assert(page==TITLE);tap(0);break;
    case 1: assert(page==CREATE && occupied);tap(11);break;
    case 2: tap(0);break;
    case 3: if(elapsed<750)return;
      assert(page==PLAY && stamp_count()==2 && !journal.showing && !unlocked(TRAIL_TENT));
      tap(6);break;
    case 4: if(elapsed<822)return; assert(page==PAUSED);pausedTick=s.tick;tap(14);break;
    case 5: if(elapsed<1055)return; assert(page==OUTINGS && cur==TRIP_FRIEND);tap(11);break;
    case 6: if(elapsed<715)return; assert(cur==TRIP_DAWN);tap(11);break;
    case 7: if(elapsed<608)return; assert(cur==TRIP_LENS);tap(11);break;
    case 8: if(elapsed<618)return; assert(cur==TRIP_POST);tap(11);break;
    case 9: if(elapsed<875)return;assert(cur==TRIP_WINGS);tap(11);break;
    case 10: if(elapsed<623)return;assert(cur==TRIP_VILLAGE);tap(11);break;
    case 11: if(elapsed<622)return;assert(cur==TRIP_HOME);tap(11);break;
    case 12: if(elapsed<932)return;assert(cur==TRIP_FISH);tap(3);break;
    case 13: if(elapsed<870)return;assert(journal.spread && !journal.reward);tap(0);break;
    case 14: if(elapsed<545)return;assert(page==PLANS && cur==TRAIL_TENT);tap(0);break;
    case 15: if(elapsed<592)return;assert(page==PLANS && strstr(notice,"STAMPS"));tap(1);break;
    case 16: assert(journal.spread && cur==TRIP_FISH);tap(1);break;
    case 17: if(elapsed<690)return;
      assert(page==OUTINGS && !journal.spread && cur==TRIP_FISH && s.tick==pausedTick);
      tap(2);break;
    case 18: if(elapsed<695)return;
      assert(page==PLAY && p->belt[p->slot]==BEAN && cast_cell(p,aim(p))>=0 && tracked_trip()==TRIP_FISH);
      left_trigger(true);break;
    case 19: if(elapsed<743)return;
      assert(a.timer>REEL_TICKS && p->inv[BEAN]==1);left_trigger(false);break;
    case 20: if(a.timer>GOLD_TICK+1)return;
      assert(great_catch(a.timer));left_trigger(true);break;
    case 21: if(elapsed<591)return;
      assert(!a.timer && a.fish==1 && basket(&s,0,SUNFIN)==1 && stamp_count()==3 && unlocked(TRAIL_TENT));
      assert(journal.showing && journal.latest==TRIP_FISH && !tracking);
      left_trigger(false);break;
    case 22: if(elapsed<525)return;assert(p->inv[BEAN]==1 && !p->mine);break;
    case 23: if(!face_point(v(64.5f,18.95f,65.5f)))return;break;
    case 24: if(!arrive(64.5f,65.5f))return;break;
    case 25: if(!arrive(61.5f,65.5f))return;break;
    case 26: if(!face_point(v(61.5f,17.99f,68.5f)))return;break;
    case 27: if(elapsed<393)return;tap(6);break;
    case 28: assert(page==PAUSED);tap(14);break;
    case 29: if(elapsed<937)return;assert(page==OUTINGS && !journal.spread);tap(3);break;
    case 30: if(elapsed<998)return;assert(journal.spread && !journal.reward);tap(0);break;
    case 31: if(elapsed<1030)return;assert(page==PLANS && cur==TRAIL_TENT);tap(0);break;
    case 32: if(elapsed<892)return;
      assert(page==PLAY && pattern==TRAIL_TENT && !builder.on);
      assert(aim(p).prev==idx(61,18,68) && !plan_build(p,aim(p),pattern).error);
      assert(digest(world,SZ)==initial);
      left_trigger(true);break;
    case 33: if(elapsed<676)return;
      assert(at(61,18,70)==BED && !p->inv[BOARD] && !p->inv[BED] && p->inv[LAMP]==2);
      left_trigger(false);break;
    case 34: if(!face_point(v(61.5f,19.4f,70.5f)))return;break;
    // Back away to see the whole entrance, then walk into the aisle.
    case 35: if(!arrive(60.12f,62.65f))return;break;
    case 36: if(!face_point(v(61.5f,19.92f,68.5f)))return;break;
    case 37: if(elapsed<1191 || !arrive(61.5f,69.f))return;break;
    case 38: if(!face_point(v(61.5f,18.93f,70.5f)))return;break;
    case 39: if(elapsed<428)return;
      assert(aim(p).k==idx(61,18,70));left_trigger(true);break;
    case 40: if(elapsed<537)return;
      assert(own_cot(p,idx(61,18,70)));left_trigger(false);break;
    case 41: if(!face_point(v(61.5f,19.46f,65.5f)))return;break;
    case 42: if(elapsed<1138)return;
      assert(!p->deaths && !p->mine && p->ground && !blocked(p->pos));
      fire(false);
      { SDL_Event quit={.type=SDL_QUIT};assert(SDL_PushEvent(&quit)==1); }
      break;
    default:return;
  }
  phaseId++;when=now;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<512 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  assert(!openworld(argv[1],1,1,1701));
  pier_walk();
  act_tick((Cmd){.slot=0});
  Player *p=self();
  s.trust[0]=1;
  s.crit[WEST_MOTH].hp=s.crit[EAST_MOTH].hp=4;
  p->inv[BOARD]=25;p->inv[WOOL]=4;p->inv[BED]=1;
  assert(stamp_count()==2 && !blocked(p->pos) && valid(&s) && savegame());
  initial=digest(world,SZ);
  closeworld();
  test_pad_init();
  SDL_AtomicSet(&progress,3);
  if (getenv("LW_CAPTURE")) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));
  write_clip(argv[1]);
  printf("Outings %d intervals, %d over 1.5 frames, %d fishing, %d walking\n",frames,late,swims,steps);
  assert(phaseId==43 && scorePeak>1000 && fxPeak>1100 && frames>40 && swims>20 && steps>30);
  assert(openworld(argv[1],1,0,1)==1 && !movedOnLoad && valid(&s));
  assert(stamp_count()==3 && own_cot(self(),idx(61,18,70)) && !self()->inv[BOARD]);
  assert(self()->inv[BEAN]==1 && basket(&s,0,SUNFIN)==1 && digest(world,SZ)!=initial);
  closeworld();
  puts("PASS SDL pause, all eight outings, rewards, locked plan return, held cast and reel, earn tent, walk, build, set home, game audio and reopen");
}
