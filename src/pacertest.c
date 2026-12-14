// Physical Tekko frame-pacing benchmark. Run through appctl as player
// with a NEW scratch directory, never the live profile. Link as for the
// game and add -idirafter /usr/include/libdrm for the read-only counters.
#define main lumenwild_entry
#include "main.c"
#undef main
#include "drmread.h"

typedef struct {
  Uint64 start, painted, end;
  struct drm_crtc_get_sequence seq;
  D tick;
} Sample;
static Sample samples[900];
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  assert(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER));
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"nearest");
  SDL_Window *win=SDL_CreateWindow("Lumenwild frame pacing",SDL_WINDOWPOS_CENTERED,
    SDL_WINDOWPOS_CENTERED,640,480,SDL_WINDOW_FULLSCREEN_DESKTOP);
  assert(win);
  SDL_Renderer *r=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
  assert(r);
  SDL_RenderSetLogicalSize(r,320,240);
  SDL_ShowCursor(0);
  SDL_Texture *t=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGB888,SDL_TEXTUREACCESS_STREAMING,SW,SH);
  assert(t);
  // Keep the test quiet while exercising the audio device and mixer.
  music=0; sound=0;
  tune();
  assert(!SDL_InitSubSystem(SDL_INIT_AUDIO));
  SDL_AudioSpec spec={.freq=22050,.format=AUDIO_S16SYS,.channels=1,.samples=512,.callback=mix_audio};
  audio=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
  assert(audio);
  SDL_PauseAudioDevice(audio,0);
  bool large=getenv("LW_FAR_TEST")!=NULL;
  if (large) {
    D start=millis();
    assert(openworld(argv[1],1,0,1701)==0 && expand_world(1,0));
    D generated=millis();
    assert(savegame());
    D saved=millis();
    assert(openworld(argv[1],1,0,0)==1 && W==256);
    printf("Far Shores ms create %u save %u open %u\n",generated-start,saved-generated,millis()-saved);
  } else generate(1701,0);
  textures();
  openpage(PLAY);
  attach();
  start_worker();
  hd=0; farclip=36;
  double hz=display_hz(win);
  Uint64 freq=SDL_GetPerformanceFrequency();
  char name[650];
  snprintf(name,sizeof name,"%s/frames.csv",argv[1]);
  FILE *out=fopen(name,"w");
  assert(out && open_probe());
  fputs("scene,rate,frame,interval_ms,paint_ms,flip_ms,scans,scan_ms,tick_delta,phase_ms\n",out);
  printf("Target %.4f Hz, driver %s, double buffer %d\n",hz,SDL_GetCurrentVideoDriver(),
         SDL_GetHintBoolean(SDL_HINT_VIDEO_DOUBLE_BUFFER,SDL_FALSE));
  const char *test[]={"camp","storm","ridge","flight","pass"};
  bool pair=large && !getenv("LW_FULL_CREW");
  if (large) {
    test[0]=pair ? "pair" : "crew"; test[1]="fen"; test[2]="frost"; test[3]="channel";
    liveEffects=true;
  }
  const char *target[]={"native","half"};
  int nframes=90;
  for(int scene=0;scene<LEN(test);scene++) {
    Player *p=self();
    p->pos=(V[]){{64.5f,18.05f,66.5f},{85.5f,18.05f,70.5f},{92.5f,35.05f,18.5f},
                 {64.5f,37.05f,80.5f},{84.5f,37.05f,64.5f}}[scene];
    p->pitch=scene==2 ? -.45f : scene>=3 ? -.21f : -.14f;
    p->fly=scene>=3;
    third=scene==1 || scene>=3;
    if (large) {
      disembark(me);
      p->pos=(V[]){{187.5f,20.05f,64.5f},{192.5f,20.05f,186.5f},{66.5f,37.05f,184.5f},
                   {132.5f,15.02f,82.5f},{212.5f,37.05f,192.5f}}[scene];
      p->fly=scene==2 || scene==4;
      if (scene==3) { embark(p,p->pos); s.far.time[0]=100; }
      for (int i=1;i<N;i++) {
        Player *friend=s.p+i;
        friend->active=scene==0 && (!pair || i==1);
        friend->pos=v(189.5f,20.05f,pair ? 64.5f : 62.5f+i);
        friend->yaw=-PI*.5f;
      }
      assert(!blocked(p->pos));
    }
    for(frameRate=0;frameRate<FPS_COUNT;frameRate++) {
      if (getenv("LW_NATIVE_ONLY") && frameRate!=FPS_NATIVE) continue;
      Cadence c={0};
      int n=0;
      Uint64 start=SDL_GetPerformanceCounter();
      D epoch=scene==1 ? rain_start()+350 : 1800;
      if (large) s.tick=epoch;
      for(;;) {
        SDL_Event e;
        while(SDL_PollEvent(&e))
          if(e.type==SDL_QUIT || (e.type==SDL_CONTROLLERBUTTONDOWN &&
             e.cbutton.button==SDL_CONTROLLER_BUTTON_START)) goto leave;
        Uint64 now=SDL_GetPerformanceCounter();
        if(!frame_due(&c,now,freq,hz,true)) { SDL_Delay(1); continue; }
        int warm=8;
        int total=frameRate==FPS_NATIVE ? nframes*2 : nframes;
        double turn=(n-warm)*(2*PI/total);
        p->yaw=(float)turn;
        if (scene==4) {
          float center=large ? 192.5f : 64.5f;
          p->pos=v(center+20*cosf(turn),37.05f+1.5f*sinf(turn*2),center+20*sinf(turn));
          p->yaw+=PI;
        }
        D targetTick=epoch+(D)((now-start)*30/freq);
        if (large) {
          while (s.tick<targetTick) step();
          if (scene==3) {
            p->pos.z=82.5f+6*sinf(turn);
            s.far.wake[0]=SKIFF_RAMP;
          }
          if (n==warm+24) assert(begin_autosave());
          assert(finish_write(false)>=0);
        } else s.tick=targetTick;
        soundtrack();
        paint();
        Uint64 painted=SDL_GetPerformanceCounter();
        display(r,t);
        Uint64 end=SDL_GetPerformanceCounter();
        samples[n++]=(Sample){now,painted,end,sequence(),s.tick};
        if(n>warm+total) break;
      }
      assert(finish_write(true)>=0);
      int gaps[5]={0}; double sum=0;
      for(int j=9;j<n;j++) {
        Sample f=samples[j],prev=samples[j-1];
        unsigned gap=f.seq.sequence-prev.seq.sequence;
        gaps[min(gap,4)]++;
        double ms=elapsed_ms(prev.end,f.end);
        sum+=ms;
        fprintf(out,"%s,%s,%d,%.3f,%.3f,%.3f,%u,%.3f,%d,%.3f\n",test[scene],target[frameRate],
                j-9,ms,elapsed_ms(f.start,f.painted),elapsed_ms(f.painted,f.end),gap,
                (f.seq.sequence_ns-prev.seq.sequence_ns)*1.e-6,(int)(f.tick-prev.tick),
                f.end*(1000./freq)-f.seq.sequence_ns*1.e-6);
      }
      printf("%s %s %.2f fps, scans 0/1/2/3/4+ %d %d %d %d %d\n",test[scene],target[frameRate],
        (n-9)*1000/sum,gaps[0],gaps[1],gaps[2],gaps[3],gaps[4]);
      fflush(out);
    }
  }
leave:
  if (large) { finish_write(true); closeworld(); }
  fclose(out);
  close(probeFd);
  SDL_CloseAudioDevice(audio);
  stop_worker();
  if(pad) SDL_GameControllerClose(pad);
  SDL_DestroyTexture(t);
  SDL_DestroyRenderer(r);
  SDL_DestroyWindow(win);
  SDL_Quit();
}
