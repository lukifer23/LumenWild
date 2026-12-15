// From a new island, make a personal belt using just a gamepad and
// use a plank from it. The settings tests need their own disposable files.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 65
#define main lumenwild_entry
#include "main.c"
#undef main
#include "testpad.h"
#include "beltcases.h"
static int stage,target;
static D began,last;
static bool makeFilm;
static int before[ITEMS];
static void pad_shot(const char *label) { grab(basepath,label); }
static void trigger(int which,bool press) {
  test_axis(which ? SDL_CONTROLLER_AXIS_TRIGGERRIGHT : SDL_CONTROLLER_AXIS_TRIGGERLEFT,
            press ? 32767 : -32768);
}
static void duel_frame(double hz) {
  (void)hz;
  D now=millis();
  if(!began) began=now;
  if(now-began>48000 || (!makeFilm && now-last>2800 && stage)) {
    fprintf(stderr,"position %.2f %.2f %.2f yaw %.2f pitch %.2f at %u ms R2 %.2f freeze %d\n",
             self()->pos.x,self()->pos.y,self()->pos.z,self()->yaw,self()->pitch,now-began,axis(5),freeze);
    pad_shot("checkpoint");
    fprintf(stderr,"belt timeout stage %d page %d row %d mode %d %s\n",
            stage,page,rack.selected,rack.page,notice);
    abort();
  }
  D ms=now-last;
  // Keep R2 down after equipping. Movement must work while mining stays quiet.
  if(freeze || ms<(makeFilm ? 410u : 148u))return;
  Player *p=self();
  switch(stage) {
    case 0: assert(page==TITLE);tap(0);break;
    case 1: assert(page==CREATE && occupied);tap(11);break;
    case 2: assert(cur==3);tap(0);break;
    case 3:
      assert(page==PLAY && p->inv[BOARD]==16);
      memcpy(before,p->inv,sizeof before);tap(2);break;
    case 4: assert(page==BAG);pad_shot("pack");trigger(1,true);break;
    case 5: assert(page==BELTS && rack.selected==0);trigger(1,false);tap(12);break;
    case 6:
      if(ms<(makeFilm ? 1750u : 221u))return;
      assert(rack.selected==1 && rack.page==BELT_SHELF);
      pad_shot("preset");tap(3);break;
    case 7: assert(rack.page==BELT_EDIT && !rack.cell && pinList[rack.material]==LAMP);tap(10);break;
    case 8: assert(rack.cell==1 && pinList[rack.material]==STEPS);tap(14);break;
    case 9: tap(14);break;
    case 10: assert(pinList[rack.material]==CHEST);tap(0);break;
    case 11: assert(rack.cell==2 && rack.draft.items[1]==CHEST);tap(4);break;
    case 12:
      if(ms<(makeFilm ? 1280u : 186u))return;
      assert(rack.draft.first==2);
      pad_shot("edit");tap(2);break;
    case 13: assert(page==NAME_ENTRY && !strcmp(entry.name,"CAVES"));tap(2);break;
    case 14: assert(!strcmp(entry.name,"CAVE"));tap(3);break;
    case 15: tap(0);break;
    case 16: assert(!strcmp(entry.name,"CAVE A"));pad_shot("name");tap(6);break;
    case 17: assert(page==BELTS && rack.page==BELT_EDIT);tap(6);break;
    case 18:
      assert(rack.selected==READY_BELTS && rack.page==BELT_SHELF && rack.cell==2);
      assert(!strcmp(belt_choice()->name,"CAVE A"));pad_shot("saved");tap(2);break;
    case 19: tap(6);break;
    case 20: assert(rack.page==BELT_REPLACE);pad_shot("replace");tap(1);break;
    case 21: assert(rack.page==BELT_EDIT);tap(1);break;
    case 22: assert(rack.page==BELT_SHELF);tap(8);break;
    case 23: assert(rack.page==BELT_REMOVE);tap(1);break;
    case 24: assert(rack.page==BELT_SHELF && rack.cell==2);trigger(1,true);break;
    case 25: assert(rack.cell==2);tap(0);break;
    case 26:
      if(ms<650)return;
      assert(page==PLAY && p->belt[1]==CHEST && p->belt[2]==BOARD && p->slot==2);
      assert(axis(5)>.95f && !freeze && !p->mine && !p->cool && !memcmp(p->inv,before,sizeof before));
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,-24200);break;
    case 27:
      assert(!p->mine && !p->cool && !memcmp(p->inv,before,sizeof before));
      trigger(1,false);
      // The southwest arch post ends at x=63. Stand flush against
      // its face, then look into the open cell beside the hearth.
      if(p->pos.x>63.281f)return;
      assert(fabsf(p->pos.x-63.28f)<.001f && !blocked(p->pos));
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,0);test_axis(SDL_CONTROLLER_AXIS_RIGHTY,23900);break;
    case 28:
      if(p->pitch>-.67f)return;
      test_axis(SDL_CONTROLLER_AXIS_RIGHTY,0);break;
    case 29:
      if(ms<600)return;
      target=aim(p).prev;
      assert(valid_cell(target) && world[target]==AIR && aim(p).side==1);
      trigger(0,true);break;
    case 30:
      if(ms<400)return;
      assert(world[target]==BOARD && p->inv[BOARD]==15);
      trigger(0,false);pad_shot("placed");break;
    case 31: tap(2);break;
    case 32: assert(page==BAG);trigger(1,true);break;
    case 33: assert(page==BELTS && rack.selected==READY_BELTS);trigger(1,false);tap(2);break;
    case 34: assert(rack.page==BELT_EDIT);tap(3);break;
    case 35: assert(rack.dest==1);tap(6);break;
    case 36: assert(rack.page==BELT_SHELF && rack.selected==READY_BELTS+1);tap(8);break;
    case 37: assert(rack.page==BELT_REMOVE);tap(6);break;
    case 38:
      assert(rack.page==BELT_SHELF && !belt_choice()->items[0] && p->slot==2);
      tap(1);break;
    case 39: assert(page==BAG);tap(1);break;
    case 40: {
      assert(page==PLAY);
      SDL_Event e={.type=SDL_QUIT};assert(SDL_PushEvent(&e)==1);break;
    }
    default:return;
  }
  last=now;stage++;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures();front();
  belt_over_wire();belt_files();
  assert(!open_snapshot(basepath,1,1,1701,-1,0,true) && savegame());
  closeworld();front();test_pad_init();SDL_AtomicSet(&progress,3);
  if(getenv("LW_CAPTURE")) {
    makeFilm=true;
    movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie);
  }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args) && stage==41);
  write_clip(basepath);
  assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && valid(&s));
  assert(world[target]==BOARD && self()->slot==2 && self()->belt[1]==CHEST && self()->inv[BOARD]==15);
  closeworld();
  assert(!open_snapshot(basepath,2,1,1750,-1,0,true));
  openpage(BAG);freeze=0;key(SDL_SCANCODE_T);
  assert(page==BELTS && rack.library.file.revision==3 && rack.library.file.belt[1].items[0]==0);
  key(SDL_SCANCODE_RIGHTBRACKET);
  assert(!strcmp(belt_choice()->name,"CAVE A"));
  memcpy(before,self()->inv,sizeof before);key(SDL_SCANCODE_RETURN);
  assert(page==PLAY && self()->slot==2 && self()->belt[1]==CHEST && !memcmp(before,self()->inv,sizeof before));
  closeworld();
  puts("PASS SDL Pack to Belts, D-pad, name, save, replace and erase guards, held trigger, plank from the saved belt, two islands, keyboard and unchanged stock");
}
