// Virtual SDL input plus a temporary preferences folder. Never read
// a local player's controller settings or touch a save slot.
#define LW_DUEL_TEST
#define main lumenwild_entry
#include "main.c"
#undef main
#include "testpad.h"

static void curves(void) {
  int n=0;
  for(int look=0;look<=1;look++) for(int i=-128;i<=128;i++) for(int j=-128;j<=128;j++) {
    float x=i/128.f,y=j/128.f,r=hypotf(x,y);
    float t=limit((r-.16f)/(.97f-.16f),0,1);
    float gain=r<=.16f ? 0 : (look ? t*(.37f+.63f*t) : t)/r;
    Stick v=response(x,y,look);
    assert(v.x==x*gain && v.y==y*gain);
    n++;
  }
  for(int i=0;i<8;i++) {
    StickProfile v={i&1 ? 4:32,i&2 ? 70:100,i&4 ? 90:0,5071,-4937};
    float x=v.x/32768.f,y=v.y/32768.f;
    assert(valid_stick(v));
    Stick at=stick_response(x,y,v);
    assert(!at.x && !at.y);
    for(int dir=0;dir<8;dir++){
      float a=dir*(PI/4),dx=cosf(a),dy=sinf(a),prev=0;
      for(int j=1;j<=256;j++) {
        float u=dx*j/256.f,w=dy*j/256.f;
        at=stick_response(x+u*(u>0 ? 1-x : 1+x),y+w*(w>0 ? 1-y : 1+y),v);
        float r=hypotf(at.x,at.y);
        assert(r<=1.00001f && r>=prev-.00001f && fabsf(at.y*dx-at.x*dy)<.00001f);
        prev=r;
      }
      assert(prev>.999f);
    }
  }
  printf("PASS %d exact default stick readings, both dead zone limits, full travel, centered cardinal and diagonal movement\n",n);
}
static void center_cases(void) {
  edit_sticks();
  D start=0xfffffdfcu;
  center_start(start);
  for(int j=0;j<15;j++) center_read(start+30*j,true,33000,0);
  for(int j=0;j<=50;j++) center_read(start+480+20*j,true,2010+j%3-1,-991);
  StickProfile v=padEdit.edit.stick[1];
  assert(!padEdit.sampling && v.x==2010 && v.y==-991);
  center_start(start);
  center_read(start+501,true,7200,-7190);
  assert(!padEdit.sampling && strstr(padEdit.note,"LET GO"));
  center_start(start);
  center_read(start+500,true,4400,5100);
  center_read(start+700,true,2900,2600);
  assert(!padEdit.sampling && strstr(padEdit.note,"MOVED"));
  center_start(start);
  center_read(start+120,false,0,0);
  assert(!padEdit.sampling && strstr(padEdit.note,"CONNECT"));
  center_start(start);
  center_read(start+1700,true,0,0);
  assert(!padEdit.sampling && strstr(padEdit.note,"FEW"));
  assert(!memcmp(&v,&padEdit.edit.stick[1],sizeof v));
  memset(&padEdit,0,sizeof padEdit);
  puts("PASS settling delay, timer wrap, jitter, excessive drift, moving stick, disconnect and missing samples preserve the old center");
}
static void options_files(void) {
  char path[660];
  optionspath(path);
  const char *bad[]={"","STICKS1 14 98 36 2000 0 20 97 77 0 0",
    "STICKS1 16 97 0 0 0 2 77 90 0 0 END","STICKS1 4 100 0 0 0 16 98 35 -8000 -8000 END",
    "STICKS1 12 91 15 0 0 16 100 72 32767 -221 END", "STICKS1 14 80 0 -12 44 12 0 0 0 0 END"};
  for(int i=0;i<LEN(bad);i++) {
    FILE *f=fopen(path,"w");assert(f);
    fputs("0 36 5 6 0 0 7 0 0 0 0 0 0 0 1\n",f);
    fprintf(f,"%s\n",bad[i]);assert(!fclose(f));
    padProfile.stick[0].dead=31;
    prefs(false);
    assert(hideLights && !memcmp(&padProfile,&factoryPad,sizeof padProfile));
  }
  assert(!unlink(path) && !mkdir(path,0700));
  edit_sticks();tune_button(14);tune_button(0);
  assert(padEdit.open && padEdit.note && strstr(padEdit.note,"FAILED"));
  assert(!memcmp(&padProfile,&factoryPad,sizeof padProfile));
  assert(!rmdir(path));
  tune_button(1);assert(!padEdit.open);
  notice[0]=0;hideLights=false;
  puts("PASS previous settings, partial and invalid extensions, failed publish with retry or cancel");
}
static int stage;
static void duel_frame(double hz) {
  (void)hz;
  static D began,wait;
  D now=millis();
  if(!began) began=now;
  if(now-began>14000) {
    fprintf(stderr,"Stick test stalled on page %d stage %d\n",page,stage);abort();
  }
  if(freeze || now-wait<102) return;
  assert(pad && SDL_GameControllerGetJoystick(pad)==stick);
  switch(stage) {
    case 0: case 1: assert(page==TITLE);tap(11);break;
    case 2: tap(0);break;
    case 3: assert(page==OPTIONS);tap(3);break;
    case 4: {
      static int check;
      assert(page==PAD && !padEdit.open);
      if (!check) tap(3);
      else if (check==1) {
        assert(padEdit.checking);
        tap(1);tap(2);tap(6);
      } else if (check==2) {
        assert(padEdit.checking && padLast && !strcmp(padLast,"START"));
        tap(8);
      } else if (check==3) {
        assert(padLast && !strcmp(padLast,"SELECT + R1   MATCH"));
        grab(basepath,"check");tap(3);
      } else {
        assert(!padEdit.checking);
        tap(2);break;
      }
      check++;wait=now;return;
    }
    case 5:
      assert(padEdit.open && padEdit.which==1);
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,31200);
      test_axis(SDL_CONTROLLER_AXIS_RIGHTX,15700);
      test_axis(SDL_CONTROLLER_AXIS_RIGHTY,-13300);
      tap(14);break;
    case 6:
      if(now-wait<610) return;
      assert(!padEdit.row && padEdit.edit.stick[1].dead==17 && padProfile.stick[1].dead==16);
      grab(basepath,"tune");
      test_axis(SDL_CONTROLLER_AXIS_LEFTX,0);
      test_axis(SDL_CONTROLLER_AXIS_RIGHTX,4300);
      test_axis(SDL_CONTROLLER_AXIS_RIGHTY,-1741);
      tap(3);break;
    case 7:
      assert(padEdit.sampling);
      tap(1);break;
    case 8:
      assert(padEdit.open && !padEdit.sampling && !padEdit.edit.stick[1].x);
      tap(3);break;
    case 9:
      if(now-wait<820)return;
      assert(padEdit.sampling);
      grab(basepath,"center");break;
    case 10:
      if(padEdit.sampling) return;
      assert(abs(padEdit.edit.stick[1].x-4300)<4 && abs(padEdit.edit.stick[1].y+1741)<4);
      grab(basepath,"measured");tap(12);break;
    case 11: assert(padEdit.row==1);tap(13);break;
    case 12: assert(padEdit.edit.stick[1].full==96);tap(12);break;
    case 13: tap(14);break;
    case 14: assert(padEdit.edit.stick[1].curve==66);tap(9);break;
    case 15: assert(!padEdit.which);tap(14);break;
    case 16: assert(padEdit.edit.stick[0].curve==3);tap(0);break;
    case 17:
      assert(!padEdit.open && padProfile.stick[1].curve==66 && !read_stick(2).x && !read_stick(2).y);
      grab(basepath,"saved");tap(2);break;
    case 18: tap(2);break;
    case 19: assert(padEdit.edit.stick[1].curve==63);tap(1);break;
    case 20: assert(!padEdit.open && padProfile.stick[1].curve==66);tap(1);break;
    case 21: assert(page==OPTIONS);tap(1);break;
    case 22: {
      assert(page==TITLE && !(next.bits&(DIG|USE)));
      SDL_Event quit={.type=SDL_QUIT};assert(SDL_PushEvent(&quit)==1);
      break;
    }
    default:return;
  }
  stage++;wait=now;
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<sizeof basepath && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  curves();center_cases();options_files();
  test_pad_init();
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args) && stage==23);
  padProfile=factoryPad;prefs(false);
  StickProfile v=padProfile.stick[1];
  assert(v.dead==17 && v.full==96 && v.curve==66 && abs(v.x-4300)<4 && abs(v.y+1741)<4);
  assert(padProfile.stick[0].curve==3 && !read_stick(0).x);
  puts("PASS live stick meter, D-pad isolation, cancel, center, change both sticks, save, reset and cancel, preferences reopened");
}
