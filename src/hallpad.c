// Play a new, unmodified Haven save from camp. Use the virtual SDL pad
// for both sticks, both triggers, charts, gear, camera and the exit save.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_CLIP_SECONDS 205
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"

static int stage,visits,frames,late,taps,turns,prizes,seen,chartPhase,stopped;
static D began,phaseAt,held,settled,previous;
static int touched,material;
static bool face_target(V q) {
  Player *p=self();
  V delta=add(q,mul(eyes(p),-1));
  float yaw=remainderf(atan2f(delta.x,-delta.z)-p->yaw,2*PI);
  float pitch=atan2f(delta.y,hypotf(delta.x,delta.z))-p->pitch;
  if(fabsf(yaw)+fabsf(pitch)<.012f) { turn(0,0);return true; }
  turn(yaw,pitch);return false;
}
static void halt_travel(void) {
  walk_stick(self()->pos);
  turn(0,0);
}
static void track_light(void) {
  Player *p=self();
  V q=walk_aim(p->pos);
  float range=hypotf(q.x-p->pos.x,q.z-p->pos.z);
  float pitch=-.20f+limit((q.y-p->pos.y)*.09f,-.15f,.20f);
  turn(needle.angle,pitch-p->pitch);
  if(fabsf(needle.angle)>.60f && range>.74f) walk_stick(p->pos);
  else walk_stick(q);
}

static void explore(D now) {
  Player *p=self();
  if(held) {
    if(now-held<105) return;
    test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,-32768);
    held=0;
    if(material==LIGHT_CACHE) prizes++;
    else turns++;
    if(world[touched]==material) {
      fprintf(stderr,"No response to L2 at %d hint %s / %s\n",touched,needle.line,p->note);
      abort();
    }
    phaseAt=now;return;
  }
  D elapsed=now-phaseAt;
  if(chartPhase) {
    assert(page==MAP && vaultPage);
    if(elapsed<1050) return;
    if(chartPhase==1) { tap(3);chartPhase++; }
    else { tap(1);chartPhase=0; }
    phaseAt=now;
    return;
  }
  assert(page==PLAY && !p->deaths && !p->mine && !blocked(p->pos));
  if(elapsed<270) return;
  if(prizes==HALLS) {
    halt_travel();
    if(elapsed<1550)return;
    assert(claimed_rooms(&s)==3 && tracking==TRACK_PLACE+CAVES);
    tap(4);phaseAt=now;stage=30;
    return;
  }
  assert(tracking==VAULT_ROUTE+prizes);
  int j=tracking-VAULT_ROUTE;
  if(nearest_hall(p)==j && !(seen&(1<<j))) {
    halt_travel();
    if(!settled) settled=now;
    if(now-settled<670) return;
    seen|=1<<j;settled=0;
    printf("ENTER %s   %u ms   %d visits\n",vaultName[j],now-began,visits);
    tap(4);chartPhase=1;phaseAt=now;
    return;
  }
  if(needle.focus && p->ground) {
    int k=needle.focus-1;
    V aimAt=ore_center(k);
    if(dist(eyes(p),aimAt)<3.16f || needle.arriving) {
      V at=aimAt;
      // Keep both the glass and the stand in frame.
      if(prism(world[k])) at.y-=.30f;
      if(!face_target(at)) { walk_stick(p->pos);settled=0;return; }
      Hit h=vault_hit(p,aim(p));
      if(h.k==k) {
        halt_travel();
        if(!settled)settled=now;
        if(now-settled<(world[k]==LIGHT_CACHE ? 700u : 340u)) return;
        touched=k;material=world[k];held=now;taps++;settled=0;
        test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,32767);
        return;
      }
    }
  }
  if(needle.guided) {
    visits++;
    track_light();settled=0;
    return;
  }
  halt_travel();stopped++;
}
static void duel_frame(double hz) {
  D now=millis();
  if(!began)began=now;
  Player *p=self();
  if(now-began>199000) {
    fprintf(stderr,"Vault timeout stage %d page %d at %.2f %.2f %.2f track %d cue %s focus %d path %d/%d state %d heading %.2f taps %d held %d %s\n",
      stage,page,p->pos.x,p->pos.y,p->pos.z,tracking,needle.line,needle.focus,
      walkRoute.at,walkRoute.count,walkRoute.state,needle.angle,taps,held!=0,p->note);
    abort();
  }
  if(page==PLAY) {
    if(previous) {frames++;late+=(now-previous)*hz>1500;}
    previous=now;
  } else previous=0;
  // An R2 chart switch is latched until physical release, including
  // the first frozen frame. Let the controller spring back on time.
  if(stage==7 && now-phaseAt>146) fire(false);
  if(freeze) return;
  assert(pad && SDL_GameControllerGetJoystick(pad)==stick);
  D ms=now-phaseAt;
  if(stage==11) { explore(now);return; }
  if(ms<280)return;
  switch(stage) {
    case 0:assert(page==TITLE);fire(false);tap(0);break;
    case 1:assert(page==CREATE && occupied && has_halls(&info));tap(11);break;
    case 2:assert(cur==3);tap(0);break;
    case 3:assert(page==PLAY && !tracking && !p->fly);if(ms<900)return;tap(4);break;
    case 4:assert(page==MAP && !cur && selectedPlace==CAMP);tap(12);break;
    case 5:assert(selectedPlace==CAVES);if(ms<1090)return;tap(3);break;
    case 6:assert(mineMap && !vaultPage);if(ms<1120)return;fire(true);break;
    case 7:assert(vaultPage && !vaultRoom);break;
    case 8:if(ms<1490)return;tap(10);break;
    case 9:assert(vaultRoom==1);if(ms<900)return;tap(9);break;
    case 10:assert(vaultRoom==0);if(ms<720)return;tap(0);break;
    case 30:assert(page==MAP && vaultPage && vaultRoom==2);if(ms<1180)return;tap(9);break;
    case 31:assert(vaultRoom==1);if(ms<721)return;tap(3);break;
    case 32:assert(page==PLANS && cur==SUN_ARCH);if(ms<1300)return;fire(true);break;
    case 33:assert(cur==MOSS_MILL);fire(false);break;
    case 34:test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,32767);break;
    case 35:assert(cur==BEAM_LAMP);test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,-32768);break;
    case 36:if(ms<839)return;tap(1);break;
    case 37:assert(page==MAP && vaultPage && vaultRoom==1);tap(1);break;
    case 38:assert(page==PLAY && !p->mine);tap(2);phaseAt=now;stage=12;return;
    case 12:assert(page==BAG);if(ms<810)return;tap(2);break;
    case 13:assert(page==GEAR);if(ms<770)return;tap(3);break;
    case 14:assert(page==STYLE);tap(11);break;
    case 15:assert(style_id(cur)==LAMPLIGHTER);if(ms<850)return;tap(0);break;
    case 16:assert(s.outfit[me]==LAMPLIGHTER);if(ms<1050)return;tap(10);break;
    case 17:if(ms<520)return;tap(10);break;
    case 18:if(ms<510)return;tap(1);break;
    case 19:tap(1);break;
    case 20:
      assert(page==PLAY);
      if(p->pos.x<46.15f) {
        if(needle.guided)track_light();
        else halt_travel();
        return;
      }
      halt_travel();
      if(!face_target(v(38.5f,5.67f,room_z(2)+1.7f)))return;
      tap(6);break;
    case 21:assert(page==PAUSED);tap(2);break;
    case 22:
      assert(page==PLAY && third);
      if(ms<2260)return;
      { SDL_Event quit={.type=SDL_QUIT};assert(SDL_PushEvent(&quit)==1); }
      break;
    default:return;
  }
  stage++;phaseAt=now;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) peers[j].fd=-1;
  D seed=getenv("LW_VAULT_SEED") ? atoi(getenv("LW_VAULT_SEED")) : 1701;
  assert(!open_snapshot(basepath,1,1,seed,-1,0,true) && savegame());
  closeworld();front();
  test_pad_init();
  SDL_AtomicSet(&progress,3);
  if(getenv("LW_CAPTURE")) {
    movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);
    assert(movie);
  }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));write_clip(basepath);
  printf("Vault intervals %d late %d guided %d waiting %d turns %d prizes %d\n",frames,late,visits,stopped,turns,prizes);
  assert(stage==23 && visits>360 && taps==turns+3 && prizes==3 && seen==7 && scorePeak>1100 && fxPeak>1100);
  assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && valid(&s));
  assert(claimed_rooms(&s)==HALLS && !self()->deaths && s.outfit[0]==LAMPLIGHTER);
  closeworld();
  puts("PASS live vault chart, hints, west stairs, stick travel, L2 turns and rewards, Lamplighter equipped and reopened");
}
