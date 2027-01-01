// Start with an untouched Haven. Every selection and world action after
// startup comes from SDL events, including the individual name glyphs.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 104
#define LW_BEFORE_UNDERWAY true
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
static int stage;
static D began,last,holding,typed;
static bool filming;

static void left_trigger(bool held) {
  test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,held ? 32767 : -32768);
}
static bool sight_post(V target) {
  Player *p=self();
  V d=add(target,mul(eyes(p),-1));
  float x=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI),y=atan2f(d.y,hypotf(d.x,d.z))-p->pitch;
  if(fabsf(x)+fabsf(y)<.02f) { turn(0,0);return true; }
  turn(x,y);return false;
}
static bool travel_to(float x,float z) {
  Player *p=self();
  if(hypotf(p->pos.x-x,p->pos.z-z)>.12f) { walk_stick(v(x,p->pos.y,z));return false; }
  walk_stick(p->pos);return true;
}
static bool see_sign(const char *name) {
  if(!holding) holding=millis();
  if(millis()-holding<(filming ? 1250u : 135u)) return false;
  grab(basepath,name);holding=0;return true;
}
static bool spell(const char *title,D now) {
  if(now-typed<(filming ? 159u : 75u)) return false;
  typed=now;
  int n=strlen(entry.name);
  assert(!strncmp(entry.name,title,n));
  if(!title[n]) return true;
  if(title[n]==' ') tap(3);
  else {
    int to=strchr(nameKeys,title[n])-nameKeys;
    int dx=(to%10-entry.letter%10+10)%10,dy=(to/10-entry.letter/10+4)%4;
    if(dy) tap(dy<=2 ? 12 : 11);
    else if(dx) tap(dx<=5 ? 14 : 13);
    else tap(0);
  }
  return false;
}
static void duel_frame(double hz) {
  (void)hz;
  Player *p=self();
  D now=millis(),ms=now-last;
  if(!began) began=now;
  if(now-began>101000 || (stage && ms>15200)) {
    Hit hit=aim(p);
    fprintf(stderr,"post stage %d page %d row %d posts %d aim %d pos %.2f %.2f %.2f site %u name %s %s %s\n",
       stage,page,cur,post_total(),hit.k,p->pos.x,p->pos.y,p->pos.z,letter_target(p,hit),entry.name,p->note,notice);
    grab(basepath,"timeout");abort();
  }
  if(freeze || ms<(filming ? 190u : 94u)) return;
  switch(stage) {
    case 0:assert(page==TITLE);fire(false);tap(0);break;
    case 1:assert(page==CREATE && occupied);tap(11);break;
    case 2:assert(cur==3);tap(0);break;
    case 3:assert(page==PLAY && !post_total() && p->inv[BOARD]==16 && p->inv[LAMP]==3);tap(6);break;
    case 4:assert(page==PAUSED);if(!see_sign("00-pause"))return;left_trigger(true);break;
    case 5:assert(page==POST_DESK && signDesk.mode==POST_LIST);left_trigger(false);break;
    case 6:if(!see_sign("01-start"))return;tap(0);break;
    case 7:assert(page==PLANS && cur==TRAIL_POST);if(!see_sign("02-plan")) return;tap(0);break;
    case 8:assert(page==PLAY && pattern==TRAIL_POST);if(!sight_post(v(64.5f,17.99f,69.5f))) return;break;
    case 9:if(!see_sign("03-aim"))return;left_trigger(true);break;
    case 10:if(ms<350)return;assert(p->inv[BOARD]==14 && p->inv[LAMP]==2);left_trigger(false);break;
    case 11:if(!sight_post(v(64.5f,19.2f,69.5f)))return;break;
    case 12:assert(letter_target(p,aim(p))==paw_tile(64,18,69));if(!see_sign("04-bare"))return;tap(3);break;
    case 13:assert(page==POST_DESK && signDesk.mode==POST_EDIT);tap(13);break;
    case 14:assert(signDesk.letter.draft.sign==11);tap(2);break;
    case 15:assert(page==NAME_ENTRY);if(!spell("MOON CAMP",now))return;break;
    case 16:if(!see_sign("05-name"))return;tap(6);break;
    case 17:assert(page==POST_DESK && !post_total());tap(12);break;
    case 18:tap(12);break;
    case 19:assert(cur==2);tap(13);break;
    case 20:tap(13);break;
    case 21:tap(13);break;
    case 22:tap(13);break;
    case 23:tap(12);break;
    case 24:assert(cur==3);tap(14);break;
    case 25:if(!see_sign("06-edit"))return;tap(0);break;
    case 26:assert(page==PLAY && post_total()==1 && !strcmp(s.posts->name,"MOON CAMP"));
      assert(stitched->base==s.posts->base && stitched->revision==1);
      if(!see_sign("07-post"))return;
      fire(true);break;
    case 27:if(ms<740)return;fire(false);break;
    case 28:assert(p->inv[BOARD]==14 && p->inv[LAMP]==2 && post_guard(idx(64,19,69)));
      if(!see_sign("08-guard"))return;
      break;
    case 29:
      if(!travel_to(64.5f,68.32f)) return;
      if(!sight_post(v(61.5f,17.99f,68.5f)))return;
      break;
    case 30:{
      Hit h=aim(p);
      if(pattern!=TRAIL_POST || h.prev!=idx(61,18,68)) {
        fprintf(stderr,"shape=%d aim=%d,%d,%d prev=%d %s feet %.2f %.2f %.2f\n",pattern,h.k%W,h.k/(W*W),h.k/W%W,h.prev,h.k>=0 ? names[world[h.k]] : "miss",p->pos.x,p->pos.y,p->pos.z);
        grab(basepath,"second");abort();
      }
      left_trigger(true);break;
    }
    case 31:assert(p->inv[BOARD]==12 && p->inv[LAMP]==1);left_trigger(false);break;
    case 32:if(!sight_post(v(61.5f,19.2f,68.5f)))return;break;
    case 33:tap(3);break;
    case 34:assert(page==POST_DESK && !signDesk.existing);tap(14);break;
    case 35:tap(12);break;
    case 36:tap(12);break;
    case 37:if(signDesk.letter.draft.color!=5) { tap(14);last=now;return; } break;
    case 38:if(!see_sign("09-cedar"))return;tap(0);break;
    case 39:assert(page==PLAY && !strcmp(s.posts[1].name,"WOODLAND"));
      assert(stitched[1].base==s.posts[1].base && stitched[1].revision==1);
      if(!see_sign("10-green"))return;
      tap(6);break;
    case 40:assert(page==PAUSED);left_trigger(true);break;
    case 41:assert(page==POST_DESK && signDesk.mode==POST_LIST && !cur);left_trigger(false);break;
    case 42:tap(12);break;
    case 43:
      assert(cur==1);
      if(!signDesk.zoom) {
        if(!see_sign("11-list"))return;
        tap(8);last=now;return;
      }
      if(!see_sign("11-zoom"))return;
      tap(11);break;
    case 44:assert(cur==0);tap(2);break;
    case 45:assert(page==MAP && selectedPlace==POST_ROUTE);if(!see_sign("12-atlas"))return;tap(3);break;
    case 46:assert(page==POST_DESK && !cur);tap(0);break;
    case 47:assert(page==PLAY && tracking==TRACK_PLACE+POST_ROUTE);if(!travel_to(65.6f,63.35f))return;break;
    case 48:if(!sight_post(v(64.5f,19.4f,69.5f)))return;break;
    case 49:if(!see_sign("13-route"))return;break;
    case 50:if(!travel_to(64.5f,66.3f))return;break;
    case 51:if(!sight_post(v(64.5f,19.2f,69.5f)))return;break;
    case 52:if(!see_sign("14-found"))return;tap(3);break;
    case 53:assert(page==POST_DESK && signDesk.existing);tap(8);break;
    case 54:assert(signDesk.mode==POST_ERASE);if(!see_sign("15-keep"))return;tap(1);break;
    case 55:tap(1);break;
    case 56:assert(page==PLAY);tap(6);break;
    case 57:tap(11);break;
    case 58:assert(cur==6);tap(0);break;
    case 59:assert(page==TITLE);tap(6);break;
    case 60:assert(page==CREATE && occupied);tap(0);break;
    case 61:{
      assert(page==PLAY && post_total()==2 && tracking==TRACK_PLACE+POST_ROUTE);
      assert(!stitched[0].base && !stitched[1].base);
      if(!see_sign("16-back"))return;
      SDL_Event e={.type=SDL_QUIT};assert(SDL_PushEvent(&e)==1);break;
    }
    default:return;
  }
  stage++;last=now;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<520 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures();front();
  assert(!open_snapshot(basepath,1,1,1701,0,0,true));
  assert(savegame());
  closeworld();front();test_pad_init();SDL_AtomicSet(&progress,3);
  filming=getenv("LW_CAPTURE")!=NULL;
  if(filming) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args) && stage==62);
  write_clip(basepath);
  assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && committedHeader.magic==POST_MAGIC);
  assert(self()->inv[BOARD]==12 && self()->inv[LAMP]==1 && self()->hp==10 && post_total()==2);
  assert(!strcmp(s.posts[0].name,"MOON CAMP") && !strcmp(s.posts[1].name,"WOODLAND"));
  assert(post_guard(idx(64,19,69)) && post_guard(idx(61,20,68)));
  assert(fxPeak>500 && audioPeak<32767 && audibleSamples>22050);
  printf("PASS SDL 62 stages, fresh Haven, held L2, two posts, spelling, protected R2, Atlas, track, walk home, save and reopen, PCM peak %d\n",audioPeak);
  closeworld();
}
