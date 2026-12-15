// Real SDL navigation, from the title to a ferry, a copy and a restart.
// The virtual controller only supplies input, never changes the island.
#define LW_DUEL_TEST
#define main lumenwild_entry
#include "main.c"
#undef main
#include "testpad.h"
static int stage,chosenLayout;
static void curve_tests(void) {
  MenuMotion n={0};
  D t=UINT32_MAX-70;
  assert(!menu_motion(&n,1,0,1,0,t,false));
  assert(!menu_motion(&n,1,0,1,0,t+500,false));
  assert(!menu_motion(&n,1,.12f,.1f,0,t+540,false));
  assert(menu_motion(&n,1,.85f,.90f,0,t+580,false)==12);
  assert(!menu_motion(&n,1,.90f,.85f,0,t+600,false));
  assert(!menu_motion(&n,1,.60f,.53f,0,t+910-1,false));
  assert(menu_motion(&n,1,.61f,.51f,0,t+910,false)==12);
  assert(menu_motion(&n,1,-1,0,0,t+930,false)==13);
  assert(!menu_motion(&n,1,0,0,0,t+940,false));
  assert(!menu_motion(&n,1,0,0,14,t+950,false));
  assert(menu_motion(&n,1,0,0,14,t+1280,false)==14);
  assert(!menu_motion(&n,2,0,0,14,t+1300,false));
  assert(!menu_motion(&n,2,0,0,14,t+1800,false));
  assert(!menu_motion(&n,2,0,0,0,t+2200,false));
  assert(menu_motion(&n,2,0,-1,0,t+2250,true)==11);
  assert(menu_motion(&n,2,0,-1,0,t+2455,true)==11);
  assert(menu_motion(&n,2,0,-1,0,t+2505,true)==11);
  openpage(PLAY);
  button(1); button(13);
  assert((next.bits&(DOWN|USE))==(DOWN|USE));
  next=(Cmd){.slot=-1}; key(SDL_SCANCODE_LCTRL); key(SDL_SCANCODE_T);
  assert((next.bits&(DOWN|DIG))==(DOWN|DIG));
  puts("PASS analog diagonals, digital delay, fast cursor, wrap, entry guard and short B chords");
}
static void duel_frame(double hz) {
  (void)hz;
  static D start,wait;
  D now=millis();
  if (!start) start=now;
  if(now-start>22000) {
    fprintf(stderr,"Timeout at stage %d page %d cur %d\n",stage,page,cur);
    abort();
  }
  // Release independently of menu input. Holding R2 must never
  // toggle twice, trip the attack latch or mine behind the Atlas.
  if((stage==22 || stage==24) && now-wait>=360) {
    assert(page==MAP && hideLights==(stage==22) && !(next.bits&DIG));
    test_axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT,-32768);
  }
  if (freeze || now-wait<125) return;
  switch (stage) {
    case 0: assert(page==TITLE); tap(0); break;
    case 1:
      assert(page==CREATE && !occupied);
      tap(4); tap(0); tap(14); tap(0); // AB
      tap(10); tap(2); tap(13); tap(11); tap(6); // 000001
      break;
    case 2:
      assert(page==CREATE && !strcmp(newName,"AB") && seed==1);
      tap(2); break;
    case 3:
      assert(page==MAP_SETUP && !cur);
      chosenLayout=draftLayout%GEOLOGIES+1;
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,27000); break;
    case 4:
      assert(draftLayout==chosenLayout);
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,0);
      test_axis(SDL_CONTROLLER_AXIS_LEFTY,27000); break;
    case 5:
      assert(cur==1); test_axis(SDL_CONTROLLER_AXIS_LEFTY,0);
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,27000); break;
    case 6:
      if (now-wait<620) return;
      assert(cur==1 && draftRules==FAIR_SKIES);
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,0); tap(2); break;
    case 7: assert(page==CREATE && !cur && newLayout==chosenLayout); tap(11); tap(0); break;
    case 8:
      assert(page==PLAY && s.far.layout==chosenLayout && s.far.rules==FAIR_SKIES);
      test_axis(SDL_CONTROLLER_AXIS_LEFTY,-24000); break;
    case 9: tap(6); break;
    case 10:
      if (now-wait<550) return;
      assert(page==PAUSED && !cur); test_axis(SDL_CONTROLLER_AXIS_LEFTY,0); break;
    case 11: tap(10); tap(3); break;
    case 12: assert(page==CREW && copyTo==2); test_axis(SDL_CONTROLLER_AXIS_LEFTX,27500); break;
    case 13: assert(copyTo==3); test_axis(SDL_CONTROLLER_AXIS_LEFTX,0); tap(0); break;
    case 14: assert(!copyTo && strstr(notice,"READY")); tap(1); tap(1); break;
    case 15: assert(page==PLAY); tap(4); tap(7); break;
    case 16:
      assert(page==CROSSINGS && ticket==1);
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,28000); break;
    case 17:
      assert(ticket==2);
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,0);
      test_axis(SDL_CONTROLLER_AXIS_LEFTY,28000); break;
    case 18:
      assert(cur==PRISMS);
      test_axis(SDL_CONTROLLER_AXIS_LEFTY,0); tap(2); break;
    case 19:
      assert(page==PLAY && coast_at(self()->pos)==1);
      assert(tracking==TRACK_PLACE+task_route(1,PRISMS));
      if(!needle.guided) return;
      tap(4);break;
    case 20:
      assert(page==MAP && !cur && selectedPlace==task_route(1,PRISMS));
      tap(8);break;
    case 21:
      assert(chartZoom && !hideLights);
      test_axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT,32767);break;
    case 22:
      if(now-wait<470) return;
      assert(hideLights && page==MAP);break;
    case 23: test_axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT,32767);break;
    case 24:
      if(now-wait<470) return;
      assert(!hideLights && page==MAP);
      tap(1);break;
    case 25: {
      assert(page==PLAY && needle.guided && !self()->mine && !mining && !(next.bits&DIG));
      SDL_Event quit={.type=SDL_QUIT};
      assert(SDL_PushEvent(&quit)==1);
      break;
    }
    default: return;
  }
  wait=now;
  stage++;
}
int main(int argc,char **argv) {
  assert(argc==2 && !mkdir(argv[1],0700));
  curve_tests();
  test_pad_init();
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args) && stage==26);
  assert(openworld(argv[1],1,0,0)==1 && coast_at(self()->pos)==1);
  closeworld();
  assert(openworld(argv[1],3,0,0)==1 && s.far.layout==chosenLayout && near_port(self()->pos));
  assert(coast_at(self()->pos)==-1 && s.far.rules==FAIR_SKIES && !strcmp(s.name,"AB") && s.seed==1);
  closeworld();
  puts("PASS guided prism walk, wide Atlas zoom, held R2 on and off without attacking, play resumed");
  puts("PASS stick setup, one toggle on hold, opening pause while walking, crew copy, ferry tab, saved positions");
}
