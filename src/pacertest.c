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
static Sample samples[1250];
static void quiet_mixer(void *user,Uint8 *dest,int n) {
  mix_audio(user,dest,n);
  memset(dest,0,n);
}
#include "framesetup.h"
#include "railstress.h"
#include "cookstress.h"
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
  // All tests stay quiet. Harbor routes also execute the full score.
  bool mill=getenv("LW_MILL_TEST")!=NULL;
  TownEvents townEvents={0};
  bool rails=!mill && getenv("LW_RAIL_TEST")!=NULL;
  bool pasture=!mill && !rails && getenv("LW_HERD_TEST")!=NULL;
  bool fishing=!mill && !rails && !pasture && getenv("LW_TIDE_TEST")!=NULL;
  // Occupied and empty glass walls at noon and after dark isolate
  // terrain, lighting and model costs. Also cover dense closeups.
  bool displays=!mill && !rails && getenv("LW_TANK_TEST")!=NULL && !fishing && !pasture;
  bool ports=mill || rails || pasture || fishing || displays || getenv("LW_PORT_TEST")!=NULL;
  music=ports ? 7 : 0; sound=ports ? 6 : 0;
  if(ports) tune_samples();
  tune();
  assert(!SDL_InitSubSystem(SDL_INIT_AUDIO));
  SDL_AudioSpec spec={.freq=22050,.format=AUDIO_S16SYS,.channels=1,.samples=512,.callback=quiet_mixer};
  audio=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
  assert(audio);
  SDL_PauseAudioDevice(audio,0);
  bool large=ports || getenv("LW_FAR_TEST")!=NULL;
  if (large) {
    D start=millis();
    assert(open_snapshot(argv[1],1,0,1701,0,0,rails || mill)==0 && expand_world(1,0));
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
  const char *kitchens[]={"plain","pump","rain","market","tray","bank","mills","stages","face","toss","pass"};
  _Static_assert(LEN(kitchens)==YARD_COUNT+1,"village pace labels");
  const char *railRoutes[]={"driver","chase","pair","viaduct","sky-pair","steps","timetable","pass"};
  const char *friends[]={"close","trail","search","dens","rest","pen","care","pass"};
  const char *decks[]={"pilot","loom","lilies","ice","maze","mill","pool","pass"};
  const char *waters[]={"cast","lagoon","shoal","tanks","log","pool","draft","pass"};
  const char *cases[]={"tanks","moon","empty","lamps","close","night","far","pass"};
  const char *target[]={"native","half"};
  int nframes=90;
  int pass=mill ? YARD_COUNT : LEN(decks)-1;
  for(int scene=0;scene<(ports ? pass+1 : LEN(test));scene++) {
    const char *place=mill ? kitchens[scene] : rails ? railRoutes[scene] : pasture ? friends[scene] : displays ? cases[scene] : fishing ? waters[scene] : ports ? decks[scene] : test[scene];
    int route=ports ? 4 : scene;
    Player *p=self();
    if(ports) {
      for (int j=0;j<N;j++) in[j]=(Cmd){.slot=-1};
      if(rails || mill) {
        if(scene==pass) { openpage(PLAY);tracking=0;generate_world(1701,1,true);assert(expand_world(1,0)); }
      } else if(pasture) pasture_setup(scene);
      else if (displays && scene<pass) {
        tide_setup(3);
        if (scene==2 || scene==3) memset(&s.tides,0,sizeof s.tides);
        if (scene==4 || scene==5) { p->pos.z=68.9f; p->pitch=.03f; }
        if (scene==6) { p->pos.z=73.f; p->pitch=.22f; }
        assert(!blocked(p->pos) && valid(&s));
      }
      else if(fishing) tide_setup(scene);
      else if(scene==pass) { generate(1701,0); assert(expand_world(1,0)); }
      else visit_port(scene);
    }
    if(!ports || scene==pass) {
      p->pos=(V[]){{64.5f,18.05f,66.5f},{85.5f,18.05f,70.5f},{92.5f,35.05f,18.5f},
                   {64.5f,37.05f,80.5f},{84.5f,37.05f,64.5f}}[route];
      p->pitch=route==2 ? -.45f : route>=3 ? -.21f : -.14f;
      p->fly=route>=3;
      third=route==1 || route>=3;
      if (large) {
        disembark(me);
        p->pos=(V[]){{187.5f,20.05f,64.5f},{192.5f,20.05f,186.5f},{66.5f,37.05f,184.5f},
                     {132.5f,15.02f,82.5f},{212.5f,37.05f,192.5f}}[route];
        p->fly=route==2 || route==4;
        if (route==3) { embark(p,p->pos); s.far.time[0]=100; }
        for (int i=1;i<N;i++) {
          Player *friend=s.p+i;
          friend->active=route==0 && (!pair || i==1);
          friend->pos=v(189.5f,20.05f,pair ? 64.5f : 62.5f+i);
          friend->yaw=-PI*.5f;
        }
        assert(!blocked(p->pos));
      }
    }
    // A real new world is staged at its first save, an existing one at
    // load. Keep a separate stress mode for a completely dirty 3 MiB map.
    if(ports && !((rails || mill) && scene<pass) && !getenv("LW_COLD_CHECKPOINT")) {
      checkpoint_bytes(packet,&s,world);
      prime_world();
    }
    for(frameRate=0;frameRate<FPS_COUNT;frameRate++) {
      if (getenv("LW_NATIVE_ONLY") && frameRate!=FPS_NATIVE) continue;
      if ((rails || mill) && scene<pass) {
        if(mill) yard_setup(scene);else line_setup(scene);
        if(!getenv("LW_COLD_CHECKPOINT")) {
          checkpoint_bytes(packet,&s,world);prime_world();
        }
      }
      Cadence c={0};
      int n=0;
      Uint64 start=SDL_GetPerformanceCounter();
      D epoch=route==1 ? rain_start()+350 : 1800;
      if (displays && scene<pass && (scene&1)) epoch=DAY*3/4;
      if (pasture && scene==4) epoch=DAY*3/4;
      if (mill) epoch=yard_start(scene);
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
        if(rails && scene<2) total=frameRate==FPS_NATIVE ? 1104 : 552;
        double turn=(n-warm)*(2*PI/total);
        if(rails && scene==RIDE_STEPS) p->yaw=.59f*sinf(turn);
        else if(!rails || scene==pass) p->yaw=ports && scene==0 ? PI+.53f*sinf(turn) : (float)turn;
        if (mill && scene<pass) yard_view(scene,turn);
        if (displays && scene<pass) p->yaw=.16f*sinf(turn);
        if (pasture && scene<pass) {
          p->yaw=(scene==1 ? .08f : .31f)*sinf(turn);
          if(scene==2) {
            V d=add(s.crit[0].pos,mul(p->pos,-1));
            p->yaw=atan2f(d.x,-d.z);
            p->pitch=atan2f(-.93f,hypotf(d.x,d.z));
          }
        }
        if (fishing && scene<pass) {
          if (!scene) p->yaw=1.973f;
          else if (scene==1) p->yaw=PI+.79f*sinf(turn);
          else if (scene==3 || scene==6) p->yaw=.16f*sinf(turn);
        }
        if (route==4 && (!ports || scene==pass)) {
          float center=large ? 192.5f : 64.5f;
          p->pos=v(center+20*cosf(turn),37.05f+1.5f*sinf(turn*2),center+20*sinf(turn));
          p->yaw+=PI;
        }
        if (fishing && scene==6) desk.face=n<warm+total/2 ? 0 : 2;
        D targetTick=epoch+(D)((now-start)*30/freq);
        if (mill && scene==YARD_GAME) targetTick=epoch;
        if (large) {
          while (s.tick<targetTick) {
            if (fishing && !scene && (!s.anglers[0].timer || s.anglers[0].timer==GOLD_TICK))
              in[0].bits|=USE;
            if(rails && scene<RIDE_STEPS) line_step();else step();
          }
          if (fishing && (scene==1 || scene==2)) {
            p->pos.y=scene==1 ? 13 : 11.96f;
            p->vy=0;
            assert(get(eyes(p))==SEA);
          }
          if (route==3) {
            p->pos.z=82.5f+6*sinf(turn);
            s.far.wake[0]=SKIFF_RAMP;
          }
          if (n==warm+24) {
            assert(begin_autosave());
            if(ports) printf("%s staged %d bytes\n",place,writer.stagedBytes);
          }
          assert(finish_write(false)>=0);
        } else s.tick=targetTick;
        if(ports) {
          if(rails) rail_feedback(page==PLAY);
          port_feedback(true);
          fishing_feedback();
          if(pasture) grazer_feedback();
          if(mill) town_feedback(&townEvents);
          renderFraction=fmod((now-start)*30./freq,1.);
        }
        soundtrack();
        paint();
        Uint64 painted=SDL_GetPerformanceCounter();
        display(r,t);
        Uint64 end=SDL_GetPerformanceCounter();
        samples[n++]=(Sample){now,painted,end,sequence(),s.tick};
        if(n>warm+total) break;
      }
      assert(finish_write(true)>=0);
      if (mill) assert(valid(&s));
      if(rails && scene<pass) {
        assert(valid(&s) && valid_line_blocks(&s,world));
        if(scene<=RIDE_CHASE) assert(s.railway.log[0].trips==1 && s.railway.log[0].medals==3);
      }
      if(pasture) {
        if(scene==1) assert(s.crit[0].pos.z>76 && s.herd[0].walked>5*128);
        if(scene==2) assert(s.herd[0].order==POINTING);
        if(scene==5) assert(s.crit[0].pos.z<72 && s.crit[1].pos.z<72);
      }
      int gaps[5]={0}; double sum=0;
      for(int j=9;j<n;j++) {
        Sample f=samples[j],prev=samples[j-1];
        unsigned gap=f.seq.sequence-prev.seq.sequence;
        gaps[min(gap,4)]++;
        double ms=elapsed_ms(prev.end,f.end);
        sum+=ms;
        fprintf(out,"%s,%s,%d,%.3f,%.3f,%.3f,%u,%.3f,%d,%.3f\n",place,target[frameRate],
                j-9,ms,elapsed_ms(f.start,f.painted),elapsed_ms(f.painted,f.end),gap,
                (f.seq.sequence_ns-prev.seq.sequence_ns)*1.e-6,(int)(f.tick-prev.tick),
                f.end*(1000./freq)-f.seq.sequence_ns*1.e-6);
      }
      printf("%s %s %.2f fps, scans 0/1/2/3/4+ %d %d %d %d %d\n",place,target[frameRate],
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
