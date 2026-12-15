// The fixture follows the whole earned Haven route. The final approach,
// timing, service and outfit reward use SDL in the actual game.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 52
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
#include "cookroute.h"
static int stage,marks,frames,late,menuFrames,mistakes;
static D begin,when,pausedTick,last;
static bool aim_toward(V target) {
  Player *p=self();
  V delta=add(target,mul(eyes(p),-1));
  float angle=remainderf(atan2f(delta.x,-delta.z)-p->yaw,2*PI);
  float pitch=atan2f(delta.y,hypotf(delta.x,delta.z))-p->pitch;
  if (fabsf(angle)+fabsf(pitch)<.019f) { turn(0,0);return true; }
  turn(angle,pitch);return false;
}
static bool walk_to_point(V q) {
  walk_stick(q);
  return hypotf(self()->pos.x-q.x,self()->pos.z-q.z)<.07f;
}
static void duel_frame(double hz) {
  D now=millis();
  if (!begin) begin=now;
  Player *p=self();
  if (now-begin>64000) {
    fprintf(stderr,"Kitchen timeout stage %d page %d pos %.2f %.2f %.2f turn %.2f %.2f served %u step %d %s\n",
            stage,page,p->pos.x,p->pos.y,p->pos.z,p->yaw,p->pitch,s.cook[0].served,kitchen.step,notice);
    abort();
  }
  if(page==PLAY) {
    if (last) { frames++;late+=(now-last)*hz>1500; }
    last=now;
  } else last=0;
  if (page==COOKBOOK) {
    if (pausedTick) assert(pausedTick==s.tick);
    pausedTick=s.tick;menuFrames++;
  } else pausedTick=0;
  if (stage==9 && now-when>242) fire(false);
  if (freeze) return;
  assert(pad && SDL_GameControllerGetJoystick(pad)==stick);
  D ms=now-when;
  if (ms<170 && stage!=8) return;
  int oven=idx(88,18,66);
  switch(stage) {
    case 0:assert(page==TITLE);tap(0);break;
    case 1:assert(page==CREATE);if(slot!=5) { tap(10);when=now;return; }assert(occupied);tap(11);break;
    case 2:tap(0);break;
    case 3:
      assert(page==PLAY && !s.cook[me].served && night_market(1));
      if (ms<2130 || !walk_to_point(v(85.5f,18,66.5f))) return;
      break;
    case 4:if(!aim_toward(v(88.5f,18.72f,66.5f))) return; break;
    case 5:
      if (ms<605) return;
      assert(page==PLAY && aim(p).k==oven && can_cook(p,aim(p)));
      tap(3);break;
    case 6:
      assert(page==COOKBOOK && kitchen.order.dish==s.cook[me].served);
      if (ms<931) return;
      if (kitchen.order.dish==BERRY_BUN) {tap(14);tap(13);}
      if (kitchen.order.dish==REEF_POT) { assert(kitchen.order.fish==MOON_EEL);tap(3); }
      break;
    case 7:if(ms<385)return;tap(0);break;
    case 8:
      if(page!=COOKBOOK || kitchen.screen==MENU_CARD || ms<165) return;
      if (kitchen.screen==AT_STOVE) {
        if (kitchen.step && now-kitchen.start<TOSS_MS) return;
        int goal=flip_target(&kitchen.order,kitchen.step);
        if (!kitchen.visible || abs(pan_mark(kitchen.shown)-goal)>3) return;
        tap(0);marks++;when=now;return;
      }
      assert(kitchen.screen==TASTE);
      mistakes+=FLIPS-flip_count(&kitchen.order);
      if (ms>847 && !kitchen.order.number) fire(true);
      if(ms<1270) return;
      tap(kitchen.order.dish==MOON_TART ? 2 : 0);break;
    case 9:
      if (ms<834) return;
      assert(page==PLAY && !p->fly && p->ground && !p->mine && aim(p).k==oven && world[oven]==OVEN);
      assert(s.cook[me].served==kitchen.order.number+1 && p->inv[BOARD]==16-(int)s.cook[me].served);
      if (s.cook[me].served<DISHES) {stage=5;return;}
      assert(outfit_ready(PASTRY_CHEF) && tracking==VISIT_ROUTE+MOON_TART);
      break;
    case 10:
      if (!walk_to_point(v(86.5f,18,64.5f))) return;
      break;
    case 11:
      if (!aim_toward(add(s.crit[9].pos,v(0,1.21f,0)))) return;
      break;
    case 12:
      if(ms<1350)return;
      assert(page==PLAY && resident_contact(p,aim(p))==9 && can_share(9));
      tap(3);break;
    case 13:if(ms<1160)return;assert(page==TALK && speaker==9);tap(10);break;
    case 14:if(ms<1300)return;assert(page==TALK && shared(MOON_TART) && !tracking);tap(10);break;
    case 15:if(ms<1825)return;assert(page==PLANS && cur==MOON_STAGE && unlocked(cur));tap(1);break;
    case 16:assert(page==TALK && speaker==9);tap(1);break;
    case 17:if(ms<1330)return;assert(page==PLAY);tap(2);break;
    case 18:assert(page==BAG);tap(2);break;
    case 19:assert(page==GEAR);tap(3);break;
    case 20:assert(page==STYLE);tap(11);break;
    case 21:assert(style_id(cur)==PASTRY_CHEF);tap(0);break;
    case 22:if (ms<890)return;assert(s.outfit[me]==PASTRY_CHEF);tap(10);break;
    case 23:if (ms<414)return;tap(10);break;
    case 24:if (ms<462)return;tap(1);break;
    case 25:tap(1);break;
    case 26:
      assert(page==PLAY);
      if (!walk_to_point(v(85.5f,18,68.5f)))return;
      if (!aim_toward(v(85.5f,19.18f,62.5f)))return;
      tap(6);break;
    case 27:assert(page==PAUSED);tap(2);break;
    case 28:
      if(ms<1455)return;
      assert(page==PLAY && third && shoulder_view(&(Player){0},p) && s.outfit[me]==PASTRY_CHEF && s.cook[me].left);
      { SDL_Event e={.type=SDL_QUIT};assert(SDL_PushEvent(&e)==1); }
      break;
    default:return;
  }
  when=now;stage++;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<500 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  strcpy(basepath,argv[1]);
  textures();front();market_kitchen(basepath);
  // Repair the trench dug for the fair. Start the movie with a real
  // approach across the new dirt path instead of teleporting the cook.
  assert(self()->inv[DIRT]>=2 && !at(86,17,65) && !at(86,16,65));
  furnish(86,16,65,DIRT,v(86.16f,15.99f,65.5f));
  stack_on(86,17,65,DIRT);
  act_tick((Cmd){.slot=5});
  walk_to(85.5f,65.5f);
  walk_to(85.5f,70.5f);
  look_at(v(85.5f,20.2f,62.5f));
  assert(savegame());closeworld();
  test_pad_init();
  SDL_AtomicSet(&progress,3);
  if(getenv("LW_CAPTURE")) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));
  write_clip(argv[1]);
  printf("Supper %d intervals, %d late, %d table frames, %d/12 stars\n",frames,late,menuFrames,marks-mistakes);
  assert(stage==29 && marks==12 && mistakes<=1 && menuFrames>550 && frames>30);
  assert(scorePeak>1000 && fxPeak>1000);
  assert(openworld(argv[1],5,0,1)==1 && valid(&s) && !movedOnLoad);
  assert(shared(MOON_TART) && !tracking && s.cook[0].served==4 && nourished(0,MOON_TART) && s.outfit[0]==PASTRY_CHEF);
  assert(!s.anglers[0].fish && self()->inv[FRUIT]==4 && self()->inv[BUSH]==2 && self()->inv[BEAN]==3);
  closeworld();
  free(movie);
  puts("PASS SDL earned night market, stick approach, Y recipes, slow and normal A timing, cook four dishes, X track and R1 share then view gift, fit chef outfit, shoulder and reopen");
}
