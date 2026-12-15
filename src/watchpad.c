// Launch from the title and send only SDL input. Observe the real clock,
// world, mixer, screen and profile, including one deliberate lamp strike.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 96
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
#include "watchcourse.h"
static int stage,frames,late,pausedAt,paid=-1;
static bool filming,turned;
static Uint64 lastFrame;
static D began,last;
static void press_key(SDL_Scancode code) {
  SDL_Event e={.key={.type=SDL_KEYDOWN}};
  e.key.keysym.scancode=code;
  e.key.state=SDL_PRESSED;
  assert(SDL_PushEvent(&e)==1);
  e.type=SDL_KEYUP;e.key.state=SDL_RELEASED;
  assert(SDL_PushEvent(&e)==1);
}
static void lock_on(Player *p,V point) {
  V d=add(point,mul(eyes(p),-1));
  turn(remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI),atan2f(d.y,hypotf(d.x,d.z))-p->pitch);
}
static void battle_pad(void) {
  Player *p=self();
  LanternWatch *w=&watchRun;
  V point;
  int target=watch_course(&point);
  static int before=-1,snack=-60,previous=-1,tapped=-1;
  if(before>w->elapsed) { snack=-60;previous=-1;tapped=-1;paid=-1; }
  if(before==w->elapsed) return;
  before=w->elapsed;
  if(w->cleared!=previous) {
    previous=w->cleared;
    printf("Wave %d  clears %d  HP %d  lamp %d  stars %d  tick %d\n",w->wave,w->cleared,p->hp,w->health,p->inv[STAR],w->elapsed);
    if(w->cleared==3) grab(basepath,w->eclipse ? "13-eclipse-wave" : "07-wave");
  }
  if(p->hp<=7 && p->inv[BUSH] && w->elapsed-snack>=45) {tap(3);snack=w->elapsed;}
  if(w->eclipse) {
    if(w->health<=(w->delay ? 5 : 4) && p->inv[STAR]>=REPAIR_COST && beside_lamp()) tap(2);
    else if(w->delay && w->delay<(filming ? 159 : 193)) tap(11);
  } else if(w->delay) {
    fire(false);turn(0,0);
    if(!w->repairs && w->health<6 && p->inv[STAR]>=4) {
      if (!beside_lamp()) {
        V to=add(p->pos,mul(watch_center(),-1));
        V q=add(watch_center(),mul(to,1.54f/fmaxf(.2f,hypotf(to.x,to.z))));
        walk_stick(q);
        return;
      }
      walk_stick(p->pos);
      if(paid<0) { paid=p->inv[STAR];tap(2);tapped=w->elapsed; }
      return;
    }
    if(w->repairs==1 && tapped>0) {
      assert(p->inv[STAR]==paid-REPAIR_COST);
      grab(basepath,"06-mend");
      tapped=-1;
    }
    walk_stick(point);
    if(w->delay<(filming ? 115 : 168)) tap(11);
    return;
  }
  walk_stick(point);
  if(target<0) {fire(false);turn(0,0);return;}
  Mob *m=s.crit+target;
  lock_on(p,spirit_center(m));
  if(wisp_flare(target) && wisp_beat(target)>=49 && dist(m->pos,p->pos)<1.37f &&
     face_wisp(p,m) && !s.brace[0].window && !s.brace[0].cool) tap(1);
  if(w->focus==STAR_ROD) fire(attack_target(p,aim(p))>=0 && !s.journey.charm[0].flight);
  else fire(attack_target(p,aim(p))>=0 || (p->cool && dist(p->pos,m->pos)<3.85f));
  if(s.impact[0].target && s.impact[0].hitTick==s.tick && hitCues==1) grab(basepath,"05-hit");
}
static void duel_frame(double hz) {
  D now=millis();
  if(!began) began=now;
  if(freeze) return;
  D ms=now-last;
  LanternWatch *w=&watchRun;
  Player *p=self();
  if(now-began>91500 || (stage>0 && stage!=13 && stage!=20 && ms>12800)) {
    printf("Stage %d page %d wave %d elapsed %d HP %d flame %d paid %d point %.2f %.2f yaw %.2f pitch %.2f\n",
           stage,page,w->wave,w->elapsed,p->hp,w->health,paid,p->pos.x,p->pos.z,p->yaw,p->pitch);
    grab(basepath,"timeout");abort();
  }
  assert(!client && listenfd<0 && !savefile[0]);
  if((stage>=11 && stage<=13) || stage==20) {
    Uint64 stamp=SDL_GetPerformanceCounter();
    if(lastFrame) { frames++;if((stamp-lastFrame)*hz>1.5*SDL_GetPerformanceFrequency()) late++; }
    lastFrame=stamp;
  }
  if(stage!=13 && stage!=20 && ms<(filming ? 470u : 120u)) return;
  switch(stage) {
    case 0: assert(page==TITLE);fire(false);tap(2);break;
    case 1: assert(training && !on_watch());grab(basepath,"00-ring");tap(3);break;
    case 2: assert(on_watch() && w->choosing);grab(basepath,"01-map");tap(14);break;
    case 3: assert(w->site==1 && !w->elapsed);tap(13);break;
    case 4: assert(!w->site && w->focus==GALE_BELL);tap(0);break;
    case 5: assert(!w->choosing && w->delay);grab(basepath,"02-prep");tap(6);break;
    case 6: assert(arena.paused);pausedAt=w->elapsed;grab(basepath,"pause");break;
    case 7: assert(w->elapsed==pausedAt);tap(0);break;
    case 8: {
      assert(!arena.paused && p->inv[BOARD]==10);
      Hit h=aim(p);
      if(h.k!=idx(RING_X-2,RING_Y-1,RING_Z+1)) {
        lock_on(p,v(RING_X-1.5f,RING_Y,RING_Z+1.5f));return;
      }
      turn(0,0);
      test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,32767);
      break;
    }
    case 9:
      if(p->inv[BOARD]==10) return;
      assert(p->inv[BOARD]==9 && at(RING_X-2,RING_Y,RING_Z+1)==BOARD);
      grab(basepath,"03-cover");test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,-32768);
      fire(true);break;
    case 10:
      if(p->inv[BOARD]==9) return;
      assert(p->inv[BOARD]==10 && at(RING_X-2,RING_Y,RING_Z+1)==AIR);
      fire(false);tap(9);break;
    case 11:
      if(w->look) return;
      assert(!beside_lamp() && w->delay);
      tap(11);break;
    case 12:
      if(!turned && w->alive && ms>1800) { turned=true;tap(10); }
      if(!w->lost) return;
      assert(w->alive==2 && w->health==5);
      grab(basepath,"04-alarm");break;
    case 13:
      if(!watch_over()) {battle_pad();return;}
      fire(false);turn(0,0);walk_stick(p->pos);
      grab(basepath,"08-result");
      printf("Watch won %d HP %d flame %d repairs %d clears %d in %d ticks, %d of %d late\n",
             w->won,p->hp,w->health,w->repairs,w->cleared,w->elapsed,late,frames);
      assert(w->won && w->cleared==9 && w->repairs==1 && w->newBest && !w->recordError);
      break;
    case 14: if(ms<(filming ? 2400u : 210u)) return;tap(3);break;
    case 15: assert(w->choosing && watchBook.best[0][GALE_BELL].ticks);grab(basepath,"09-medal");tap(3);break;
    case 16: assert(w->eclipse && w->choosing);tap(10);break;
    case 17:
      assert(w->eclipse && w->focus==STAR_ROD);
      grab(basepath,"10-eclipse");tap(0);break;
    case 18:
      assert(!w->choosing && w->delay && !w->lost && !w->repairs && p->inv[BOARD]==6);
      grab(basepath,"11-dark");tap(11);break;
    case 19:
      assert(!w->delay && w->alive==3);
      grab(basepath,"12-gates");lastFrame=0;break;
    case 20:
      if(!watch_over()) {battle_pad();return;}
      fire(false);turn(0,0);walk_stick(p->pos);
      grab(basepath,"14-eclipse-result");
      printf("Eclipse won %d HP %d flame %d repairs %d clears %d in %d ticks, %d of %d late total\n",
             w->won,p->hp,w->health,w->repairs,w->cleared,w->elapsed,late,frames);
      assert(w->won && w->cleared==12 && w->newBest && !w->recordError);
      break;
    case 21: if(ms<(filming ? 2300u : 210u)) return;tap(0);break;
    case 22:
      assert(!w->choosing && w->eclipse && w->delay && !w->lost && !w->repairs);
      tap(6);break;
    case 23: assert(arena.paused);tap(3);break;
    case 24: assert(w->choosing && w->eclipse && watchBook.best[4][STAR_ROD].ticks);tap(14);break;
    case 25: assert(w->choosing && w->site==1 && !w->eclipse);grab(basepath,"15-tide");tap(1);break;
    case 26:
      assert(!training && page==TITLE);
      if(filming) { stage=39;break; }
      press_key(SDL_SCANCODE_E);break;
    case 27: assert(training && !on_watch());press_key(SDL_SCANCODE_Q);break;
    case 28: assert(on_watch() && w->choosing && !w->site);press_key(SDL_SCANCODE_RIGHT);break;
    case 29: assert(w->site==1);press_key(SDL_SCANCODE_LEFT);break;
    case 30: assert(!w->site);press_key(SDL_SCANCODE_RIGHTBRACKET);break;
    case 31: assert(w->focus==STAR_ROD);press_key(SDL_SCANCODE_RETURN);break;
    case 32: assert(!w->choosing && w->delay);press_key(SDL_SCANCODE_TAB);break;
    case 33: assert(w->alive==2 && !w->delay);press_key(SDL_SCANCODE_ESCAPE);break;
    case 34: assert(arena.paused);press_key(SDL_SCANCODE_Q);break;
    case 35:
      assert(w->choosing && w->focus==STAR_ROD);
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,-28000);break;
    case 36:
      if(!w->site) return;
      assert(w->site==3);test_axis(SDL_CONTROLLER_AXIS_LEFTX,0);break;
    case 37: assert(w->choosing && w->site==3);press_key(SDL_SCANCODE_ESCAPE);break;
    case 38: assert(!training && page==TITLE);press_key(SDL_SCANCODE_E);break;
    case 39:
      assert(training && !on_watch());
      press_key(SDL_SCANCODE_ESCAPE);press_key(SDL_SCANCODE_ESCAPE);
      puts("PASS Watch SDL keyboard, cycling courts with arrows and stick, loadout, early start, pause, maps and Escape");
      break;
    case 40: {
      assert(!training && page==TITLE);
      SDL_Event quit={.type=SDL_QUIT};assert(SDL_PushEvent(&quit)==1);break;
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
  assert(!lumenwild_entry(3,args) && stage==41);
  write_clip(basepath);
  WatchBook t;
  assert(watch_read(&t,NULL,NULL) && t.best[0][GALE_BELL].ticks && t.best[4][STAR_ROD].ticks && empty_slot(argv[1],1));
  assert(fxPeak>1500 && audioPeak<32767 && audibleSamples>22050 && hitCues>=9);
  printf("PASS Watch, real SDL L2 cover, R2 recover, L1 lamp, R1 wisp, nine clears, X repair, Eclipse Rod, twelve clears, both medals, retry and title, %u hits PCM peak %d\n",hitCues,audioPeak);
}
