// An untouched Haven. Only SDL gamepad events after the first save.
// Follow the family from camp, including both surface and deep water,
// and reopen the world wearing the earned outfit.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 112
#define LW_BEFORE_UNDERWAY true
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
enum { SWIM_SPAN, BOOK_SPAN, MENU_SPAN, CHANGE_SPAN, SPAN_COUNT };
typedef struct { int count,late; double sum,peak; } Timing;
static Timing timing[SPAN_COUNT];
static int previousPage=-1;
static void timing_report(void) {
  const char *const section[]={"world","logs","menus","transitions"};
  for(int i=0;i<SPAN_COUNT;i++) {
    Timing t=timing[i];
    if(t.count) printf("Cove %s %d intervals, mean %.3f ms, peak %.3f ms, %d over 1.5 scans\n",
                       section[i],t.count,t.sum/t.count,t.peak,t.late);
  }
}
static int stage,rescue=1;
static D began,last,held;
static Uint64 previous;
static bool filming,boosted;
static V child,nest;
static bool align_shell(float yaw,float pitch) {
  Player *p=self();
  float dx=remainderf(yaw-p->yaw,2*PI),dy=pitch-p->pitch;
  if(fabsf(dx)+fabsf(dy)<.034f) { turn(0,0);return true; }
  turn(dx,dy);return false;
}
static bool see_target(V target) {
  V d=add(target,mul(eyes(self()),-1));
  return align_shell(atan2f(d.x,-d.z),atan2f(d.y,hypotf(d.x,d.z)));
}
static bool approach(float x,float z) {
  Player *p=self();
  float d=hypotf(p->pos.x-x,p->pos.z-z);
  if(d>.13f) {
    walk_stick(v(x,p->pos.y,z));
    return false;
  }
  walk_stick(p->pos);
  return true;
}
static bool hover(float y) {
  float delta=self()->pos.y-y;
  if(delta<-.09f) tap(0);
  if(delta>.12f) tap(1);
  return fabsf(delta)<.34f;
}
static bool swim_to(float x,float y,float z) {
  bool h=hover(y);
  return approach(x,z) && h;
}
static bool show(const char *name) {
  if(!held) held=millis();
  if(millis()-held<(filming ? 1170u : 105u)) return false;
  grab(basepath,name);
  held=0;return true;
}
static bool moment(const char *what) {
  char name[32];
  snprintf(name,sizeof name,"%d-%s",rescue,what);
  return show(name);
}
static void duel_frame(double hz) {
  D now=millis(),ms=now-last;
  Player *p=self();
  if(!began) began=now;
  Uint64 stamp=SDL_GetPerformanceCounter();
  if(previous) {
    double ms=(stamp-previous)*1000./SDL_GetPerformanceFrequency();
    int i=previousPage!=page ? CHANGE_SPAN : page==PLAY ? SWIM_SPAN :
          page==COVE_LOG || page==TIDE_LOG ? BOOK_SPAN : MENU_SPAN;
    Timing *row=timing+i;
    row->count++;
    row->sum+=ms;
    if(ms>row->peak) row->peak=ms;
    if(ms*hz>1500) row->late++;
  }
  previousPage=page;
  previous=stamp;
  if(now-began>110000 || (stage && ms>9500)) {
    V q={0};int j=rescue;
    if(j<=3) turtle_at(0,j,1,&q);
    fprintf(stderr,"reef stage %d child %d page %d row %d pos %.2f %.2f %.2f aim %.2f %.2f focus %d child %.2f %.2f %.2f phase %d wait %d %s\n",
       stage,j,page,cur,p->pos.x,p->pos.y,p->pos.z,p->yaw,p->pitch,turtle_focus(p),q.x,q.y,q.z,s.reef.lead->phase,s.reef.lead->wait,p->note);
    grab(basepath,"timeout");abort();
  }
  if(freeze || ms<(filming ? 156u : 88u)) return;
  switch(stage) {
    case 0: assert(page==TITLE);fire(false);tap(0);break;
    case 1: assert(page==CREATE && occupied);tap(11);break;
    case 2: assert(cur==3);tap(0);break;
    case 3: assert(page==PLAY && !s.reef.visited);tap(6);break;
    case 4: assert(page==PAUSED);tap(4);break;
    case 5: assert(page==TIDE_LOG);if(!show("0-tides"))return;tap(8);break;
    case 6: assert(page==COVE_LOG && cur==1);if(!show("0-pippa"))return;tap(2);break;
    case 7: assert(covelog.map);if(!show("0-route"))return;tap(0);break;
    case 8: assert(page==PLAY && tracking==to_shell(0,1));if(!align_shell(PI,-.16f)) return;break;
    case 9: if(!approach(64.5f,73.5f))return;break;
    case 10: if(!approach(64.5f,83.47f))return;break;
    case 11: assert(turtle_at(0,0,1,&nest));nest.y+=.39f;
      if(!see_target(nest) || !show("0-nori"))return;
      assert(turtle_focus(p)==0);tap(3);break;
    case 12: assert(page==COVE_LOG);tap(1);break;
    case 13: if(!align_shell(PI,-.21f))return;break;
    case 14: if(!approach(64.5f,86.7f)) return;break;
    case 15: {
      assert(tracking==to_shell(0,rescue) && turtle_at(0,rescue,1,&child));
      if(!see_target(child)) return;
      break;
    }
    case 16: {
      V mark=(V[]){{57.63f,16.05f,85.35f},{72.36f,15.23f,90.5f},{68.66f,15.62f,95.92f}}[rescue-1];
      bool here=swim_to(mark.x,mark.y,mark.z);
      if(!see_target(child) || !here)return;
      break;
    }
    case 17: {
      hover((float[]){16.05f,14.27f,13.59f}[rescue-1]);
      if(!see_target(child) || get(eyes(p))!=SEA || turtle_focus(p)!=rescue)return;
      if(!moment("a-found"))return;
      tap(3);break;
    }
    case 18:
      assert(s.reef.lead->child==rescue);
      hover((float[]){16.05f,14.27f,13.59f}[rescue-1]);
      if(!see_target(swimming_at(s.reef.lead,1)) || !moment("b-follow"))return;
      break;
    case 19:
      if(!see_target(nest))return;
      break;
    case 20: {
      bool there=swim_to(65.33f,16.27f,87.1f);
      see_target(nest);
      if(!there)return;
      break;
    }
    case 21: {
      hover(16.02f);
      V q;
      assert(turtle_at(0,rescue,1,&q));see_target(q);
      if(!reunited(0,rescue))return;
      if(!moment("c-home"))return;
      assert(home_count(&s,0)==rescue);
      if(rescue<YOUNG) { rescue++;stage=14; }
      break;
    }
    case 22: assert(outfit_ready(SHELLBACK));tap(2);break;
    case 23: assert(page==BAG);tap(2);break;
    case 24: assert(page==GEAR);tap(3);break;
    case 25: assert(page==STYLE);tap(11);break;
    case 26: assert(style_id(cur)==SHELLBACK);if(!show("4-gear"))return;tap(0);break;
    case 27: assert(s.outfit[me]==SHELLBACK);tap(10);break;
    case 28: tap(10);break;
    case 29: tap(10);break;
    case 30: if(!show("4-shell"))return;tap(1);break;
    case 31: assert(page==GEAR);tap(1);break;
    case 32: assert(page==PLAY);hover(15.27f);if(!align_shell(PI,-.13f))return;break;
    case 33: hover(15.27f);if(!show("4-dive"))return;tap(7);break;
    case 34:
      if(!s.reef.glide[0] || s.reef.glide[0]>BURST_TICKS-3) return;
      boosted=true;grab(basepath,"4-dash");break;
    case 35: if(!align_shell(.17f,.12f))return;break;
    case 36:
      if(!show("4-nest"))return;
      tap(6);break;
    case 37: assert(page==PAUSED);tap(4);break;
    case 38: assert(page==TIDE_LOG);tap(8);break;
    case 39: {
      assert(page==COVE_LOG && p->hp==10 && boosted && s.reef.home==7);
      if(!show("4-ledger"))return;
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
  assert(savegame() && committedHeader.magic!=REEF_MAGIC);
  closeworld();front();test_pad_init();SDL_AtomicSet(&progress,3);
  filming=getenv("LW_CAPTURE")!=NULL;
  if(filming) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args) && stage==40);
  timing_report();write_clip(basepath);
  assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && committedHeader.magic==REEF_MAGIC);
  assert(s.reef.home==7 && s.reef.visited==1 && s.outfit[0]==SHELLBACK && self()->hp==10);
  assert(fxPeak>500 && audioPeak<32767 && audibleSamples>22050);
  printf("PASS SDL Tide Log, cove chart, fresh Haven, three reunited hatchlings, Shellback, SEL+L1 dash, reopen and PCM peak %d, %d of %d late\n",audioPeak,timing[SWIM_SPAN].late,timing[SWIM_SPAN].count);
  closeworld();
}
