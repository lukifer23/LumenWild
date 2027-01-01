// Earn a Bell Yard on an untouched Haven using only SDL pad events.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 130
#define LW_BEFORE_UNDERWAY true
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
static int stage;
static D began,last;
static bool filming;
static void use_left(bool press) {
  test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,press ? 32767 : -32768);
}
static bool line_up(float yaw,float pitch) {
  Player *p=self();
  float dx=remainderf(yaw-p->yaw,2*PI),dy=pitch-p->pitch;
  if(fabsf(dx)+fabsf(dy)<.021f) { turn(0,0);return true; }
  turn(dx,dy);return false;
}
static bool sight(V q) {
  V d=add(q,mul(eyes(self()),-1));
  return line_up(atan2f(d.x,-d.z),atan2f(d.y,hypotf(d.x,d.z)));
}
static bool move_to(float x,float z) {
  Player *p=self();
  V q=v(x,p->pos.y,z);
  if(hypotf(q.x-p->pos.x,q.z-p->pos.z)>.09f) {
    walk_stick(q);
    return false;
  }
  walk_stick(p->pos);
  return p->ground;
}
static bool show_run(D ms,const char *name) {
  if(ms<(filming ? 1340u : 132u)) return false;
  grab(basepath,name);
  return true;
}
static int site,level;
static bool pressed;
static void retreat_stick(float x,float z) {
  Player *p=self();
  V d=v(x-p->pos.x,0,z-p->pos.z);
  float gap=hypotf(d.x,d.z);
  if(gap<.026f) walk_stick(p->pos);
  else walk_stick(add(p->pos,mul(d,gap<.10f ? 3.f : 1.1f)));
}
static bool quarry_step(bool refill) {
  Player *p=self();
  float z=66.5f+site;
  int y=level;
  if(!pressed) {
    retreat_stick(61.27f,z);
    if(hypotf(p->pos.x-61.27f,p->pos.z-z)>=.026f) return false;
    V target=refill ? v(59.99f,y+.35f,z) : v(60.12f,y+.50f,z);
    if(!sight(target)) return false;
    int k=idx(60,y,(int)z);
    if((refill ? aim(p).prev : aim(p).k)!=k) return false;
    if(!refill && !site && level==14) grab(basepath,"06-stone");
    if(refill) use_left(true);else fire(true);
    pressed=true;
  } else {
    int a=at(60,y,(int)z);
    if(refill ? a!=DIRT : a!=AIR) return false;
    if(refill) use_left(false);else fire(false);
    pressed=false;
    if(!site && level==16) grab(basepath,refill ? "10-filled" : "06-cut");
    if(refill ? ++level>17 : --level<14) {
      level=refill ? 15 : 17;
      site+=refill ? -1 : 1;
    }
    if(refill ? site<0 : site>2) return true;
  }
  last=millis();return false;
}
static void duel_frame(double hz) {
  (void)hz;
  D now=millis(),ms=now-last;
  Player *p=self();
  int clock=idx(65,18,67);
  if(!began) began=now;
  if(now-began>155000 || (stage && ms>7800)) {
    Hit h=aim(p);
    fprintf(stderr,"kit stage %d page %d row %d shape %d list %d pos %.3f %.3f %.3f yaw %.2f pitch %.2f aim %d %d %d prev %d level %d site %d pressed %d %s\n",
       stage,page,cur,pattern,kitDesk.open,p->pos.x,p->pos.y,p->pos.z,p->yaw,p->pitch,
       h.k%W,h.k/(W*W),h.k/W%W,h.prev,level,site,pressed,p->note);
    grab(basepath,"timeout");abort();
  }
  if(freeze || ms<(filming && stage!=21 && stage!=28 ? 194u : 90u)) return;
  switch(stage) {
    case 0: assert(page==TITLE);fire(false);tap(0);break;
    case 1: assert(page==CREATE && occupied);tap(11);break;
    case 2: assert(cur==3);tap(0);break;
    case 3: assert(page==PLAY && p->inv[BOARD]==16 && p->inv[LAMP]==3 && !p->inv[ROCK]);tap(6);break;
    case 4: assert(page==PAUSED);tap(9);break;
    case 5: assert(page==PLANS && cur==SINGLE);tap(6);break;
    case 6: assert(catalogOrigin==SINGLE);tap(13);break;
    case 7: if(cur==FIRE_PLAN) { tap(13);last=now;return; } tap(12);break; // Past Defense.
    case 8: case 9: tap(12);break;
    case 10: assert(cur==BELL_YARD);if(!show_run(ms,"00-index"))return;tap(0);break;
    case 11: assert(catalogOrigin<0 && cur==BELL_YARD);if(!show_run(ms,"01-plans"))return;tap(7);break;
    case 12: assert(kitDesk.open && kitDesk.shown.kit.shape==BELL_YARD);if(!show_run(ms,"02-list"))return;tap(0);break;
    case 13: assert(kitDesk.selected==ROCK && !kitDesk.quote);if(!show_run(ms,"03-stone"))return;tap(3);break;
    case 14: assert(showing_pin());if(!show_run(ms,"04-pin"))return;tap(6);break;
    case 15: assert(page==PLAY && !kitDesk.open && kitPin.kit.count);if(!move_to(64.5f,64.5f))return;break;
    case 16: if(!line_up(-PI*.5f,-.35f))return;break;
    case 17: if(!move_to(61.27f,64.5f))return;break;
    case 18: if(!line_up(PI,-.2f))return;break;
    case 19: if(!show_run(ms,"05-gather"))return;break;
    case 20: level=17;site=0;break;
    case 21: if(!quarry_step(false))return;break;
    case 22: assert(p->inv[ROCK]==3 && p->inv[DIRT]==9);if(!show_run(ms,"07-ready"))return;tap(12);break;
    case 23: assert(page==BOOK);if(!show_run(ms,"08-book"))return;tap(7);break;
    case 24: assert(showing_pin() && !kitDesk.quote);if(!show_run(ms,"09-stock"))return;tap(1);break;
    case 25: assert(page==BOOK && !kitDesk.open);tap(1);break;
    case 26: assert(page==PLAY);tap(10);break;
    case 27: assert(p->belt[p->slot]==DIRT);level=15;site=2;break;
    case 28: if(!quarry_step(true))return;break;
    case 29: assert(!p->inv[DIRT]);if(!line_up(0,-.20f))return;break;
    case 30: if(!move_to(61.27f,64.5f))return;break;
    case 31: if(!line_up(PI*.5f,-.35f))return;break;
    case 32: if(!move_to(65.5f,64.5f))return;break;
    case 33: if(!sight(v(65.5f,17.98f,67.5f)))return;tap(12);break;
    case 34: assert(page==BOOK);tap(7);break;
    case 35: assert(showing_pin());tap(0);break;
    case 36: assert(kitDesk.quote);if(!show_run(ms,"11-review"))return;tap(1);break;
    case 37: assert(!kitDesk.quote && p->inv[ROCK]==3 && !p->inv[BLOCK]);tap(0);break;
    case 38: assert(kitDesk.quote);tap(0);break;
    case 39: assert(!kitDesk.quote && !p->inv[ROCK] && p->inv[BLOCK]==4);if(!show_run(ms,"12-crafted"))return;tap(0);break;
    case 40: assert(page==PLAY && !kitPin.kit.count && pattern==BELL_YARD && p->belt[p->slot]==BOARD);if(!show_run(ms,"13-place"))return;use_left(true);break;
    case 41: if(world[clock]!=RUN_CLOCK)return;use_left(false);break;
    case 42: assert(p->inv[BOARD]==1 && p->inv[BLOCK]==1 && p->inv[LAMP]==2);if(!sight(v(65.5f,18.5f,67.5f)))return;break;
    case 43: if(!show_run(ms,"14-finished"))return;use_left(true);break;
    case 44: if(s.runs.run[0].mode!=RUN_WAIT)return;use_left(false);break;
    case 45: if(!move_to(65.5f,67.5f))return;break;
    case 46: if(!move_to(66.5f,69.5f))return;break;
    case 47: if(!move_to(65.5f,71.5f))return;break;
    case 48: if(!move_to(64.5f,69.5f))return;break;
    case 49: if(!move_to(65.5f,67.5f))return;break;
    case 50: {
      assert(s.runs.best[0].ticks && p->hp==10);
      if(!show_run(ms,"15-first-lap"))return;
      SDL_Event quit={.type=SDL_QUIT};assert(SDL_PushEvent(&quit)==1);break;
    }
    default:return;
  }
  stage++;last=now;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures();front();
  assert(!open_snapshot(basepath,1,1,1701,0,0,true));
  assert(savegame());
  closeworld();front();test_pad_init();SDL_AtomicSet(&progress,3);
  filming=getenv("LW_CAPTURE")!=NULL;
  if(filming) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args) && stage==51);
  write_clip(basepath);
  assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && committedHeader.magic==RUN_MAGIC);
  assert(s.runs.best[0].count==3 && s.runs.best[0].ticks && at(65,18,67)==RUN_CLOCK);
  for(int z=66;z<=68;z++) for(int y=15;y<=17;y++) assert(at(60,y,z)==DIRT);
  assert(self()->inv[BOARD]==1 && self()->inv[BLOCK]==1 && self()->inv[LAMP]==2);
  assert(fxPeak>500 && audioPeak<32767 && audibleSamples>22050);
  printf("PASS SDL build list, fresh Haven, pin, R2 quarry and L2 refill, review, craft, build, 3 bells, %u ticks, reopen and PCM peak %d\n",s.runs.best[0].ticks,audioPeak);
  closeworld();
}
