// SDL button injection to the return of the first present with the new
// selection. Includes event polling, drawing and SDL's queue. This is a
// software timing measurement, not a measurement of the panel's pixels.
#define LW_DUEL_TEST
#define LW_PAD_TEST
#define main lumenwild_entry
#include "main.c"
#undef main
#include "testpad.h"
enum { STOPS=64, MEASURED=STOPS*2 };
static SDL_atomic_t tapRequest,issued;
static Uint64 submitted[MEASURED],shown[MEASURED],tapStarted;
static int completed;
static bool active;
static int SDLCALL taps(void *unused) {
  (void)unused;
  for(int i=0;i<MEASURED;i++) {
    Uint64 start=SDL_GetPerformanceCounter();
    while(SDL_AtomicGet(&tapRequest)<i+1) {
      if (elapsed_ms(start,SDL_GetPerformanceCounter())>5000) return 2;
      SDL_Delay(1);
    }
    // Spread the events across the idle refresh interval.
    SDL_Delay((i*17u)%53u);
    submitted[i]=SDL_GetPerformanceCounter();
    SDL_AtomicSet(&issued,i+1);
    tap(i&1 ? 11 : 12);
  }
  return 0;
}
static void duel_frame(double hz) {
  (void)hz;
  Uint64 now=SDL_GetPerformanceCounter();
  if (freeze) return;
  if (!input_script) {
    assert(page==TITLE && !cur);
    input_script=SDL_CreateThread(taps,"taps",NULL);
    assert(input_script);
  }
  if(active) {
    assert(page==(completed<STOPS ? TITLE : OPTIONS));
    if(cur!=(completed&1)) {
      assert(cur==1-(completed&1) && SDL_AtomicGet(&issued)==completed+1);
      shown[completed++]=now;
      active=false;
    } else {
      // The producer may timestamp a new tap after the frame clock
      // sample. Compare the main thread's own timestamps to avoid a
      // spurious underflow, and also catch a stalled producer.
      assert(elapsed_ms(tapStarted,now)<5000);
      return;
    }
  }
  if(completed==MEASURED) { done=1; return; }
  if(completed==STOPS && page==TITLE) {
    if(cur==4) tap(0);
    else { assert(cur==0 || cur==5);tap(11); }
    return;
  }
  assert(page==(completed<STOPS ? TITLE : OPTIONS) && cur==(completed&1));
  active=true;
  tapStarted=now;
  SDL_AtomicSet(&tapRequest,completed+1);
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<520 && !mkdir(argv[1],0700));
  test_pad_init();SDL_AtomicSet(&progress,3);
  char *args[]={"game","--play",argv[1],NULL};
  assert(!lumenwild_entry(3,args) && completed==MEASURED);
  write_clip(argv[1]);
  char path[580];snprintf(path,sizeof path,"%s/tap.csv",argv[1]);
  FILE *fp=fopen(path,"w");assert(fp);
  fprintf(fp,"menu,trial,row,present_ms\n");
  for(int j=0;j<2;j++) {
    double ms[STOPS];
    const char *name=j ? "settings" : "title";
    for(int k=0;k<STOPS;k++) {
      int i=j*STOPS+k;
      assert(submitted[i] && shown[i]>=submitted[i]);
      ms[k]=elapsed_ms(submitted[i],shown[i]);
      fprintf(fp,"%s,%d,%d,%.3f\n",name,k,1-(k&1),ms[k]);
    }
    qsort(ms,STOPS,sizeof(double),compare_ms);
    printf("%s median %.3f p95 %.3f peak %.3f ms\n",name,(ms[31]+ms[32])*.5,ms[60],ms[63]);
  }
  assert(!fclose(fp));
  puts("PASS 128 menu selections in order, one SDL press per move");
  return 0;
}
