// Build, compose, keep and reopen a two-page track on a starter island.
// Use only SDL events and stick axes from the title screen through exit.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 56
#define LW_BEFORE_UNDERWAY true
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
static int stage,boxCell,oldNote;
static D began,last;
static bool filming;
static Song duet;
static void use_left(bool press) {
  test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,press ? 32767 : -32768);
}
static bool look_song(V goal) {
  Player *p=self();
  V to=add(goal,mul(eyes(p),-1));
  float a=remainderf(atan2f(to.x,-to.z)-p->yaw,2*PI);
  float b=atan2f(to.y,hypotf(to.x,to.z))-p->pitch;
  if(fabsf(a)+fabsf(b)<.025f) { turn(0,0);return true; }
  turn(a,b);
  return false;
}
static void duel_frame(double hz) {
  (void)hz;
  D now=millis(),ms=now-last;
  if(!began) began=now;
  Player *p=self();
  int k=idx(65,18,63);
  if(now-began>64000 || (stage && ms>9000)) {
    fprintf(stderr,"song timeout stage %d page %d row %d mode %d pos %.2f %.2f %.2f aim %d\n",
            stage,page,cur,studio.mode,p->pos.x,p->pos.y,p->pos.z,aim(p).k);
    grab(basepath,"timeout");abort();
  }
  if(freeze || ms<(filming ? 300u : 92u)) return;
  switch(stage) {
    case 0: assert(page==TITLE);tap(0);break;
    case 1: assert(page==CREATE && occupied);tap(11);break;
    case 2: assert(cur==3);tap(0);break;
    case 3: {
      assert(page==PLAY && p->inv[BOARD]==16 && !has_songs(&s) && audio && music);
      V q=v(65.5f,18,65.70f);
      if(hypotf(q.x-p->pos.x,q.z-p->pos.z)>.11f) { walk_stick(q);return; }
      walk_stick(p->pos);break;
    }
    case 4: if(!look_song(v(65.5f,17.985f,63.5f)))return;tap(6);break;
    case 5: assert(page==PAUSED);tap(9);break;
    case 6: assert(page==PLANS);fire(true);break;
    case 7: assert(cur==ENTRY);fire(false);tap(12);break;
    case 8: for(int i=0;i<CHIMES-ENTRY-1;i++) tap(12);break;
    case 9:
      if(ms<(filming ? 1250u : 120u)) return;
      assert(cur==CHIMES);grab(basepath,"plan");tap(0);break;
    case 10:
      assert(page==PLAY && pattern==CHIMES && aim(p).prev==k);
      boxCell=k;use_left(true);break;
    case 11:
      if(world[k]!=MUSIC_BOX) return;
      use_left(false);break;
    case 12:
      assert(p->inv[BOARD]==15);
      if(!look_song(v(65.5f,18.56f,63.5f)))return;
      break;
    case 13:
      if(ms<(filming ? 1900u : 190u))return;
      assert(aim(p).k==k && can_compose(p,aim(p)));
      grab(basepath,"box");tap(3);break;
    case 14: assert(page==STUDIO && !studio_changed());tap(3);break;
    case 15: assert(studio.mode==PIANO_TOOLS);tap(12);break;
    case 16: tap(12);break;
    case 17: tap(12);break;
    case 18:
      if(ms<(filming ? 1420u : 100u))return;
      assert(studio.option==SONG_SEED);grab(basepath,"tools");tap(0);break;
    case 19:
      if(ms<(filming ? 2750u : 320u) || SDL_AtomicGet(&boxBeat)<2) return;
      assert(studio.mode==PIANO_GRID && studio.listening && studio.draft.pages==2);
      grab(basepath,"loop");tap(14);break;
    case 20: tap(11);break;
    case 21: tap(0);break;
    case 22: assert(pitch_at(&studio.draft,0,1)==2);tap(4);break;
    case 23: assert(studio.step==17);tap(9);break;
    case 24:
      assert(studio.lane==HAND_DRUM);
      oldNote=pitch_at(&studio.draft,HAND_DRUM,17);tap(0);break;
    case 25:
      assert(oldNote!=2 && pitch_at(&studio.draft,HAND_DRUM,17)==2);
      duet=studio.draft;use_left(true);break;
    case 26:
      if(ms<350)return;
      assert(studio.future==1 && pitch_at(&studio.draft,HAND_DRUM,17)==oldNote);
      use_left(false);break;
    case 27: fire(true);break;
    case 28:
      if(ms<335)return;
      assert(!studio.future && !memcmp(&studio.draft,&duet,sizeof duet));
      fire(false);grab(basepath,"drums");tap(3);break;
    case 29: assert(studio.option==SONG_SEED);for(int i=SONG_SEED;i<SONG_CASE;i++) tap(12);break;
    case 30: assert(studio.option==SONG_CASE);tap(0);break;
    case 31: assert(studio.mode==PIANO_CASE && !studio.listening);tap(3);break;
    case 32: assert(page==NAME_ENTRY && entry.origin==STUDIO);
      tap(12);for(int i=0;i<5;i++) tap(14);
      tap(0);break;
    case 33: tap(11);tap(14);tap(14);tap(14);tap(0);break;
    case 34: assert(!strcmp(entry.name,"PI"));
      tap(12);tap(13);tap(13);tap(13);tap(0);tap(6);break;
    case 35: assert(studio.mode==PIANO_CASE && !strcmp(sleeve()->name,"PIP"));tap(2);break;
    case 36:
      if(ms<(filming ? 1700u : 116u))return;
      assert(studio.listening && !has_songs(&s));grab(basepath,"collection");tap(1);break;
    case 37: assert(studio.mode==PIANO_TOOLS);tap(1);break;
    case 38: assert(studio.mode==PIANO_GRID);fire(true);break;
    case 39: tap(6);break;
    case 40:
      if(ms<470)return;
      duet.revision=1;
      assert(page==PLAY && world[k]==MUSIC_BOX && !p->mine && !memcmp(s.songs,&duet,sizeof duet));
      assert(activeBox<0);
      use_left(true);break;
    case 41:
      if(world[k]!=MUSIC_ON) return;
      assert(!p->mine && p->inv[BOARD]==15);
      use_left(false);fire(false);break;
    case 42:
      if(ms<(filming ? 2200u : 720u) || SDL_AtomicGet(&boxBeat)<2) return;
      if(!look_song(v(65.27f,19.01f,62.5f)))return;
      break;
    case 43:
      if(ms<(filming ? 5300u : 514u))return;
      assert(houseBeat.live && hears_box(s.crit[10].pos,1.08f));
      grab(basepath,"pip");break;
    case 44:
      if(!look_song(v(65.5f,18.56f,63.5f)))return;
      break;
    case 45:
      if(ms<195)return;
      assert(activeBox==k && world[k]==MUSIC_ON && p->inv[BOARD]==15 && p->hp==10);
      grab(basepath,"spinning");tap(3);break;
    case 46:
      assert(page==STUDIO && !studio_changed() && !memcmp(&studio.draft,&duet,sizeof duet));
      tap(0);break;
    case 47: assert(studio_changed());tap(1);break;
    case 48: assert(studio.mode==PIANO_EXIT);grab(basepath,"discard");tap(2);break;
    case 49: {
      assert(page==PLAY && !memcmp(s.songs,&duet,sizeof duet));
      SDL_Event end={.type=SDL_QUIT};assert(SDL_PushEvent(&end)==1);break;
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
  assert(!open_snapshot(basepath,1,1,1701,0,0,true) && savegame());
  closeworld();front();test_pad_init();SDL_AtomicSet(&progress,3);
  filming=getenv("LW_CAPTURE")!=NULL;
  if(filming) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args) && stage==50);
  write_clip(basepath);
  assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && committedHeader.magic==SONG_MAGIC);
  assert(world[boxCell]==MUSIC_ON && !memcmp(s.songs,&duet,sizeof duet) && self()->inv[BOARD]==15);
  RecordBook book;
  assert(read_records(&book) && !strcmp(book.file.item[0].name,"PIP") && !book.file.item[0].tune.revision);
  assert(scorePeak>1100 && fxPeak>500 && audioPeak<32767 && audibleSamples>22050);
  printf("PASS SDL music box, 50 stages, live edit, undo, redo, record, held R2 through save, L2, reopen, PCM peak %d\n",audioPeak);
  closeworld();
}
