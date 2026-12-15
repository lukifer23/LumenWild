// Start with a furnished 60-block home on a Haven island. After launch
// all interaction uses buttons, sticks and triggers through the SDL loop.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 31
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
static int stage,framesWide,lateWide;
static D start,wait,worldBefore,again;
static Uint64 timer;
static int packAtStart[ITEMS];
static Design full;
static Plan built;
static void fixture(const char *dir) {
  assert(!openworld(dir,1,1,1701));
  for(int x=57;x<=73;x++) for(int z=57;z<=72;z++) {
    put(x,17,z,z==66 ? BLOCK : GRASS);
    for(int y=18;y<32;y++) if(x!=64 || z!=64) put(x,y,z,AIR);
  }
  for(int x=0;x<5;x++) for(int z=0;z<4;z++) {
    if (!x || x==4 || !z || z==3) {
      bool corner=(x==0 || x==4) && (!z || z==3);
      put(x+58,18,z+62,!corner && z==3 && x==2 ? DOOR : corner ? LOG : BOARD);
      put(x+58,19,z+62,!corner && z==3 && x==2 ? DOOR_TOP : corner ? LOG : GLASS);
    } else if (x!=2) {
      put(x+58,18,z+62,x==3 ? (z==1 ? CHEST : BED) : (z==1 ? OVEN : SHELF));
      if (x==1) put(x+58,19,z+62,z==1 ? CLOCK_BLOCK : MUSIC_BOX);
    }
    put(x+58,20,z+62,x==2 && z==1 ? GLASS : BRICK);
    if (x==2 || (z==3 && (!x || x==4))) put(x+58,21,z+62,x==2 ? TILES : LAMP);
  }
  assert(!copy_design(v(58,18,62),v(62,21,65),&full) && full.n==60);
  refresh_sky();
  Player *p=self();
  p->pos=v(60.5f,18,70.5f);
  p->yaw=-atan2f(2,5); p->pitch=-atan2f(1.07f,hypotf(2,5));
  p->ground=1;
  assert(!blocked(p->pos) && aim(p).k==idx(58,18,65));
  for(int i=1;i<ITEMS;i++) p->inv[i]=60;
  memcpy(packAtStart,p->inv,sizeof packAtStart);
  s.vault[WOOL]=17;
  worldBefore=digest(world,SZ);
  assert(valid(&s) && savegame());
  closeworld();
}
static void left_trigger(bool on) { test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,on ? 32767 : -32768); }
static bool set_aim(V goal) {
  Player *p=self();
  V to=add(goal,mul(eyes(p),-1));
  float a=remainderf(atan2f(to.x,-to.z)-p->yaw,2*PI);
  float b=atan2f(to.y,hypotf(to.x,to.z))-p->pitch;
  if(fabsf(a)+fabsf(b)<.024f) { turn(0,0); return true; }
  turn(a,b);
  return false;
}
static void duel_frame(double hz) {
  D now=millis();
  Player *p=self();
  if (!start) start=now;
  if(now-start>42000) {
    fprintf(stderr,"Timeout stage %d page %d mode %d (%.2f %.2f %.2f) target %d\n",
        stage,page,draftMode,p->pos.x,p->pos.y,p->pos.z,aim(p).k);
    abort();
  }
  if (freeze && page==VAULT && stage==37) left_trigger(false);
  if (freeze) return;
  assert(pad && stick==SDL_GameControllerGetJoystick(pad));
  if (stage==22 && desk.widen==1) {
    Uint64 t=SDL_GetPerformanceCounter();
    if (timer) {
      framesWide++;
      lateWide+=(t-timer)*hz/SDL_GetPerformanceFrequency()>1.5;
    }
    timer=t;
  }
  if (stage!=16 && stage!=17 && (stage<27 || stage>31) && stage!=34 && stage!=35 && now-wait<192) return;
  switch(stage) {
    case 0: assert(page==TITLE); tap(0); break;
    case 1: assert(page==CREATE && occupied); tap(11); break;
    case 2: tap(0); break;
    case 3: assert(page==PLAY); tap(6); break;
    case 4: assert(page==PAUSED); tap(9); break;
    case 5: assert(page==PLANS); tap(8); break;
    case 6: assert(page==MY_PLANS && !saved_drawing()->form.n); tap(0); break;
    case 7: assert(page==PLAY && draftMode==FIRST_MARK); fire(true); break;
    case 8: assert(p->mine==0 && desk.wide); left_trigger(true); break;
    case 9:
      if (now-wait<580) return;
      assert(draftMode==BOX_MARK && desk.a.x==58 && desk.a.y==18 && desk.a.z==65);
      left_trigger(false);
      for(int j=0;j<4;j++) tap(14);
      for(int j=0;j<3;j++) tap(11);
      for(int j=0;j<3;j++) tap(10);
      break;
    case 10:
      if (now-wait<700) return;
      assert(desk.b.x==62 && desk.b.y==21 && desk.b.z==62 && !p->mine && !p->fly);
      assert(digest(world,SZ)==worldBefore && !memcmp(packAtStart,p->inv,sizeof packAtStart));
      fire(false); tap(3); break;
    case 11:
      assert(page==MY_PLANS && desk.screen==REVIEW_PLAN && !memcmp(&desk.copy.form,&full,sizeof full));
      tap(12);tap(12);tap(10); break;
    case 12:
      assert(desk.offset==2 && desk.face==1); tap(3); break;
    case 13: {
      assert(page==NAME_ENTRY && entry.origin==MY_PLANS);
      const char *letters="PINE";
      int n=strlen(entry.name);
      if(n==4) { if(now-wait<435) return; tap(6); break; }
      int find=letters[n]-'A',row=entry.letter/10,col=entry.letter%10;
      while (row!=find/10) { tap(12); row=(row+1)%4; }
      while (col!=find%10) { tap(14); col=(col+1)%10; }
      tap(0); wait=now; return;
    }
    case 14:
      assert(page==MY_PLANS && !strcmp(desk.copy.name,"PINE"));
      tap(0); break;
    case 15:
      assert(desk.screen==BROWSE_PLANS && !strcmp(saved_drawing()->name,"PINE") && !s.name[0]);
      if(now-wait<600) return;
      tap(0);break;
    case 16: {
      assert(page==PLAY && draftMode==STAMP_PLAN && builder.on);
      float dx=68.5f-p->pos.x;
      if (fabsf(dx)>.10f) {
        float rate=copysignf(.16f+.81f*limit(fabsf(dx)*1.27f,0,.95f),dx);
        test_axis(SDL_CONTROLLER_AXIS_LEFTX,(int)(32767*rate*cosf(p->yaw)));
        test_axis(SDL_CONTROLLER_AXIS_LEFTY,(int)(-32767*rate*sinf(p->yaw)));
        return;
      }
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,0); test_axis(SDL_CONTROLLER_AXIS_LEFTY,0);
      break;
    }
    case 17:
      if(!set_aim(v(68.5f,17.99f,65.5f))) return;
      break;
    case 18:
      assert(aim(p).k==idx(68,17,65));
      tap(3); break;
    case 19: assert(desk.face==2); tap(8);break;
    case 20:
      assert(desk.face==6);
      fire(true);break;
    case 21: {
      assert(!p->mine && !builder.used && aim(p).k==idx(68,17,65));
      Blueprint b;
      built=design_site(p,aim(p),&full,desk.face,&b);
      assert(!built.error && built.n==60);
      break;
    }
    case 22:
      if(now-wait<1900) return;
      assert(focal==195.f && !p->mine && digest(world,SZ)==worldBefore);
      left_trigger(true);break;
    case 23: {
      if(now-wait<800) return;
      assert(builder.at==1 && builder.strokes==1 && builder.used==1);
      assert(raising.n==60 && !raising.reverse && !editSpan);
      Blueprint b;
      assert(design_recipe(&full,&b));
      for(int i=1;i<ITEMS;i++) assert(p->inv[i]==packAtStart[i]-b.cost[i]);
      for(int j=0;j<built.n;j++) assert(world[built.cells[j]]==built.blocks[j]);
      again=digest(world,SZ);
      left_trigger(false); tap(13);break;
    }
    case 24:
      if(now-wait<570) return;
      assert(raising.reverse && raising.n==60);
      assert(!builder.at && digest(world,SZ)==worldBefore && !memcmp(p->inv,packAtStart,sizeof packAtStart));
      tap(14);break;
    case 25:
      if(now-wait<680) return;
      assert(builder.at==1 && digest(world,SZ)==again && !p->mine);
      fire(false);tap(4);break;
    case 26:
      if(now-wait<610) return;
      assert(page==PLAY && !builder.on && !draftMode && focal==195.f);
      break;
    case 27: case 28: case 29: case 30: {
      V goal=((V[]){{72.5f,18,70.5f},{72.5f,18,60.5f},{72.5f,18,58.5f},{68.5f,18,58.5f}})[stage-27];
      set_aim(v(68.5f,19.6f,64.f));
      walk_stick(goal);
      if(dist(p->pos,goal)>.13f) return;
      walk_stick(p->pos);
      break;
    }
    case 31:
      if(!set_aim(v(68.5f,18.9f,62.5f))) return;
      break;
    case 32:
      if(now-wait<540) return;
      assert(aim(p).k>=0 && door(world[aim(p).k]) && at(68,18,62)==DOOR);
      left_trigger(true); break;
    case 33:
      assert(at(68,18,62)==OPEN_DOOR && !builder.used);
      left_trigger(false); break;
    case 34: {
      V goal=v(68.5f,18,64.5f);
      walk_stick(goal);
      if (dist(p->pos,goal)>.13f) return;
      walk_stick(p->pos); break;
    }
    case 35:
      if(!set_aim(v(69.5f,18.5f,64.5f))) return;
      break;
    case 36:
      if(now-wait<440) return;
      assert(aim(p).k==idx(69,18,64) && at(69,18,64)==CHEST);
      left_trigger(true);break;
    case 37:
      assert(page==VAULT && s.vault[WOOL]==17); left_trigger(false); break;
    case 38:
      if(now-wait<530) return;
      tap(1); break;
    case 39: {
      assert(page==PLAY && !blocked(p->pos));
      again=digest(world,SZ);
      SDL_Event quit={.type=SDL_QUIT}; assert(SDL_PushEvent(&quit)==1);
      break;
    }
    default: return;
  }
  stage++; wait=now;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<512 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  fixture(argv[1]);
  test_pad_init();
  SDL_AtomicSet(&progress,3);
  if(getenv("LW_CAPTURE")) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES); assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));
  write_clip(argv[1]);
  printf("Wide stamp %d intervals %d over 1.5 frames\n",framesWide,lateWide);
  assert(stage==40 && scorePeak>1000 && fxPeak>1100 && framesWide);
  PlanBook check;
  assert(read_plans(&check) && !strcmp(check.book.slots[0].name,"PINE") &&
         !memcmp(&check.book.slots[0].form,&full,sizeof full));
  assert(openworld(argv[1],1,0,0)==1 && !movedOnLoad && digest(world,SZ)==again && valid(&s));
  assert(at(68,18,62)==OPEN_DOOR && s.vault[WOOL]==17 && !blocked(self()->pos));
  closeworld();
  puts("PASS SDL 60-block capture, name, walk, aim, rotate, mirror, wide, L2 once, survival undo redo, walk through door, shared vault, save and reopen");
}
