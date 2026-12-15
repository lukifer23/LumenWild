// Repeatable handheld route. Once the saved traveler reaches the fork,
// all play, menus, trigger edges and camera changes go through SDL.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 48
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
static int phaseId,frames,late,driverFrames,thirdFrames,peakSpeed;
static D begin,when,pausedTick,initialMap;
static Uint64 last;
static void brake(bool active) {
  test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,active ? 32767 : -32768);
}
static void duel_frame(double hz) {
  D now=millis();
  if(!begin) begin=now;
  Cart *c=s.railway.cart;
  Player *p=self();
  RailLog *h=s.railway.log;
  if(now-begin>54000) {
    fprintf(stderr,"Timeout phase %d page%d pos %.2f %.2f %.2f dir %d speed %d turn %d mail %d clock %u %s\n",
      phaseId,page,p->pos.x,p->pos.y,p->pos.z,c->exit,c->speed,c->turn,c->mail,c->clock,p->note);
    abort();
  }
  if(page==PLAY) {
    Uint64 tick=SDL_GetPerformanceCounter();
    if (last) { frames++;late+=(tick-last)*hz/SDL_GetPerformanceFrequency()>1.5; }
    last=tick;
    assert(!p->mine && !p->deaths);
    if(riding(0)) {
      assert(!terrain_overlap(p->pos,cartBody) && !actor_collision(p->pos,cartBody,p,NULL));
      if(c->speed) { if(third) thirdFrames++;else driverFrames++; }
      peakSpeed=max(peakSpeed,c->speed);
    }
  } else last=0;
  if(freeze) return;
  assert(pad && SDL_GameControllerGetJoystick(pad)==stick);
  D elapsed=now-when;
  if(elapsed<153 && phaseId!=7 && phaseId!=14 && phaseId!=20) return;
  switch(phaseId) {
    case 0: assert(page==TITLE);tap(0);break;
    case 1: assert(page==CREATE && occupied);tap(11);break;
    case 2: tap(0);break;
    case 3: if(elapsed<725) return;
      assert(page==PLAY && has_line(&s));tap(6);break;
    case 4: if(elapsed<757) return;
      assert(page==PAUSED);pausedTick=s.tick;tap(13);break;
    case 5: if(elapsed<1456) return;
      assert(page==RAIL_BOOK && !cur && s.tick==pausedTick);tap(0);break;
    case 6: if(elapsed<484) return;
      assert(page==PLAY && tracking==LINE_ROUTE);break;
    case 7: {
      V q=v(70.5f,4,36.5f);
      if (dist(p->pos,q)>.11f) { walk_stick(q);return; }
      walk_stick(p->pos);break;
    }
    case 8: if(elapsed<667) return;
      assert(at_depot(track_under(p)));tap(3);break;
    case 9: if(elapsed<670) return;
      assert(riding(0) && !c->clock);tap(9);break;
    case 10: if(elapsed<481) return;
      assert(c->turn==TURN_LEFT);tap(0);break;
    case 11: if(elapsed<420) return;
      assert(c->cruise && c->speed && c->clock);brake(true);break;
    case 12: if(elapsed<185) return;
      assert(!c->speed && !c->cruise);brake(false);break;
    case 13: if(elapsed<257) return;
      assert(!c->speed);fire(true);break;
    case 14: if(c->turn || c->exit!=3 || c->clock<34) return;
      tap(10);break;
    case 15: if(!(c->mail&1) || c->flash>19) return;
      assert(c->turn==TURN_RIGHT);fire(false);tap(6);break;
    case 16: if(elapsed<769) return;
      assert(page==PAUSED);tap(2);break;
    case 17: assert(page==PLAY && third);fire(true);break;
    case 18: if(c->turn || c->exit!=2) return;
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,-31400);break;
    case 19: if(c->turn!=TURN_LEFT) return;
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,0);break;
    case 20: if(c->turn || c->exit!=1) return;
      assert(c->mail==3);tap(13);break;
    case 21: if(c->turn || c->exit!=2 || c->mail!=7) return;
      tap(11);break;
    case 22: if(!h->trips) return;
      assert(!c->speed && !c->clock && !c->mail && h->medals==3);
      break;
    case 23: if(elapsed<1700) return;
      assert(!c->speed && !c->clock && at_depot(c->tie));fire(false);tap(4);break;
    case 24: if(elapsed<1418) return;
      assert(page==RAIL_BOOK && line_complete(&s));tap(3);break;
    case 25: if(elapsed<1040) return;
      assert(page==RAIL_BOOK && cur==1);tap(1);break;
    case 26: assert(page==PLAY);tap(3);break;
    case 27: assert(c->whistle);tap(1);break;
    case 28: if(elapsed<725) return;
      assert(!riding(0) && valid(&s) && at_depot(track_under(p)));
      turn(0,0);
      { SDL_Event quit={.type=SDL_QUIT}; assert(SDL_PushEvent(&quit)==1); }
      break;
    default:return;
  }
  phaseId++;when=now;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<512 && !mkdir(argv[1],0700));
  for(int i=0;i<N;i++) peers[i].fd=-1;
  assert(!open_snapshot(argv[1],1,1,1701,0,0,true));
  approach_cave();
  walk_to(68.5f,43.5f);walk_to(70.5f,43.5f);
  look_at(v(70.5f,5.85f,38.1f));
  assert(valid(&s) && savegame());
  initialMap=digest(world,SZ);
  closeworld();
  test_pad_init();
  SDL_AtomicSet(&progress,3);
  if(getenv("LW_CAPTURE")) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));
  write_clip(argv[1]);
  printf("Railway %d intervals, %d late, %d driver, %d chase, peak %d, audio %d/%d\n",frames,late,driverFrames,thirdFrames,peakSpeed,scorePeak,fxPeak);
  assert(phaseId==29 && scorePeak>1000 && fxPeak>1100 && peakSpeed==CART_TOP && driverFrames>45 && thirdFrames>45);
  assert(openworld(argv[1],1,0,1)==1 && !movedOnLoad && valid(&s));
  assert(!riding(0) && s.railway.log->trips==1 && s.railway.log->medals==3 && digest(world,SZ)==initialMap);
  closeworld();
  puts("PASS SDL guide, left stick steps, Y board, A roll, L2 stop, held R2, shoulders, stick and D-pad switching, camera, gold, held arrival, whistle, dismount and reload");
}
