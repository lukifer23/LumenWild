// Start with an earned Lodge blueprint and its supplies. From the title
// to the final save only SDL controller events move, build and trade.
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
static bool look_lodge(V goal) {
  Player *p=self();
  V d=add(goal,mul(eyes(p),-1));
  float yaw=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
  float pitch=atan2f(d.y,hypotf(d.x,d.z))-p->pitch;
  if(fabsf(yaw)+fabsf(pitch)<.024f) { turn(0,0);return true; }
  turn(yaw,pitch);return false;
}
static bool reach_lodge(float x,float z) {
  V q=v(x,18,z);
  if(hypotf(q.x-self()->pos.x,q.z-self()->pos.z)>.085f) { walk_stick(q);return false; }
  walk_stick(self()->pos);
  return true;
}
static bool wait_scene(D ms,const char *name) {
  if(ms<(filming ? 1570u : 164u)) return true;
  grab(basepath,name);
  return false;
}
static void duel_frame(double hz) {
  (void)hz;
  D now=millis(),ms=now-last;
  Player *p=self();
  if(!began) began=now;
  int cot=idx(69,18,69),vault=idx(67,18,69);
  if(now-began>88000 || (stage && ms>6400)) {
    fprintf(stderr,"lodge stage %d page %d row %d room %d pattern %d pos %.2f %.2f %.2f aim %d block %d %s\n",
       stage,page,cur,stay.mode,pattern,p->pos.x,p->pos.y,p->pos.z,aim(p).k,
       aim(p).k<0 ? -1 : world[aim(p).k],p->note);
    grab(basepath,"timeout");abort();
  }
  if(freeze || ms<(filming ? 305u : 90u)) return;
  switch(stage) {
    case 0: assert(page==TITLE);tap(0);break;
    case 1: assert(page==CREATE && occupied);tap(11);break;
    case 2: assert(cur==3);tap(0);break;
    case 3:
      assert(page==PLAY && unlocked(INN) && !lodge_started(&s) && audio);
      if(!look_lodge(v(68.5f,17.982f,68.5f))) return;
      tap(6);break;
    case 4: assert(page==PAUSED);tap(9);break;
    case 5: assert(page==PLANS && cur==SINGLE);fire(true);break;
    case 6: assert(cur==ENTRY);fire(false);break;
    case 7: fire(true);break;
    case 8: assert(cur==GARDEN);fire(false);tap(12);break;
    case 9: tap(12);break;
    case 10: assert(cur==INN);if(wait_scene(ms,"01-plan"))return;tap(0);break;
    case 11: assert(pattern==INN && page==PLAY);use_left(true);break;
    case 12: if(world[cot]!=BED)return;use_left(false);break;
    case 13:
      assert(!p->inv[BED] && !p->inv[CHEST] && !p->inv[LAMP]);
      if(!look_lodge(v(68.5f,19.65f,69.45f)))return;
      if(wait_scene(ms,"02-lodge"))return;
      break;
    case 14: if(!reach_lodge(68.5f,69.37f))return;break;
    case 15: if(!look_lodge(v(69.5f,18.49f,69.5f)))return;break;
    case 16: assert(aim(p).k==cot);use_left(true);break;
    case 17: if(!own_cot(p,cot))return;use_left(false);break;
    case 18: if(wait_scene(ms,"03-cot"))return;tap(3);break;
    case 19: assert(page==GUESTBOOK && stay.mode==ROOM_OFFER);tap(3);break;
    case 20: assert(stay.mode==CHECK_ROOM);if(wait_scene(ms,"04-check"))return;tap(1);break;
    case 21: assert(stay.j==RILL);if(wait_scene(ms,"05-rill"))return;tap(14);break;
    case 22: assert(stay.j==NOLL);if(wait_scene(ms,"06-noll"))return;tap(14);break;
    case 23: assert(stay.j==BRIO);if(wait_scene(ms,"07-brio"))return;tap(14);break;
    case 24: assert(stay.j==CRESS);if(wait_scene(ms,"08-cress"))return;tap(0);break;
    case 25:
      assert(stay.mode==ROOM_VISIT && desk_owner(vault)==CRESS);
      if(wait_scene(ms,"09-mud"))return;
      tap(0);break;
    case 26:
      assert(stay.mode==ROOM_PAID && p->inv[DIRT]==4 && p->inv[BEAN]==4);
      if(wait_scene(ms,"10-seeds"))return;
      tap(0);break;
    case 27:
      assert(stay.count==1 && !wish_check(p,CRESS).done);
      tap(3);break;
    case 28: if(wait_scene(ms,"11-plant"))return;tap(1);break;
    case 29: if(!look_lodge(v(67.5f,19.55f,69.51f)))return;break;
    case 30:
      assert(guest_in_view(p,aim(p))==CRESS);
      if(wait_scene(ms,"12-visitor"))return;
      fire(true);break;
    case 31: if(ms<335)return;assert(!p->mine && !p->cool && world[vault]==CHEST);fire(false);break;
    case 32: assert(guest_in_view(p,aim(p))==CRESS);use_left(true);break;
    case 33: assert(page==PLAY && strstr(p->note,"Y TALK"));use_left(false);break;
    case 34: if(!look_lodge(v(67.64f,18.34f,69.5f)))return;break;
    case 35: assert(aim(p).k==vault);use_left(true);break;
    case 36: if(page!=VAULT)return;use_left(false);break;
    case 37: assert(page==VAULT);grab(basepath,"13-storage");tap(1);break;
    case 38: assert(page==PLAY);if(!reach_lodge(68.5f,65.43f))return;break;
    case 39: if(!reach_lodge(64.5f,65.46f))return;break;
    case 40: if(!look_lodge(v(64.5f,17.975f,68.5f)))return;tap(6);break;
    case 41: assert(page==PAUSED);tap(9);break;
    case 42: assert(cur==INN);fire(true);break;
    case 43: assert(cur==TRAIL_POST);fire(false);break;
    case 44: fire(true);break;
    case 45: assert(cur==NURSERY);fire(false);break;
    case 46: if(wait_scene(ms,"14-nursery"))return;tap(0);break;
    case 47: assert(page==PLAY && pattern==NURSERY);use_left(true);break;
    case 48: if(!wish_check(p,CRESS).done)return;use_left(false);break;
    case 49:
      assert(!p->inv[DIRT] && !p->inv[BEAN] && !p->inv[BLOCK]);
      if(!look_lodge(v(64.5f,19.f,69.5f)))return;
      if(wait_scene(ms,"15-garden"))return;
      tap(4);break;
    case 50: assert(page==MAP && selectedPlace==CAMP);tap(14);break;
    case 51: assert(cur==1);tap(14);break;
    case 52: assert(cur==2);tap(3);break;
    case 53: assert(page==GUESTBOOK && stay.mode==ROOM_DIRECTORY && stay.j==CRESS);tap(3);break;
    case 54: assert(stay.tasks);if(wait_scene(ms,"15-register"))return;tap(0);break;
    case 55: assert(page==MAP && cur==0);break;
    case 56:
      assert(selectedPlace==GUEST_ROUTE+CRESS);
      if(wait_scene(ms,"16-map"))return;
      tap(2);break;
    case 57: assert(tracking==TRACK_PLACE+GUEST_ROUTE+CRESS);if(page==MAP)tap(1);break;
    case 58: assert(page==PLAY);if(!reach_lodge(68.5f,65.43f))return;break;
    case 59: if(!reach_lodge(68.5f,69.37f))return;break;
    case 60: if(!look_lodge(v(67.5f,19.5f,69.5f)))return;tap(3);break;
    case 61: assert(page==GUESTBOOK && stay.count==1);if(wait_scene(ms,"17-progress"))return;tap(0);break;
    case 62: assert(stay.mode==ROOM_PAID && p->inv[BRICK]==5);tap(0);break;
    case 63: assert(stay.count==2);if(wait_scene(ms,"18-supper"))return;tap(0);break;
    case 64: assert(stay.mode==ROOM_PAID && unlocked(HERB_RANGE));if(wait_scene(ms,"19-prize"))return;tap(10);break;
    case 65: assert(page==PLANS && cur==HERB_RANGE);if(wait_scene(ms,"20-gift"))return;tap(1);break;
    case 66: if(page==PAUSED)tap(1);break;
    case 67: {
      assert(page==PLAY && own_cot(p,cot) && !p->inv[FOOD] && !p->inv[FRUIT] && p->inv[BEAN]==6);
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
  assert(!open_snapshot(basepath,1,1,1701,0,0,true));
  s.trust[0]=3;
  Player *p=self();
  p->pos=v(68.5f,18.02f,65.5f);
  p->yaw=PI;p->pitch=-.05f;p->ground=1;
  Blueprint b=blueprint(INN);
  for(int j=1;j<ITEMS;j++) p->inv[j]=b.cost[j];
  p->inv[DIRT]=7;p->inv[BLOCK]=4;p->inv[FOOD]=p->inv[FRUIT]=1;
  assert(!blocked(p->pos) && !actor_collision(p->pos,person,p,NULL) && savegame());
  closeworld();front();test_pad_init();SDL_AtomicSet(&progress,3);
  filming=getenv("LW_CAPTURE")!=NULL;
  if(filming) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args) && stage==68);
  write_clip(basepath);
  assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && committedHeader.magic==LODGE_MAGIC);
  assert(s.guests[CRESS].orders==3 && unlocked(HERB_RANGE) && desk_owner(idx(67,18,69))==CRESS);
  int planted=0;
  for(int x=63;x<=65;x++) for(int z=68;z<=70;z++) {
    int a=at(x,19,z);
    if(a==SPROUT || a==BLOOM || a==FRUIT) {
      assert(watered(idx(x,19,z)) && at(x,18,z)==DIRT);
      planted++;
    }
  }
  assert(planted==4);
  assert(own_cot(self(),idx(69,18,69)) && self()->inv[BRICK]==5 && self()->inv[BEAN]==6);
  assert(fxPeak>500 && audioPeak<32767 && audibleSamples>22050);
  printf("PASS SDL Lodge, 68 stages, plan, cot, four guests, talk, vault, plant, Atlas, meals, gifts, reopen, PCM peak %d\n",audioPeak);
  closeworld();
}
