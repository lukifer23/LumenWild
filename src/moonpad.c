// From a blank profile to the first colony. Never edit the player,
// inventory, time, seed, rooms or terrain. Both sticks and all buttons
// travel through the actual SDL control path, including the two triggers.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_RECORD_COPY
#define LW_CLIP_SECONDS 142
#define LW_BEFORE_UNDERWAY true
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"

static int stage,floorId,barrier,level=2,roll,phase;
static D began,last,held,rolling,frames,slow;
static Uint64 previous;
static unsigned playFrames[3],lateFrames[3];
static double peakCost[3];
static bool filming;
static void pulse(bool on) {
  test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,on ? 32767 : -32768);
}
static V shore_target(int u,int y,int d) {
  return v(shore_x(0,u,d)+.5f,y+.5f,shore_z(0,u,d)+.5f);
}
static bool orient(float bearing,float pitch) {
  float x=remainderf(bearing-self()->yaw,2*PI),y=pitch-self()->pitch;
  if(fabsf(x)+fabsf(y)<.02f) { turn(0,0);return true; }
  turn(x,y);return false;
}
static bool aim_pad(V to) {
  V v=add(to,mul(eyes(self()),-1));
  return orient(atan2f(v.x,-v.z),atan2f(v.y,hypotf(v.x,v.z)));
}
static bool toward(int u,int d,float pitch) {
  Player *p=self();
  V goal=shore_target(u,0,d);
  V diff=add(goal,mul(p->pos,-1));
  float length=hypotf(diff.x,diff.z);
  if(length<.14f) {
    walk_stick(p->pos);turn(0,0);return true;
  }
  if(length>.90f) orient(atan2f(diff.x,-diff.z),pitch);
  else turn(0,0);
  walk_stick(goal);return false;
}
static bool pause_pad(const char *title) {
  if(!held) held=millis();
  if(millis()-held<(filming ? 1320u : 135u)) return false;
  grab(basepath,title);held=0;return true;
}
static bool breach(D now) {
  int d=86+barrier*7;
  if(!phase) {
    if(!toward(64,d-2,-.3f)) return false;
    phase++;
  }
  int y=20-(d-72)/2+level,k=shore_cell(0,64,y,d);
  if(phase==1) {
    assert(world[k]==VEIN);
    if(!aim_pad(shore_target(64,y,d))) return false;
    assert(aim(self()).k==k);
    if(!barrier && level==2 && !pause_pad("04-salt")) return false;
    fire(true);phase++;return false;
  }
  if(world[k]==VEIN) return false;
  assert(world[k]==AIR);
  fire(false);last=now;
  if(level) {level--;phase=1;return false;}
  phase=0;level=2;barrier++;
  return barrier==2;
}
static bool solve_pad(D now) {
  MoonGame *b=s.hollow.game+floorId;
  assert(page==MOON_BOARD && moonDesk.id==floorId && moon_ready(&s,floorId));
  if(board_live() || now-rolling<(filming ? 315u : 97u)) return false;
  if(moon_done(moonMaps+floorId,*b)) {
    assert(b->best==moonMaps[floorId].par && b->slides==roll);
    const char *shot[]={"12-gold","14-flower","16-wing"};
    if(!pause_pad(shot[floorId])) return false;
    roll=phase=0;tap(floorId==2 ? 1 : 2);return true;
  }
  if(!phase) {
    assert(b->slides==roll);
    tap(3);phase++;
  } else {
    assert(moonDesk.hint>=0 && moonDesk.left==moonMaps[floorId].par-roll);
    tap(0);roll++;phase=0;
  }
  rolling=last=now;
  return false;
}
static void duel_frame(double hz) {
  Player *p=self();
  D now=millis(),ms=now-last;
  if(!began) began=now;
  if(now-began>138000 || (stage && ms>17500)) {
    Hit h=aim(p);
    fprintf(stderr,"Hollow stage %d phase %d page %d cur %d slot %d ticket %d aim %d pos %.2f %.2f %.2f yaw %.2f pit %.2f note %s %s\n",
       stage,phase,page,cur,slot,ticket,h.k,p->pos.x,p->pos.y,p->pos.z,p->yaw,p->pitch,p->note,notice);
    grab(basepath,"timeout");abort();
  }
  Uint64 frame=SDL_GetPerformanceCounter();
  if(previous && (page==PLAY || page==MOON_BOARD) && ms>150 && !freeze) {
    int band=page!=MOON_BOARD ? 0 : board_live() ? 1 : 2;
    double msFrame=(frame-previous)*1000./SDL_GetPerformanceFrequency();
    playFrames[band]++;frames++;
    peakCost[band]=fmax(peakCost[band],msFrame);
    if(msFrame*hz>1500) { slow++;lateFrames[band]++; }
  }
  previous=frame;
  if(freeze || ms<(filming ? 212u : 95u)) return;
  switch(stage) {
    case 0:assert(page==TITLE);fire(false);pulse(false);tap(0);break;
    case 1:assert(page==CREATE && !occupied && !cur);tap(12);break;
    case 2:assert(cur==1 && !mode);tap(14);break;
    case 3:assert(mode==1);tap(2);break;
    case 4:assert(page==MAP_SETUP && draftLayout);if(!pause_pad("00-map"))return;tap(2);break;
    case 5:assert(page==CREATE && cur==1 && newLayout);tap(12);break;
    case 6:tap(12);tap(12);break;
    case 7:assert(cur==4);tap(0);break;
    case 8:assert(page==PLAY && s.far.layout && s.hollow.built && !wings(&s));tap(4);break;
    case 9:assert(page==MAP);tap(7);break;
    case 10:assert(page==CROSSINGS);
      if(ticket!=1) {tap(14);last=now;return;}break;
    case 11:if(cur!=SALT) {tap(12);last=now;return;}tap(3);break;
    case 12:assert(seekMoon);if(!pause_pad("01-crossing"))return;tap(0);break;
    case 13:assert(page==PLAY && tracking==HOLLOW_ROUTE);tap(4);break;
    case 14:assert(page==MAP && selectedPlace==task_route(0,SALT));
      if(!pause_pad("02-route"))return;
      tap(7);break;
    case 15:assert(page==CROSSINGS && ticket==1 && seekMoon && cur==SALT);tap(2);break;
    case 16:if(coast_at(p->pos)!=0)return;
      assert(page==PLAY && tracking==HOLLOW_ROUTE && near_port(p->pos));
      if(!pause_pad("03-dock"))return;
      break;
    case 17:if(!toward(64,45,-.06f))return;break;
    case 18:if(!toward(64,60,.07f))return;break;
    case 19:if(!toward(60,60,-.06f))return;break;
    case 20:if(!toward(60,67,-.15f))return;break;
    case 21:if(!toward(64,67,-.15f))return;break;
    case 22:if(!toward(64,78,-.38f))return;break;
    case 23:if(!breach(now))return;break;
    case 24:if(!toward(64,97,-.34f))return;break;
    case 25:if(!aim_pad(shore_target(64,10,100)))return;
      assert(aim(p).k==shore_cell(0,64,10,100) && world[aim(p).k]==LENS);
      if(!pause_pad("05-lens"))return;
      pulse(true);break;
    case 26:pulse(false);assert(moon_ready(&s,0));break;
    case 27:if(!toward(63,97,-.08f))return;break;
    case 28:if(!toward(63,102,-.09f))return;
      if(!orient(PI*.5f,-.24f))return;
      if(!pause_pad("06-landing"))return;
      break;
    case 29:if(!toward(64,110,-.32f))return;break;
    case 30:if(!toward(moon_center(floorId),110,-.08f))return;break;
    case 31:if(!toward(moon_center(floorId),112,-.24f))return;break;
    case 32:assert(near_moon(p->pos)==floorId);
      if(!orient(PI*.5f,-.37f))return;
      if(!pause_pad((const char*[]){"07-garden","13-bloom","15-roost"}[floorId]))return;
      tap(3);break;
    case 33:assert(page==MOON_BOARD);
      if(floorId) {stage=43;last=now;return;}
      if(!pause_pad("08-map"))return;
      tap(3);break;
    case 34:assert(moonDesk.hint>=0);if(!pause_pad("09-hint"))return;
      tap(0);break;
    case 35:if(board_live())return;assert(s.hollow.game[0].slides==1);tap(2);break;
    case 36:if(board_live())return;assert(!s.hollow.game[0].slides);tap(6);break;
    case 37:assert(moonDesk.confirm);if(!pause_pad("10-reset"))return;tap(1);break;
    case 38:assert(!moonDesk.confirm && page==MOON_BOARD);tap(1);break;
    case 39:assert(page==PLAY);
      if(!toward(64,115,-.45f))return;
      break;
    case 40:if(!orient(PI*.5f*(moonDesk.dir+1),-1.03f))return;
      assert(moon_focus(p,aim(p))==0);pulse(true);break;
    case 41:pulse(false);assert(s.hollow.game[0].slides==1);
      if(moon_moving(s.hollow.game))return;
      if(!pause_pad("11-slide"))return;
      tap(3);break;
    case 42:assert(page==MOON_BOARD);tap(2);break;
    case 43:if(!solve_pad(now))return;break;
    case 44:assert(page==PLAY);
      if(floorId<2) {
        if(!toward(moon_center(floorId),110,-.13f))return;
        floorId++;stage=30;last=now;return;
      }
      assert(wings(&s)==1 && p->hp==10);
      if(!orient(PI*.5f,-.22f))return;
      if(!pause_pad("17-free"))return;
      tap(6);break;
    case 45:assert(page==PAUSED);tap(11);break;
    case 46:assert(cur==6);tap(0);break;
    case 47:assert(page==TITLE);tap(6);break;
    case 48:assert(page==CREATE && occupied);tap(0);break;
    case 49:{
      assert(page==PLAY && tracking==HOLLOW_ROUTE && wings(&s)==1 && near_moon(p->pos)==2);
      if(!pause_pad("18-resume"))return;
      tap(3);break;
    }
    case 50:assert(page==MOON_BOARD);tap(2);break;
    case 51:assert(page==PLAY && tracking==TRACK_PLACE+CAMP);
      if(!toward(74,110,-.08f))return;
      break;
    case 52:if(!toward(64,110,-.08f))return;break;
    case 53:if(!toward(64,103,.21f))return;break;
    case 54:if(!toward(63,102,.03f))return;break;
    case 55:if(!toward(63,97,.05f))return;break;
    case 56:if(!toward(64,96,.05f))return;break;
    case 57:if(!toward(64,82,.22f))return;break;
    case 58:if(!toward(64,67,.12f))return;break;
    case 59:assert(can_call_ferry(p));
      if(!pause_pad("19-ferry"))return;
      tap(4);break;
    case 60:assert(page==MAP && selectedPlace==CAMP);tap(7);break;
    case 61:assert(page==CROSSINGS && !ticket);tap(2);break;
    case 62:{
      if(coast_at(p->pos)!=-1)return;
      assert(page==PLAY && p->hp==10 && p->deaths==0 && wings(&s)==1);
      if(!pause_pad("20-home"))return;
      SDL_Event end={.type=SDL_QUIT};assert(SDL_PushEvent(&end)==1);
      break;
    }
    default:return;
  }
  last=now;stage++;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && !mkdir(argv[1],0700));
  test_pad_init();SDL_AtomicSet(&progress,3);
  filming=getenv("LW_CAPTURE")!=NULL;
  if(filming) { movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);assert(movie); }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args) && stage==63);
  write_clip(basepath);
  assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && committedHeader.magic==MOON_MAGIC);
  assert(wings(&s)==1 && moon_stars(&s,0)==3 && self()->hp==10);
  assert(fxPeak>500 && audioPeak<32767 && audibleSamples>22050);
  for(int i=0;i<3;i++) {
    assert(playFrames[i]>0);
    printf("Frame sample %s %u late %u peak %.3f ms\n",((const char*[]){"island","slide","board"})[i],
           playFrames[i],lateFrames[i],peakCost[i]);
  }
  printf("PASS %u measured gameplay frames, %u late, PCM peak %d\n",frames,slow,audioPeak);
  puts("PASS SDL 63 stages, new Far Shores, chart and ferry, salt mine, lens, L2 slide, undo, three gold floors, one wing, resume, walk out and sail home");
  closeworld();
}
