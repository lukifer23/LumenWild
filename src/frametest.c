// CPU profiling without present, sync, save I/O or an audio device.
// Print one CSV row per scene. This is not a panel frame-rate measurement.
// Compile from src with the same flags as the desktop or ARM game.
#define main lumenwild_entry
#include "main.c"
#undef main

int main(int argc,char **argv) {
  int repeat=argc>1 ? atoi(argv[1]) : 3;
  assert(repeat>0 && repeat<=50);
  assert(!SDL_Init(SDL_INIT_TIMER));
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();
  generate(1701,0);
  openpage(PLAY);
  start_worker();
  enum { VIEWS=60 };
  double *ms=malloc(sizeof(double)*VIEWS*repeat);
  assert(ms);
  struct {
    const char *name;
    V pos;
    float pitch;
    int tick;
    int outside;
  } scenes[]={
    {"camp",{64.5f,18.05f,66.5f},-.15f,1100,0},
    {"water",{72.5f,15.1f,6.5f},-.15f,1100,0},
    {"mountain",{51.5f,33.05f,8.5f},-.45f,1100,0},
    {"ridge",{92.5f,35.05f,18.5f},-.45f,1100,0},
    {"flight",{64.5f,37.05f,80.5f},-.17f,1100,1},
    {"cave",{64.5f,6.05f,6.5f},-.15f,1100,0},
    {"night",{64.5f,18.05f,66.5f},-.15f,7800,0},
    {"village",{85.5f,18.05f,64.5f},-.12f,2400,1},
    {"dive",{64.5f,13.0f,87.5f},-.24f,2400,0},
    {"storm",{85.5f,18.05f,70.5f},-.1f,rain_start()+350,1}
  };
  puts("scene,threads,range,frames,median_paint_ms,p95_paint_ms,mean_paint_ms,peak_paint_ms");
  for(int i=0;i<LEN(scenes);i++) {
    self()->pos=scenes[i].pos;
    self()->pitch=scenes[i].pitch;
    s.tick=scenes[i].tick;
    third=scenes[i].outside;
    assert(!blocked(self()->pos));
    double total=0;
    int n=VIEWS*repeat;
    for(int j=-12;j<n;j++) {
      self()->yaw=(j%VIEWS)*(2*PI/VIEWS);
      Uint64 start=SDL_GetPerformanceCounter();
      paint();
      if (j>=0) total+=(ms[j]=elapsed_ms(start,SDL_GetPerformanceCounter()));
    }
    qsort(ms,n,sizeof *ms,compare_ms);
    printf("%s,%d,%d,%d,%.4f,%.4f,%.4f,%.4f\n",scenes[i].name,1+!!worker,farclip,n,
           (ms[n/2-1]+ms[n/2])/2,ms[n*95/100-1],total/n,ms[n-1]);
    fflush(stdout);
  }
  stop_worker();
  free(ms);
  SDL_Quit();
}
