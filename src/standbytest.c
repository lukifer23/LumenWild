// Real SDL event and save loop with a disposable substitute for the LCD
// brightness file. No physical display, input device or product profile.
#define LW_PANEL_TEST
#define LW_PAD_TEST
#define LW_DUEL_TEST
#define main lumenwild_entry
#include "main.c"
#undef main
#include "testpad.h"
static char light[650];
static int stage;
static SDL_Thread *wake;
static void brightness(int value) {
  FILE *f=fopen(light,"w");
  assert(f && fprintf(f,"%d\n",value)>0 && !fclose(f));
}
static int press_while_dark(void *unused) {
  (void)unused;
  SDL_Delay(700);
  tap(0); tap(2); tap(14);
  SDL_Delay(950);
  brightness(5);
  return 0;
}
static void duel_frame(double hz) {
  (void)hz;
  static D entered,start,atBlank,beforeIdle,wait;
  D now=millis();
  if(!start) start=now;
  assert(now-start<58000);
  if(freeze || now-wait<105) return;
  switch(stage) {
    case 0: assert(page==TITLE); tap(0);break;
    case 1: assert(page==CREATE && occupied);tap(11);break;
    case 2: tap(0);break;
    case 3:
      assert(page==PLAY && !s.loss);
      if(!entered) entered=now;
      if (now-entered<300) return;
      atBlank=s.tick;
      brightness(0);
      wake=SDL_CreateThread(press_while_dark,"mock-wake",NULL);
      assert(wake);
      break;
    case 4:
      if (now-wait<1400) return;
      SDL_WaitThread(wake,NULL);
      assert(page==PAUSED && !cur && strstr(notice,"SCREEN"));
      assert(s.tick-atBlank<=10 && !next.bits && !self()->mine);
      assert(!audio || SDL_GetAudioDeviceStatus(audio)==SDL_AUDIO_PLAYING);
      assert(!writer.thread && !dirty && !diskFault);
      printf("PASS dark panel paused in %u ticks, inputs ignored, checkpoint saved and audio resumed\n",s.tick-atBlank);
      tap(0);
      break;
    case 5:
      assert(page==PLAY);
      if(!beforeIdle) beforeIdle=s.tick;
      if(now-wait<44500) return;
      break;
    case 6:
      if (page==PLAY && now-wait<1800) return;
      assert(page==PAUSED && !cur && strstr(notice,"IDLE") && s.tick-beforeIdle>=1310 && s.tick-beforeIdle<=1360);
      printf("PASS no idle drift after %u ticks, A resumes\n",s.tick-beforeIdle);
      tap(0);
      break;
    case 7: {
      assert(page==PLAY);
      SDL_Event quit={.type=SDL_QUIT};
      assert(SDL_PushEvent(&quit)==1);
      break;
    }
    default: return;
  }
  stage++;
  wait=now;
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  snprintf(light,sizeof light,"%s/brightness",argv[1]);
  assert(!panel_asleep(light));
  brightness(4);
  assert(!panel_asleep(light));
  assert(openworld(argv[1],1,1,1701)==0 && savegame());
  closeworld();
  test_pad_init();
  SDL_AtomicSet(&progress,3);
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args));
  assert(stage==8 && openworld(argv[1],1,1,1701)==1 && !down(me) && !self()->deaths);
  closeworld();
  (void)write_clip;
}
