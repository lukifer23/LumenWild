// Start from a normal camp, walk over with a berry, then run the whole
// encounter through SDL. The test never moves or creates a wild animal.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 32
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
static int stage,frames,late,walking,digs;
static D start,when,initial;
static Uint64 last;
static void face_friend(void) {
  Player *p=self();
  V d=add(add(s.crit[1].pos,v(0,.64f,0)),mul(eyes(p),-1));
  float yaw=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
  float pitch=atan2f(d.y,hypotf(d.x,d.z))-p->pitch;
  if (fabsf(yaw)+fabsf(pitch)<.012f) turn(0,0);
  else turn(yaw,pitch);
}
static void duel_frame(double hz) {
  D now=millis();
  if (!start) start=now;
  Player *p=self();
  Bond *b=s.herd+1;
  Mob *m=s.crit+1;
  if(now-start>46000) {
    fprintf(stderr,"Timeout %d page%d p%.2f %.2f %.2f m%.2f %.2f %.2f order%d aim%d %s\n",
        stage,page,p->pos.x,p->pos.y,p->pos.z,m->pos.x,m->pos.y,m->pos.z,b->order,paw_focus(p),p->note);
    abort();
  }
  if (page==PLAY) {
    Uint64 tick=SDL_GetPerformanceCounter();
    if (last) { frames++; late+=(tick-last)*hz/SDL_GetPerformanceFrequency()>1.5; }
    last=tick;
    walking+=b->stride>0;
    digs+=b->order==POINTING;
  } else last=0;
  if (stage==28 && page==COMPANIONS) test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,-32768);
  if (freeze) return;
  assert(pad && SDL_GameControllerGetJoystick(pad)==stick);
  D elapsed=now-when;
  if (stage>=21 && stage<=25 && page==PLAY) face_friend();
  if (elapsed<154 && stage!=23) return;
  switch(stage) {
    case 0: assert(page==TITLE); tap(0); break;
    case 1: assert(page==CREATE && occupied); tap(11); break;
    case 2: tap(0); break;
    case 3: if(elapsed<780)return;
      assert(page==PLAY && p->inv[BUSH]==4 && paw_focus(p)==1);
      tap(3); break;
    case 4: if(elapsed<957)return;
      assert(page==COMPANIONS && pasture.op[cur]==BEFRIEND); tap(0); break;
    case 5: if(elapsed<385)return;
      assert(b->keeper==1 && b->order==LEADING && animalFx[1].happy);
      assert(p->inv[BUSH]==3 && p->inv[WOOL]==1);
      fire(true);break;
    case 6: if(elapsed<520)return;
      assert(paw_focus(p)==1 && !p->cool && !p->mine && m->hp==3);
      fire(false);break;
    case 7: if(elapsed<410)return;tap(3);break;
    case 8: if(elapsed<685)return;
      assert(page==COMPANIONS && pasture.op[cur]==SEEK_CACHE);tap(2);break;
    case 9: if(elapsed<355)return;
      assert(page==NAME_ENTRY && entry.origin==COMPANIONS);
      if (*entry.name) { tap(2); when=now; return; }
      tap(14); break;
    case 10: tap(0);break;
    case 11: tap(14);break;
    case 12: tap(14);break;
    case 13: tap(14);break;
    case 14: tap(0);break;
    case 15: tap(0);break;
    case 16: if(elapsed<424)return;
      assert(!strcmp(entry.name,"BEE")); tap(6);break;
    case 17: assert(page==COMPANIONS && !strcmp(b->name,"BEE"));tap(12);break;
    case 18: tap(12);break;
    case 19: if(elapsed<420)return;assert(pasture.op[cur]==CHANGE_COLLAR);tap(14);break;
    case 20: if(elapsed<651)return;assert(pasture.collar==2);tap(0);break;
    case 21: if(elapsed<810)return;assert(page==PLAY && b->collar==2);tap(3);break;
    case 22: if(elapsed<650)return;assert(pasture.op[cur]==SEEK_CACHE);tap(0);break;
    case 23:
      if (b->order==SEARCHING || b->order==POINTING) {
        if (elapsed>420 && dist(m->pos,p->pos)>2.21f) walk_stick(m->pos);
        else walk_stick(p->pos);
      }
      if (elapsed<620 || b->order!=POINTING || paw_focus(p)!=1 || dist(m->pos,p->pos)>2.32f) return;
      break;
    case 24: if(elapsed<740)return;
      assert(!p->inv[COPPER] && b->scent && paw_focus(p)==1);
      test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,32767);break;
    case 25: if(elapsed<574)return;
      assert(b->order==LEADING && b->finds==1 && p->inv[COPPER]==2);
      test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,-32768);turn(0,0);break;
    case 26: if(elapsed<700)return;tap(4);break;
    case 27:
      assert(page==MAP);
      if(elapsed<782)return;
      test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,32767);break;
    case 28: if(elapsed<1040)return;
      assert(page==COMPANIONS && pasture.remote && pasture.id==1);tap(2);break;
    case 29: if(elapsed<926)return;
      assert(page==PLAY && tracking==TRACK_PLACE+HERD_ROUTE+1 && digest(world,SZ)==initial);
      { SDL_Event quit={.type=SDL_QUIT};assert(SDL_PushEvent(&quit)==1); }
      break;
    default: return;
  }
  stage++;
  when=now;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<512 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  assert(!openworld(argv[1],1,1,1701));
  walk_to(63.5f,65.5f);walk_to(63.5f,59.1f);
  act_tick((Cmd){.slot=5});
  for(int n=0;n<135;n++) act_tick((Cmd){.slot=-1});
  look_at(add(s.crit[1].pos,v(0,.65f,0)));
  assert(paw_focus(self())==1 && valid(&s) && savegame());
  initial=digest(world,SZ);
  closeworld();
  test_pad_init();
  SDL_AtomicSet(&progress,3);
  if (getenv("LW_CAPTURE")) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));
  write_clip(argv[1]);
  printf("Pasture %d intervals, %d over 1.5 frames, %d walking, %d at the find\n",frames,late,walking,digs);
  assert(stage==30 && scorePeak>1000 && fxPeak>1100 && frames>20 && walking>3 && digs>3);
  assert(openworld(argv[1],1,0,1)==1 && !movedOnLoad && valid(&s));
  Bond b=s.herd[1];
  assert(b.order==LEADING && b.finds==1 && b.collar==2 && !strcmp(b.name,"BEE"));
  assert(s.crit[1].hp==3 && self()->inv[BUSH]==3 && self()->inv[WOOL]==1 && self()->inv[COPPER]==2);
  assert(digest(world,SZ)==initial);
  closeworld();
  puts("PASS SDL bond with a wild grazer, protected R2, keyboard, collar, walk, search, held L2, Atlas, game audio and reload");
}
