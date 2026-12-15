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
static void quiet_mixer(void *user,Uint8 *dest,int n) {
  mix_audio(user,dest,n);
  memset(dest,0,n);
}
// 0 is a close conversation, 1..6 are the six courses, then a high
// crossing. All saves stay in the private test folder on tmpfs.
static void visit_port(int scene) {
  generate(1701,0);
  assert(expand_world(scene>3 && scene<=6 ? 2 : 1,0));
  Player *p=self();
  int i=scene ? (scene-1)%3 : 0;
  command(p,FERRY,i+1);
  third=false;
  if(!scene) {
    V q=s.cloud.guide[i].pos;
    p->pos=add(q,v(0,0,-1.16f)); p->pitch=-.21f;
    return;
  }
  command(p,SKY_TRIP,i+1);
  assert(aloft(me));
  Tile c=cloud_center(i);
  switch(port_kind(i)) {
    case SAFFRON: {
      CloudRun *r=s.cloud.run;
      r->dial[0]=0; r->dial[1]=1; r->dial[2]=3; r->marks=3;
      p->pos=deck_point(c,(Tile){-6,4},36);
      break;
    }
    case GLACIER: in[0]=(Cmd){.slot=-1,.dx=1}; break;
    case FEN: third=true; break;
    case REEF: p->pos=deck_point(c,(Tile){-2,4},33); p->pitch=0; break;
    case JADE_HILLS: third=true; break;
    case CINDER_RIFT: p->pos=deck_point(c,(Tile){-8,7},36); break;
  }
  assert(!blocked(p->pos));
}
// Scripted fishing and personal building scenes. The log and full
// display cases deliberately fill the screen for the entire sample.
static void tide_setup(int scene) {
  if(page!=PLAY || draftMode) openpage(PLAY);
  close_builder();
  draftMode=HAND_FREE;
  third=false;
  if(scene==5) { visit_port(4); return; }
  generate(1701,1);
  assert(expand_world(1,0));
  Player *p=self();
  if(scene==0) {
    p->pos=v(65.63f,18,83.4f);
    p->slot=6;p->pitch=-.288f;
    p->yaw=1.973f;
    p->inv[BEAN]=80;
    assert(cast_cell(p,aim(p))>=0);
  } else if(scene==1) {
    p->pos=v(64.5f,13,85.5f);p->pitch=0;
  } else if(scene==2) {
    p->pos=v(188.5f,11.96f,4.5f);p->pitch=.06f;
  } else if(scene==3) {
    p->pos=v(64.5f,18,70.5f);p->pitch=.27f;
    for(int j=0;j<TANK_LIMIT;j++) {
      int x=60+j%8,y=18+2*(j/8),kind=j%7;
      int k=idx(x,y+1,66);
      put(x,y,66,LAMP);put(x,y+1,66,GLASS);
      if (kind>=4) kind=log_kind(kind);
      s.tides.best[kind]=shoal[kind].small;s.tides.landed[kind]++;
      s.tides.tank[j]=k|((kind+1)<<TANK_SHIFT);
    }
  } else if(scene==4) {
    tide_open(GLASSRAY,-1);
  } else if(scene==6) {
    p->pos=v(64.5f,30,72.5f);p->pitch=-.342f;
    for(int x=53;x<77;x++) for(int z=52;z<78;z++)
      for(int y=29;y<H;y++) put(x,y,z,y==29 ? ROCK : AIR);
    p->inv[BOARD]=80;
    build_active();
    draftMode=STAMP_PLAN;
    desk.wide=true;desk.widen=1;
    Design *d=&desk.copy.form;
    *d=(Design){.width=5,.height=3,.length=4};
    for(int y=0;y<3;y++) for(int z=0;z<4;z++) for(int x=0;x<5;x++)
      d->blocks[d->n++]=tile_offset(x,y,z)|(BOARD<<9);
  }
  refresh_sky();
  assert(valid(&s) && valid_tanks(&s,world) && !blocked(p->pos));
}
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
  bool fishing=getenv("LW_TIDE_TEST")!=NULL;
  // Occupied and empty glass walls at noon and after dark isolate
  // terrain, lighting and model costs. Also cover dense closeups.
  bool displays=getenv("LW_TANK_TEST")!=NULL && !fishing;
  bool ports=fishing || displays || getenv("LW_PORT_TEST")!=NULL;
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
  const char *decks[]={"pilot","loom","lilies","ice","maze","mill","pool","pass"};
  const char *waters[]={"cast","lagoon","shoal","tanks","log","pool","draft","pass"};
  const char *cases[]={"tanks","moon","empty","lamps","close","night","far","pass"};
  const char *target[]={"native","half"};
  int nframes=90;
  for(int scene=0;scene<(ports ? LEN(decks) : LEN(test));scene++) {
    const char *place=displays ? cases[scene] : fishing ? waters[scene] : ports ? decks[scene] : test[scene];
    int route=ports ? 4 : scene;
    Player *p=self();
    if(ports) {
      for (int j=0;j<N;j++) in[j]=(Cmd){.slot=-1};
      if (displays && scene<7) {
        tide_setup(3);
        if (scene==2 || scene==3) memset(&s.tides,0,sizeof s.tides);
        if (scene==4 || scene==5) { p->pos.z=68.9f; p->pitch=.03f; }
        if (scene==6) { p->pos.z=73.f; p->pitch=.22f; }
        assert(!blocked(p->pos) && valid(&s));
      }
      else if(fishing) tide_setup(scene);
      else if(scene==7) { generate(1701,0); assert(expand_world(1,0)); }
      else visit_port(scene);
    }
    if(!ports || scene==7) {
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
    if(ports && !getenv("LW_COLD_CHECKPOINT")) {
      checkpoint_bytes(packet,&s,world);
      prime_world();
    }
    for(frameRate=0;frameRate<FPS_COUNT;frameRate++) {
      if (getenv("LW_NATIVE_ONLY") && frameRate!=FPS_NATIVE) continue;
      Cadence c={0};
      int n=0;
      Uint64 start=SDL_GetPerformanceCounter();
      D epoch=route==1 ? rain_start()+350 : 1800;
      if (displays && scene<7 && (scene&1)) epoch=DAY*3/4;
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
        p->yaw=ports && scene==0 ? PI+.53f*sinf(turn) : (float)turn;
        if (displays && scene<7) p->yaw=.16f*sinf(turn);
        if (fishing && scene<7) {
          if (!scene) p->yaw=1.973f;
          else if (scene==1) p->yaw=PI+.79f*sinf(turn);
          else if (scene==3 || scene==6) p->yaw=.16f*sinf(turn);
        }
        if (route==4 && (!ports || scene==7)) {
          float center=large ? 192.5f : 64.5f;
          p->pos=v(center+20*cosf(turn),37.05f+1.5f*sinf(turn*2),center+20*sinf(turn));
          p->yaw+=PI;
        }
        if (fishing && scene==6) desk.face=n<warm+total/2 ? 0 : 2;
        D targetTick=epoch+(D)((now-start)*30/freq);
        if (large) {
          while (s.tick<targetTick) {
            if (fishing && !scene && (!s.anglers[0].timer || s.anglers[0].timer==GOLD_TICK))
              in[0].bits|=USE;
            step();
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
          port_feedback(true);
          fishing_feedback();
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
