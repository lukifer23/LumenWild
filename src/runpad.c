// Start at the real meadow with the ingredients for Sky Crown. Every
// move, leap, record and menu selection is driven by SDL gamepad input.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 72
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
static bool jump_towards(float x,float z,int h) {
  static int lastJump;
  Player *p=self();
  if(p->pos.y>h-.95f) {
    float yaw=h==22 ? PI : -PI*.5f;
    line_up(yaw,-.72f);
  }
  if(p->pos.y<h && !p->ground) {
    if(p->vy>0 && p->pos.y>h-.28f) walk_stick(v(x,h,z));
    return false;
  }
  if(lastJump!=stage && p->pos.y>=h+1.1f) { grab(basepath,h==22 ? "09-first-leap" : "12-second-leap");lastJump=stage; }
  if(p->pos.y<h) return false;
  if(!move_to(x,z)) return false;
  turn(0,0);return true;
}
static void duel_frame(double hz) {
  (void)hz;
  D now=millis(),ms=now-last;
  Player *p=self();
  CourseRun *run=&s.runs.run[me];
  int clock=idx(65,18,67);
  if(!began) began=now;
  if(now-began>95000 || (stage && ms>6400)) {
    fprintf(stderr,"run stage %d page %d row %d shape %d pos %.2f %.2f %.2f yaw %.2f pitch %.2f aim %d block %d mode %d bells %x %s\n",
       stage,page,cur,pattern,p->pos.x,p->pos.y,p->pos.z,p->yaw,p->pitch,aim(p).k,
       aim(p).k<0 ? -1 : world[aim(p).k],run->mode,run->lap.order,p->note);
    grab(basepath,"timeout");abort();
  }
  if(freeze || ms<(filming ? 213u : 90u)) return;
  switch(stage) {
    case 0: assert(page==TITLE);fire(false);tap(0);break;
    case 1: assert(page==CREATE && occupied);tap(11);break;
    case 2: assert(cur==3);tap(0);break;
    case 3:
      assert(page==PLAY && audio && !s.runs.built);
      if(!sight(v(65.5f,17.98f,67.5f)))return;
      tap(6);break;
    case 4: assert(page==PAUSED);tap(9);break;
    case 5: assert(page==PLANS && cur==SINGLE);use_left(true);break;
    case 6:
      // Bell Run is the second set back, behind Defense.
      if(cur==FIRE_PLAN) { static int beat;use_left(beat++&1);return; }
      assert(cur==CLOCK_TILE);use_left(false);break;
    case 7: tap(12);break;
    case 8: tap(12);break;
    case 9: tap(12);break;
    case 10: if(!show_run(ms,"01-yard"))return;tap(12);break;
    case 11: assert(cur==KITE_JUMP);tap(12);break;
    case 12: assert(cur==SKY_CROWN);if(!show_run(ms,"02-sky"))return;tap(0);break;
    case 13: assert(pattern==SKY_CROWN && page==PLAY);if(!show_run(ms,"03-preview"))return;use_left(true);break;
    case 14: if(world[clock]!=RUN_CLOCK)return;use_left(false);break;
    case 15:
      assert(!p->inv[BOARD] && !p->inv[LAMP] && !p->inv[BLOCK] && !p->inv[WOOL]);
      if(!line_up(PI,.25f))return;
      break;
    case 16: if(!show_run(ms,"04-course"))return;break;
    case 17: if(!sight(v(65.5f,18.72f,67.5f)))return;tap(3);break;
    case 18: assert(page==COURSE_CARD);if(!show_run(ms,"05-chart"))return;tap(13);break;
    case 19: assert(courseCard.item==7);tap(3);break;
    case 20: assert(courseCard.tab==DIAL_RULES);if(!show_run(ms,"06-guide"))return;tap(1);break;
    case 21: assert(courseCard.tab==DIAL_MAP);tap(1);break;
    case 22: assert(page==PLAY && aim(p).k==clock);use_left(true);break;
    case 23: if(run->mode!=RUN_WAIT)return;use_left(false);break;
    case 24: if(!move_to(65.5f,67.5f))return;break;
    case 25: assert(run->mode==RUN_READY);if(!line_up(PI*.5f,-.39f))return;break;
    case 26: if(!show_run(ms,"07-ready"))return;break;
    case 27: if(!move_to(67.5f,67.5f))return;break;
    case 28: assert(run->mode==RUN_LIVE && rung_count(run->lap.order)==1);
             if(!sight(v(67.5f,19.1f,69.5f)))return;
             break;
    case 29: if(!show_run(ms,"08-spring"))return;break;
    case 30: if(!move_to(67.5f,69.5f))return;break;
    case 31: assert(paw_floor(stood_on(p))==SPRING_MAT);
             if(!line_up(PI,.18f))return;
             tap(0);break;
    case 32: if(!jump_towards(67.5f,71.5f,22))return;break;
    case 33:
      assert(rung_count(run->lap.order)==2);
      if(!sight(v(65.5f,22.14f,71.5f)))return;
      break;
    case 34: if(!show_run(ms,"10-next"))return;break;
    case 35: if(!move_to(65.5f,71.5f))return;break;
    case 36: assert(paw_floor(stood_on(p))==SPRING_MAT);
             if(!line_up(-PI*.5f,.17f))return;
             break;
    case 37: if(!show_run(ms,"11-launch"))return;tap(0);break;
    case 38: if(!jump_towards(63.5f,71.5f,25))return;break;
    case 39: assert(rung_count(run->lap.order)==3);
             if(!line_up(0,-.41f))return;
             break;
    case 40: if(!show_run(ms,"13-top"))return;break;
    case 41: if(!move_to(63.5f,69.5f))return;assert(rung_count(run->lap.order)==4);break;
    case 42: assert(rung_count(run->lap.order)>=4);
             if(!move_to(63.5f,67.5f))return;
             break;
    case 43: assert(rung_count(run->lap.order)==5);if(!line_up(PI*.5f,-.99f))return;break;
    case 44: if(!show_run(ms,"14-finish-line"))return;break;
    case 45: if(!move_to(65.5f,67.5f))return;break;
    case 46:
      assert(run->mode==RUN_BEST && s.runs.medals==RUN_RIBBONS && p->hp==10);
      if(!line_up(PI,-.36f))return;
      break;
    case 47: if(!show_run(ms,"15-win"))return;break;
    case 48: if(!line_up(PI,-1.4f))return;tap(3);break;
    case 49: assert(page==COURSE_CARD);tap(0);break;
    case 50: assert(courseCard.trace);if(!show_run(ms,"16-route"))return;tap(2);break;
    case 51: assert(courseCard.tab==DIAL_TIMES);if(!show_run(ms,"17-best"))return;tap(6);break;
    case 52: assert(page==PLAY);tap(2);break;
    case 53: assert(page==BAG);tap(2);break;
    case 54: assert(page==GEAR);tap(3);break;
    case 55: assert(page==STYLE);tap(11);break;
    case 56: assert(style_id(cur)==SKYRUNNER);if(!show_run(ms,"18-outfit"))return;tap(0);break;
    case 57: assert(s.outfit[me]==SKYRUNNER);tap(10);break;
    case 58: if(!show_run(ms,"19-coat"))return;tap(1);break;
    case 59: assert(page==GEAR);tap(1);break;
    case 60: if(!line_up(PI,-.27f))return;break;
    case 61: {
      assert(page==PLAY && p->hp==10);
      if(!show_run(ms,"20-sleeve"))return;
      SDL_Event quit={.type=SDL_QUIT};assert(SDL_PushEvent(&quit)==1);break;
    }
    default: return;
  }
  last=now;stage++;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures();front();
  assert(!open_snapshot(basepath,1,1,1701,0,0,true));
  Player *p=self();
  p->pos=v(65.5f,18.02f,64.5f);
  p->yaw=PI;p->pitch=-.05f;p->ground=1;
  Blueprint b=blueprint(SKY_CROWN);
  for(int j=1;j<ITEMS;j++) p->inv[j]=b.cost[j];
  assert(!blocked(p->pos) && !actor_collision(p->pos,person,p,NULL) && savegame());
  closeworld();front();test_pad_init();SDL_AtomicSet(&progress,3);
  filming=getenv("LW_CAPTURE")!=NULL;
  if(filming) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args) && stage==62);
  write_clip(basepath);
  assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && committedHeader.magic==RUN_MAGIC);
  assert(s.runs.medals==RUN_RIBBONS && s.outfit[0]==SKYRUNNER);
  assert(s.runs.best[0].count==5 && s.runs.best[0].ticks && !s.runs.best[1].origin);
  assert(s.runs.pad[0].serial==2 && at(65,18,67)==RUN_CLOCK);
  assert(fxPeak>500 && audioPeak<32767 && audibleSamples>22050);
  printf("PASS SDL Bell Run, 62 stages, Sky Crown, chart, two springs, five bells, %u ticks, outfit, reopen, PCM peak %d\n",s.runs.best[0].ticks,audioPeak);
  closeworld();
}
