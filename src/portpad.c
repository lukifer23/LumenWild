// From the local-world button through two ferries, an aimed mirror turn,
// and a complete ice puzzle. The only writes to gameplay during --play
// are the controller events consumed by the shipping SDL loop.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 35
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
static int stage,moves;
static unsigned firstSlide,firstTurn;
static D start,wait;
static int scans,longFrames;
static Uint64 prior;
static void record_scan(double hz) {
  Uint64 n=SDL_GetPerformanceCounter();
  if (prior) {
    scans++;
    if((n-prior)*hz/SDL_GetPerformanceFrequency()>1.5) longFrames++;
  }
  prior=n;
}
static void walk_stick(V goal) {
  Player *p=self();
  V delta=add(goal,mul(p->pos,-1));
  float x=dot(lens(p).right,delta),z=delta.z*cosf(p->yaw)-delta.x*sinf(p->yaw);
  float length=hypotf(x,z);
  float amt=length<.07f ? 0 : (.16f+.81f*limit(length*1.25f,0,.98f))/length;
  test_axis(SDL_CONTROLLER_AXIS_LEFTX,fl(amt*x*32767));
  test_axis(SDL_CONTROLLER_AXIS_LEFTY,fl(amt*z*32767));
}
static void duel_frame(double hz) {
  D now=millis();
  if(!start) start=now;
  Player *p=self();
  CloudRun *run=s.cloud.run;
  if(now-start>45000) {
    fprintf(stderr,"Timeout stage %d page %d time %u slide %d moves %d position %.2f %.2f %.2f\n",
            stage,page,run->time,run->slide,moves,p->pos.x,p->pos.y,p->pos.z);
    abort();
  }
  if(freeze) return;
  assert(pad && stick==SDL_GameControllerGetJoystick(pad));
  if(stage==17 && page==PLAY) record_scan(hz);
  if(stage!=9 && now-wait<132) return;
  switch(stage) {
    case 0: assert(page==TITLE); tap(0); break;
    case 1: assert(page==CREATE && occupied); tap(11); break;
    case 2: tap(0); break;
    case 3: assert(page==PLAY && harbors()); tap(4); tap(7); break;
    case 4: assert(page==CROSSINGS && ticket==1); tap(8); break;
    case 5: assert(page==PORT_LOG && cur==0); tap(2); break;
    case 6:
      assert(page==PLAY && pilot_talk(p)==0);
      if(now-wait<570) return;
      tap(3); break;
    case 7:
      assert(page==PORT_LOG && cur==0);
      if(now-wait<410) return;
      tap(0); break;
    case 8:
      assert(page==PLAY && run->isle==1 && !racing);
      fire(true); break;
    case 9: {
      Tile c=cloud_center(0);
      V target=deck_point(c,ports[SAFFRON].mark[0],37.5f);
      V to=add(target,mul(eyes(p),-1));
      V stand=deck_point(c,(Tile){-5,9},36);
      float a=remainderf(atan2f(to.x,-to.z)-p->yaw,2*PI);
      float b=atan2f(to.y,hypotf(to.x,to.z))-p->pitch;
      if(dist(p->pos,stand)>.18f || sun_focus(p,c)!=0 || fabsf(a)+fabsf(b)>.024f) {
        walk_stick(stand); turn(a,b);
        return;
      }
      assert(!p->mine && !p->cool);
      turn(0,0); walk_stick(p->pos);
      fire(false);
      firstTurn=run->dial[0];
      test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,32767);
      break;
    }
    case 10:
      if(now-wait<505) return;
      assert(run->dial[0]==(firstTurn+1)%4);
      test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,-32768); tap(4); break;
    case 11:
      assert(page==PORT_LOG && aloft(me));
      tap(2); break;
    case 12:
      assert(page==PLAY && run->isle==1 && run->dial[0]==firstTurn);
      tap(4); break;
    case 13:
      assert(page==PORT_LOG); tap(0); break;
    case 14:
      assert(page==PLAY && !run->isle && coast_at(p->pos)==0);
      tap(4); tap(7); break;
    case 15:
      assert(page==CROSSINGS);
      for(int n=ticket;n<3;n++) tap(14);
      tap(2); break;
    case 16:
      assert(page==PLAY && coast_at(p->pos)==2 && pilot_talk(p)==2);
      tap(3); break;
    case 17: {
      if(page==PORT_LOG) {
        assert(cur==2);
        if(now-wait<360) return;
        tap(0); wait=now;
        return;
      }
      assert(page==PLAY && skating(0) && valid(&s));
      static const char path[]="WNSENWNW";
      assert(ice_layout(s.seed)==0);
      if (run->finished) {
        assert(run->marks==7 && moves==8 && s.cloud.won==4 && run->reward==1 && s.cloud.best[2]>0);
        printf("Record %.2f seconds on ice. %d of %d frame intervals over 1.5 scans at %.2f Hz\n",
               s.cloud.best[2]/30.,longFrames,scans,hz);
        break;
      }
      if (run->slide) {
        if(moves==1 && run->time>firstSlide+4) test_axis(SDL_CONTROLLER_AXIS_LEFTX,0);
        return;
      }
      assert(moves<8);
      if (!moves) {
        firstSlide=run->time;
        test_axis(SDL_CONTROLLER_AXIS_LEFTX,-30500);
      } else {
        const char *dirs="NESW";
        tap(((int[]){11,14,12,13})[strchr(dirs,path[moves])-dirs]);
      }
      moves++; wait=now;
      return;
    }
    case 18:
      if(now-wait<720) return;
      tap(0); break;
    case 19:
      assert(!aloft(me) && near_port(p->pos) && page==PLAY);
      tap(0); break;
    case 20:
      assert(p->pos.y>16.5f && !p->ground);
      tap(7); break;
    case 21: {
      assert(s.cloud.spent[me] && s.cloud.gust[me] && !blocked(p->pos));
      SDL_Event quit={.type=SDL_QUIT}; assert(SDL_PushEvent(&quit)==1);
      break;
    }
    default: return;
  }
  wait=now;
  stage++;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<512 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  D k=294;
  while(ice_layout(k)!=0) k++;
  assert(!openworld(argv[1],1,0,k) && expand_world(1,FAIR_SKIES) && savegame());
  closeworld(); test_pad_init();
  SDL_AtomicSet(&progress,3);
  if(getenv("LW_CAPTURE")) {
    movie=malloc((size_t)RATE*DURATION*FRAME_BYTES); assert(movie);
  }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));
  write_clip(argv[1]);
  assert(stage==22 && fxPeak>2300 && scorePeak>2000 && scans);
  assert(openworld(argv[1],1,0,0)==1 && !aloft(0) && s.cloud.won==4 &&
         s.cloud.best[2] && !movedOnLoad && valid(&s));
  closeworld();
  puts("PASS SDL pier conversation, held L2 turns once, retry resets gate, stick and D-pad ice run, windstep, reopen");
}
