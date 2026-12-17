// Start from the title and finish the course on untouched terrain.
// Drive SDL only. Read the current objective to wait for real outcomes.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_RECORD_COPY
#define LW_CLIP_SECONDS 75
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
static D began,atStep;
static int part;
static bool face_point(V q) {
  V d=add(q,mul(eyes(self()),-1));
  float yaw=remainderf(atan2f(d.x,-d.z)-self()->yaw,2*PI);
  float pitch=atan2f(d.y,hypotf(d.x,d.z))-self()->pitch;
  if(fabsf(yaw)+fabsf(pitch)<.022f) { turn(0,0);return true; }
  turn(yaw,pitch);return false;
}
static void duel_frame(double hz) {
  (void)hz;
  D now=millis();
  if(!began) began=atStep=now;
  D ms=now-atStep;
  Player *p=self();
  if(ms>6500 || now-began>74000) {
    fprintf(stderr,"step %d lesson %d page %d row %d position %.2f %.2f %.2f\n",
            part,coach.stage,page,cur,p->pos.x,p->pos.y,p->pos.z);
    grab(basepath,"timeout");abort();
  }
  if(freeze || (part!=13 && ms<(movie ? 630u : 155u))) return;
  switch(part) {
    case 0: assert(page==TITLE);tap(9);break;
    case 1: assert(page==CREATE && !occupied && mode==1);tap(0);break;
    case 2: assert(page==PLAY && coach.active);test_axis(SDL_CONTROLLER_AXIS_LEFTY,29000);break;
    case 3:
      if(coach.stage==WALK_LESSON) return;
      walk_stick(p->pos);turn(1,0);break;
    case 4:
      if(coach.stage==LOOK_LESSON) return;
      turn(0,0);tap(0);break;
    case 5:
      if(!p->ground || coach.stage!=GUARD_LESSON) return;
      pad_press_edge(1,true);walk_stick(v(64.5f,18,66.5f));break;
    case 6:
      assert(coach.stage==RUN_LESSON);pad_press_edge(1,false);
      pad_press_edge(4,true);pad_press_edge(9,true);pad_press_edge(4,false);break;
    case 7:
      pad_press_edge(9,false);walk_stick(p->pos);
      assert(coach.stage==BELT_LESSON && !p->slot);tap(10);break;
    case 8: assert(coach.stage==PLANK_LESSON);tap(9);break;
    case 9: {
      assert(coach.stage==BUILD_LESSON);
      V camp=v(64.5f,18,66.5f);
      if (dist(p->pos,camp)>.10f) { walk_stick(camp);return; }
      walk_stick(p->pos);
      if(!face_point(v(p->pos.x,17.8f,p->pos.z+2.4f))) return;
      test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,32767);break;
    }
    case 10:
      test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,-32768);
      if(coach.stage!=PICK_LESSON) grab(basepath,"place-error");
      assert(coach.stage==PICK_LESSON && p->inv[BOARD]==15);tap(10);break;
    case 11: tap(8);break;
    case 12: assert(coach.stage==DIG_LESSON && !p->slot);fire(true);break;
    case 13:
      if(coach.stage==DIG_LESSON) return;
      fire(false);assert(p->inv[BOARD]==16);tap(2);break;
    case 14: assert(page==BAG);tap(2);break;
    case 15: assert(page==GEAR);tap(1);break;
    case 16: tap(12);break;
    case 17:
      assert(page==BOOK);
      if(recipes[cur].out!=STEPS) { tap(12);atStep=now;return; }
      tap(0);break;
    case 18: assert(p->inv[STEPS]==6);tap(1);break;
    case 19: tap(2);break;
    case 20:
      assert(page==BAG);
      if(cur!=STEPS-1) { tap(12);atStep=now;return; }
      tap(0);break;
    case 21: assert(p->belt[p->slot]==STEPS);tap(1);break;
    case 22: tap(4);break;
    case 23: assert(page==MAP);tap(8);break;
    case 24: assert(chartZoom);tap(14);break;
    case 25: assert(cur==1);tap(1);break;
    case 26:
      if(!face_point(add(s.crit[10].pos,v(0,1,0)))) return;
      tap(6);break;
    case 27: tap(9);break;
    case 28: assert(page==PLANS);tap(1);break;
    case 29:
      assert(page==PAUSED);
      fire(true);break;
    case 30:
      assert(page==CAMP_TOOLS);fire(false);tap(0);break;
    case 31: assert(page==FIELD_LENS);tap(0);break;
    case 32: assert(coach.stage==TALK_LESSON);tap(6);break;
    case 33: {
      V q=v(64.5f,18,66.5f);
      if(dist(p->pos,q)>.10f) { walk_stick(q);return; }
      walk_stick(p->pos);
      if(!face_point(add(s.crit[10].pos,v(0,1,0)))) return;
      tap(3);break;
    }
    case 34: assert(page==TALK);tap(1);break;
    case 35: tap(6);break;
    case 36: tap(14);break;
    case 37: assert(page==OUTINGS);tap(0);break;
    case 38:
      assert(page==PLAY && !coach.active && coach.stage==LESSON_COUNT && tracked_trip()>=0);
      tap(6);break;
    case 39: tap(11);break;
    case 40: assert(cur==6);tap(0);break;
    case 41: {
      assert(page==TITLE);
      SDL_Event e={.type=SDL_QUIT};assert(SDL_PushEvent(&e)==1);break;
    }
    default:return;
  }
  part++;atStep=now;
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  test_pad_init();SDL_AtomicSet(&progress,3);
  if(getenv("LW_CAPTURE")) {movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie);}
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args) && part==42);
  write_clip(argv[1]);
  assert(openworld(argv[1],1,1,0)==1 && self()->inv[STEPS]==6 && read_print(0)==1);
  closeworld();
  puts("PASS full SDL camp tutorial, both shoulders, both triggers, photo and saved inventory");
}
