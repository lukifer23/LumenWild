// Device-only test. Run as the launcher user with *new* scratch storage.
// Build like pacertest.c with the same read-only display counter headers.
// Exercise the game mixer at maximum user volume, then mute its output.
#define main lumenwild_entry
#include "main.c"
#undef main
#include "drmread.h"
#include "lodgestress.h"
#include "runstress.h"
#include "kitstress.h"
#include "reefstress.h"
#include "poststress.h"
#include "watchstress.h"
#include "moonstage.h"

enum { CAMP_BOX, MELODY_GRID, RECORDS, BEAMS, VERANDA, COAT_VIEW, RACE_FIRST, RACE_CHASE, GATHER_VIEW, BILL_VIEW, COVE_FIRST, SIGN_FIRST=COVE_FIRST+REEF_VIEWS, LAMP_FIRST=SIGN_FIRST+SIGN_VIEWS, GLASS_FIRST=LAMP_FIRST+LAMP_VIEWS, ROOM_SAMPLES=240 };
typedef struct {
  Uint64 start,painted,end;
  struct drm_crtc_get_sequence scan;
  D tick;
} RoomFrame;
static void silent_mix(void *user,Uint8 *out,int bytes) {
  mix_audio(user,out,bytes);
  memset(out,0,bytes);
}
static void prepare_room(int scene) {
  Player *p=self();
  if(scene==CAMP_BOX) {
    p->pos=v(65.5f,18.05f,65.7f);
    p->pitch=-.17f;
    put(65,18,63,MUSIC_ON);
    refresh_sky();
    Song *a=s.songs;
    *a=song_example(2,1);
    a->speed=4;a->swing=2;
    for(int j=0;j<PARTS;j++)
      for(int i=0;i<32;i++) set_pitch(a,j,i,1+(i+j)%8);
    assert(valid(&s) && savegame());
  } else if(scene==MELODY_GRID) {
    studio_open(idx(65,18,63));studio_play(true);
  } else if(scene==RECORDS) {
    collection.readable=true;
    for(int j=0;j<RECORD_SLOTS;j++) {
      Pressing *r=collection.book.file.item+j;
      r->tune=song_example(j%4,0);
      snprintf(r->name,sizeof r->name,"%s",songPatterns[j%4].name);
    }
    studio.mode=PIANO_CASE;
    studio_play(true);
  } else if(scene>=GLASS_FIRST) {
    stage_hollow(scene-GLASS_FIRST);
  } else if(scene>=LAMP_FIRST) {
    watch_setup(scene-LAMP_FIRST);
  } else if(scene>=SIGN_FIRST) {
    waymark_setup(scene-SIGN_FIRST);
  } else if(scene>=COVE_FIRST) {
    reef_setup(scene-COVE_FIRST);
  } else if(scene>=GATHER_VIEW) {
    supply_setup(scene==BILL_VIEW);
  } else if(scene>=RACE_FIRST) {
    circuit_setup(scene==RACE_CHASE);
  } else if(scene>=VERANDA) {
    veranda_setup(scene==COAT_VIEW);
  } else {
    openpage(PLAY);closeworld();
    generate(1702,1);
    for(int x=48;x<82;x++) for(int z=48;z<97;z++) {
      put(x,29,z,(x+z)%3 ? ROCK : TILES);
      for(int y=30;y<H;y++) put(x,y,z,AIR);
    }
    refresh_sky();nc=0;
    for(int j=0;j<LIGHT_LIMIT;j++) assert(change(idx(52,30+j%6,56+j/6),SUN_E));
    drive_receivers();
    assert(lightGrid.count==LIGHT_LIMIT);
    s.tick=DAY*3/4;
    p->ground=1;p->slot=0;p->belt[0]=BOARD;
  }
}
static void room_turn(int scene,int i) {
  Player *p=self();
  float a=2*PI*i/ROOM_SAMPLES;
  if(scene==CAMP_BOX) {
    p->yaw=-.14f+.35f*sinf(a);
    p->pitch=-.21f+.15f*cosf(a);
  } else if(scene==MELODY_GRID) {
    if(!(i%20)) music_button(14);
    if(!(i%60)) music_button(10);
  } else if(scene==RECORDS) {
    if(!(i%30)) { music_button(12);music_button(2); }
  } else if(scene>=GLASS_FIRST) hollow_turn(scene-GLASS_FIRST,a);
  else if(scene>=LAMP_FIRST) watch_turn(scene-LAMP_FIRST,a);
  else if(scene>=SIGN_FIRST) waymark_turn(scene-SIGN_FIRST,a,i);
  else if(scene>=COVE_FIRST) reef_turn(scene-COVE_FIRST,a,i);
  else if(scene>=GATHER_VIEW) supply_turn(a,i);
  else if(scene>=RACE_FIRST) circuit_view(a);
  else if(scene>=VERANDA) veranda_turn(a);
  else {
    p->pos=v(64.5f+8.f*sinf(a),30+.91f*(1+cosf(a)),89.f+.65f*cosf(a));
    p->yaw=.23f*sinf(a);p->pitch=.14f*cosf(a);
    assert(!blocked(p->pos));
  }
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  assert(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER));
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"nearest");
  SDL_Window *win=SDL_CreateWindow("Room pace",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                                   640,480,SDL_WINDOW_FULLSCREEN_DESKTOP);
  assert(win);
  SDL_Renderer *r=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
  assert(r && !SDL_RenderSetLogicalSize(r,SW,SH));
  SDL_ShowCursor(0);
  SDL_Texture *t=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGB888,SDL_TEXTUREACCESS_STREAMING,SW,SH);
  assert(t && open_probe());
  textures();tune_samples();tune();
  music=10;sound=6;
  assert(!SDL_InitSubSystem(SDL_INIT_AUDIO));
  SDL_AudioSpec spec={.freq=22050,.format=AUDIO_S16SYS,.channels=1,.samples=512,.callback=silent_mix};
  audio=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);assert(audio);
  SDL_PauseAudioDevice(audio,0);
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  assert(!open_snapshot(basepath,1,1,1701,0,0,true));
  openpage(PLAY);
  attach();start_worker();assert(worker);
  hd=0;farclip=36;frameRate=FPS_NATIVE;
  char path[650];snprintf(path,sizeof path,"%s/frames.csv",argv[1]);
  FILE *out=fopen(path,"w");assert(out);
  fputs("scene,rate,frame,interval_ms,paint_ms,flip_ms,scans,scan_ms,tick_delta,phase_ms\n",out);
  const char *labels[]={"music-box","editor","record-case","projectors","lodge","innkeeper","bell-run","skyrunner","gather","receipt",REEF_LABELS,SIGN_LABELS,LAMP_LABELS,GLASS_LABELS};
  _Static_assert(LEN(labels)==GLASS_FIRST+GLASS_VIEWS,"one label per room");
  for(int scene=0;scene<LEN(labels);scene++) {
    prepare_room(scene);
    D tick=s.tick;
    Uint64 start=SDL_GetPerformanceCounter(),freq=SDL_GetPerformanceFrequency();
    RoomFrame seen[ROOM_SAMPLES+1];
    for(int i=-10;i<=ROOM_SAMPLES;i++) {
      SDL_Event event;
      while(SDL_PollEvent(&event))
        if(event.type==SDL_QUIT || (event.type==SDL_CONTROLLERBUTTONDOWN &&
          event.cbutton.button==SDL_CONTROLLER_BUTTON_START)) goto leave;
      Uint64 before=SDL_GetPerformanceCounter();
      D desired=tick+(D)((before-start)*30/freq);
      if(scene==CAMP_BOX) {
        while(s.tick<desired) step();
        if(i==35) assert(begin_autosave());
        assert(finish_write(false)>=0);
      } else if(scene>=GLASS_FIRST) {
        s.tick=desired;
      } else if(scene>=LAMP_FIRST) {
        while(s.tick<desired && !watch_over()) {
          Cmd c={.slot=-1};
          assert(practice_input(&c));
          in[me]=c;
          step();ring_progress();combat_feedback(true);
        }
      } else if(scene==BEAMS) s.tick=desired;
      else if((scene>=VERANDA && scene!=BILL_VIEW && scene<COVE_FIRST+REEF_ALBUM) ||
              (scene>=SIGN_FIRST && scene<SIGN_FIRST+SIGN_EDITOR)) while(s.tick<desired) step();
      poseFraction=(float)fmod((before-start)*30./freq,1.);
      room_turn(scene,i);
      soundtrack();paint();
      Uint64 done=SDL_GetPerformanceCounter();display(r,t);
      Uint64 end=SDL_GetPerformanceCounter();
      if(i>=0) seen[i]=(RoomFrame){before,done,end,sequence(),s.tick};
    }
    if(scene==CAMP_BOX) assert(houseBeat.live && finish_write(true)>=0 && valid(&s));
    int normal=0;
    for(int i=1;i<=ROOM_SAMPLES;i++) {
      RoomFrame prev=seen[i-1],f=seen[i];
      unsigned gap=f.scan.sequence-prev.scan.sequence;
      normal+=gap==1;
      fprintf(out,"%s,native,%d,%.3f,%.3f,%.3f,%u,%.3f,%d,%.3f\n",labels[scene],
          i-1,elapsed_ms(prev.end,f.end),elapsed_ms(f.start,f.painted),elapsed_ms(f.painted,f.end),
          gap,(f.scan.sequence_ns-prev.scan.sequence_ns)*1.e-6,(int)(f.tick-prev.tick),
          f.end*(1000./freq)-f.scan.sequence_ns*1.e-6);
    }
    printf("%s, %d of %d one scan\n",labels[scene],normal,ROOM_SAMPLES);
    fflush(out);
  }
leave:
  if(*savefile) { finish_write(true);closeworld(); }
  SDL_CloseAudioDevice(audio);
  printf("Audio peak %d, %u nonzero samples\n",audioPeak,audibleSamples);
  assert(!fclose(out));
  close(probeFd);stop_worker();
  if(pad) SDL_GameControllerClose(pad);
  SDL_DestroyTexture(t);SDL_DestroyRenderer(r);SDL_DestroyWindow(win);SDL_Quit();
  return 0;
}
