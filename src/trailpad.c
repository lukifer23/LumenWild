// New Trails, navigation and a complete bridge solve through the actual
// SDL input loop. Only the source slot is a fixture. Everything afterwards
// uses controller events, including each individual plank and the bell.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define LW_RECORD_COPY
#define LW_CLIP_SECONDS 72
#define main lumenwild_entry
#include "main.c"
#undef main
#include "combatpad.h"
#include "classicfixture.h"

static int stage,visits,frames,late,taps;
static D began,phaseAt,held,settled,previous;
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
static void solve_weir(D now) {
  Player *p=self();
  assert(page==PLAY && tracking==TRACK_PLACE+WEIR && !p->deaths && !p->mine);
  if(held) {
    if(now-held<121) return;
    test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,-32768);held=0;
    phaseAt=now;
    return;
  }
  if(now-phaseAt<410) return;
  if(boon(WEIR)) {
    assert(taps==5 && s.seals==1 && deck_count()==3 && p->inv[BOARD]==13);
    halt_travel();phaseAt=now;stage++;
    return;
  }
  if(needle.guided) {
    visits++;
    track_light();settled=0;
    return;
  }
  halt_travel();
  if(!needle.focus || !needle.arriving || !p->ground) return;
  int k=needle.focus-1;
  if(!face_target(trail_point(k))) {settled=0;return;}
  Hit h=aim(p);
  if(h.k!=k) {settled=0;return;}
  if(!settled) settled=now;
  if(now-settled<637) return;
  assert(taps<5);
  if(taps<3) {
    assert(k==court_cell(WEIR,0,-2,6-taps) && h.prev==k+W*W && world[k]==TILES);
    const char *hint=weir_prompt(p,h);
    assert(hint && strstr(hint,"L2 SET BRIDGE"));
  }
  else if(taps==3) assert(k==bell(WEIR,1) && world[k]==RUNE);
  else assert(world[k]==RELIC && !locked_court(WEIR));
  test_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT,32767);
  settled=0;held=now;taps++;
}
static void duel_frame(double hz) {
  D now=millis();
  if(!began) began=now;
  Player *p=self();
  if(now-began>69000) {
    fprintf(stderr,"Trail timeout stage %d page %d at %.2f %.2f %.2f track %d cue %s ring %d path %d/%d state %d heading %.2f taps %d held %d %s\n",
            stage,page,p->pos.x,p->pos.y,p->pos.z,tracking,needle.line,needle.focus,
            walkRoute.at,walkRoute.count,walkRoute.state,needle.angle,taps,held!=0,p->note);
    abort();
  }
  if(page==PLAY) {
    if(previous) {frames++;late+=(now-previous)*hz>1500;}
    previous=now;
  } else previous=0;
  if(freeze) return;
  assert(pad && SDL_GameControllerGetJoystick(pad)==stick);
  D elapsed=now-phaseAt;
  if(stage==15) {solve_weir(now);return;}
  if(elapsed<250) return;
  switch(stage) {
    case 0:assert(page==TITLE);fire(false);tap(0);break;
    case 1:assert(page==CREATE && occupied && !info.court[0]);if(elapsed<1210)return;tap(2);break;
    case 2:assert(page==COPY_SLOT && !copyTrails);if(elapsed<1050)return;tap(4);break;
    case 3:assert(page==NEW_TRAILS && !renewal.shown && renewal.choices==ALL_TRAILS);
      if(elapsed<1200)return;
      tap(2);break;
    case 4:assert(renewal.shown==ALL_TRAILS);if(elapsed<660)return;tap(11);tap(11);break;
    case 5:assert(cur==4);if(elapsed<1360)return;tap(6);break;
    case 6:assert(page==COPY_SLOT && copyTrails==ALL_TRAILS);tap(3);break;
    case 7:assert(copyLine);if(elapsed<790)return;tap(0);break;
    case 8:assert(page==CREATE && slot==2 && info.court[WEIR] && has_line(&info));
      if(elapsed<1260)return;
      assert(cur==3);break;
    case 9:tap(0);break;
    case 10:assert(page==PLAY && !p->fly && !tracking && p->inv[BOARD]==16);
      if(elapsed<1000)return;
      tap(4);break;
    case 11:assert(page==MAP && !cur && selectedPlace==CAMP);tap(11);break;
    case 12:assert(selectedPlace==WEIR);
      if(elapsed<1320 || walkRoute.state!=WALK_READY)return;
      tap(2);break;
    case 13:assert(tracking==TRACK_PLACE+WEIR);
      if(elapsed<980)return;
      tap(1);break;
    case 14:assert(page==PLAY && needle.guided);break;
    case 16:if(elapsed<1450)return;tap(4);break;
    case 17:assert(page==MAP && selectedPlace==WEIR && boon(WEIR));
      if(elapsed<1180)return;
      tap(2);tap(1);break;
    case 18:assert(page==PLAY && !tracking);
      if(!face_target(center_of(bell(WEIR,1)))) return;
      tap(6);break;
    case 19:assert(page==PAUSED);tap(2);break;
    case 20:
      if(elapsed<2100)return;
      assert(page==PLAY && third && boon(WEIR));
      {SDL_Event quit={.type=SDL_QUIT};assert(SDL_PushEvent(&quit)==1);}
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
  fixture_world(1702,0,false,false);
  D sum=fixture_file(1,PRIMARY,PREVIOUS_MAGIC);
  front();
  test_pad_init();
  SDL_AtomicSet(&progress,3);
  if(getenv("LW_CAPTURE")) {
    movie=malloc((size_t)RATE*DURATION*FRAME_BYTES);
    assert(movie);
  }
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));write_clip(basepath);
  printf("Trail intervals %d late %d guided %d interactions %d\n",frames,late,visits,taps);
  assert(stage==21 && visits>210 && taps==5 && scorePeak>1100 && fxPeak>1100);
  assert(openworld(basepath,2,1,0)==1 && !movedOnLoad && valid(&s));
  assert(s.trails==ALL_TRAILS && has_line(&s) && boon(WEIR) && deck_count()==3 && !self()->deaths);
  closeworld();
  assert(openworld(basepath,1,1,0)==1 && committedHeader.sum==sum);
  assert(!s.trails && !s.court[0] && !s.seals && self()->inv[BOARD]==16);
  closeworld();
  puts("PASS live New Trails copy, full Atlas walk via sticks, L2 bridge, bell and seal, both slots reopened");
}
