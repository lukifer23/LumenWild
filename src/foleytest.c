// Render real mixer output with music disabled. The SDL device stays paused.
#define main lumenwild_entry
#include "main.c"
#undef main
static void render(FILE *file,int ms) {
  int16_t samples[22050];
  size_t count=ms*22050/1000;
  assert(count<=sizeof samples/sizeof *samples);
  mix_audio(NULL,(Uint8 *)samples,count*2);
  if(file) assert(fwrite(samples,2,count,file)==count);
}
static void neighbor_samples(void) {
  generate(271,1);
  openpage(PLAY);
  sound=6;
  int lane=lane_x(6);
  for(int x=lane-2;x<=lane+9;x++) for(int z=63;z<68;z++)
    for(int y=17;y<=21;y++) put(x,y,z,y==17 ? BOARD : AIR);
  Player *p=self();
  Mob *m=s.crit+6;
  assert(m->kind==FARMER);
  int floor[]={BOARD,ROCK,GRASS,SNOW,DIRT};
  int types[]={FXDeck,FXHard,FXMeadow,FXSnow,FXSoil};
  int peak=0;
  for(int k=0;k<8;k++) {
    TownEvents e={0};
    memset(voices,0,sizeof voices);
    p->pos=v(lane+(k==6 ? 9.5f : 3.5f),18,65.5f);
    m->pos=v(lane+.5f,18,64.5f);m->a=PI;
    int ground=floor[k%5];
    for(int z=64;z<68;z++) {
      put(lane,17,z,ground);
      put(lane+1,18,z,k==5 ? BOARD : AIR);
      put(lane+1,19,z,k==5 ? BOARD : AIR);
    }
    s.tick=600;
    sound=k==7 ? 0 : 6;
    town_feedback(&e);
    unsigned voicesBefore=voiceIndex,beforeDust=emitted;
    for(int j=0;j<45;j++) {
      s.tick++;
      m->pos.z+=.043f;
      town_feedback(&e);
      unsigned seen=voiceIndex;
      town_feedback(&e);assert(voiceIndex==seen);
    }
    if(k<5) {
      assert(voiceIndex==voicesBefore+2);
      int group=types[k];
      for(unsigned j=voicesBefore;j<voiceIndex;j++) {
        Voice played=voices[j%LEN(voices)];
        bool found=false;
        for(int g=0;g<groups[group].count;g++)
          found|=played.pcm==bankPCM+clips[groups[group].first+g].start;
        assert(found);
      }
      assert(emitted==beforeDust+(k>=2 ? 4 : 0));
      int16_t pcm[8192];
      mix_audio(NULL,(Uint8 *)pcm,sizeof pcm);
      int high=0;
      for(int j=0;j<LEN(pcm);j++) high=max(high,abs(pcm[j]));
      assert(high>90 && high<30000);peak=max(peak,high);
    } else assert(voiceIndex==voicesBefore);
    unsigned stopped=voiceIndex;
    s.tick+=15;town_feedback(&e);
    openpage(PAUSED);town_feedback(&e);
    s.tick++;openpage(PLAY);town_feedback(&e);
    assert(voiceIndex==stopped);
  }
  sound=6;
  printf("PASS planted steps on five materials, particles, wall, distance, pause, mute and missing ticks, peak %d\n",peak);
}
static void charm_samples(void) {
  tune_samples();
  int16_t buffer[22050];
  D hashes[CHIME_COUNT];
  for (int i=0;i<CHIME_COUNT;i++) {
    memset(voices,0,sizeof voices);
    chime(i,.95f,1,0);
    mix_audio(NULL,(Uint8 *)buffer,sizeof buffer);
    int peak=0;
    for(int j=0;j<LEN(buffer);j++) peak=max(peak,abs(buffer[j]));
    assert(peak>=1900 && peak<31000);
    hashes[i]=digest((const U *)buffer,sizeof buffer);
    for(int j=0;j<i;j++) assert(hashes[i]!=hashes[j]);
  }
  unsigned before=voiceIndex;
  sound=0;
  chime(CHIME_FIT,1,1,0);
  assert(before==voiceIndex);
  sound=6;
  printf("PASS %d distinct rendered charm, court, wildlife and harbor sounds, peaks and mute\n",CHIME_COUNT);
}
static void arrival_sample(void) {
  generate(177,1);
  for(int j=0;j<34 && !self()->ground;j++) act_tick((Cmd){.slot=-1});
  memset(voices,0,sizeof voices);
  unsigned first=voiceIndex;
  tracking=TRACK_PLACE+PIER;
  for(int i=0;i<8;i++) {prepare_hud();trail_sound();}
  assert(needle.guided && voiceIndex==first);
  D finish=walkRoute.steps[walkRoute.count-2];
  self()->pos=paw_center(finish);
  s.tick+=12;
  for(int i=0;i<8;i++) {prepare_hud();trail_sound();}
  assert(needle.arriving && voiceIndex==first+1);
  assert(voices[first%LEN(voices)].pcm==chimes[CHIME_TRAIL]);
  unsigned samples=audibleSamples;
  render(NULL,550);
  assert(audibleSamples-samples>7000);
  hideLights=true;trail_sound();
  hideLights=false;tracking=0;trail_sound();
  assert(voiceIndex==first+1);
  puts("PASS one audible arrival response across repeated frames, toggle and menu return");
}
static void relay_samples(void) {
  generate(819,1);
  int oldPage=page;
  bool before=liveEffects;
  page=PLAY;liveEffects=true;
  self()->pos=v(60.5f,31,65.5f);
  int start=idx(60,32,64);
  unsigned sounds=voiceIndex,glints=emitted;
  int kinds[][3]={{BEND_W,BEND_N,CHIME_TURN},{SENSOR,SENSOR_ON,CHIME_LINK},
                  {SENSOR_ON,SENSOR_WAIT,CHIME_FADE}};
  for(int i=0;i<LEN(kinds);i++) {
    memset(voices,0,sizeof voices);
    edit_effect(start,kinds[i][0],kinds[i][1]);
    assert(voiceIndex==sounds+i+1 && voices[(sounds+i)%LEN(voices)].pcm==chimes[kinds[i][2]]);
    unsigned base=audibleSamples;
    render(NULL,600);
    assert(audibleSamples>base+1100);
  }
  assert(emitted==glints+22);
  edit_effect(start,SENSOR_WAIT,SENSOR);
  edit_effect(start+24,SENSOR,SENSOR_ON);
  assert(voiceIndex==sounds+3 && emitted==glints+22);
  sound=0;edit_effect(start,SUN_N,SUN_E);assert(voiceIndex==sounds+3);
  sound=6;
  generate_world(819,1,true);
  int gate=vault_door(1,W);
  self()->pos=v(42.5f,4,room_z(1)+.5f);
  edit_effect(gate,DOOR,OPEN_DOOR);
  edit_effect(gate+W*W,DOOR_TOP,OPEN_TOP);
  assert(voiceIndex==sounds+4 && voices[(sounds+3)%LEN(voices)].pcm==chimes[CHIME_RISE]);
  assert(gateFlash[1].seed==s.seed && gateFlash[1].tick==s.tick);
  edit_effect(vault_prize(1,W),LIGHT_CACHE,EMPTY_CACHE);
  assert(voiceIndex==sounds+10 && emitted==glints+59);
  liveEffects=before;page=oldPage;
  puts("PASS turn, power, release, one rising gate sound for the pair, reward glints, distance and silent waiting");
}
static void court_samples(void) {
  generate(71,1);
  court_feedback(false);
  Hunt *h=&s.hunt;
  for (int i=0;i<4;i++) {
    memset(voices,0,sizeof voices);
    h->entered|=1<<i;
    h->area=i+1;
    h->party=1;
    h->vitality[0]=3;
    // Skip over the precise phase boundaries as a remote screen might.
    for(int n=0;n<6;n++) {
      s.tick+=7;
      h->phase=(int[]){ROAMING,WINDUP,WINDUP,RELEASING,WEAK,0}[n];
      h->timer=n==2 ? 6 : 20;
      if (n==5) {
        h->cleared=s.tick-3;
        h->won|=1<<i;
        h->area=h->party=0;
      }
      unsigned before=voiceIndex;
      court_feedback(true);
      assert(voiceIndex>before);
      before=voiceIndex;
      court_feedback(true);
      assert(voiceIndex==before);
      render(NULL,200);
    }
  }
  assert(audioPeak<32767);
  puts("PASS distinct fight, warning, last beat, release, opening and victory sounds without frame repeats");
}
static void port_cues(int count) {
  unsigned base=voiceIndex;
  port_feedback(true);
  assert(voiceIndex-base==(unsigned)count);
  for(int j=0;j<4;j++) port_feedback(true);
  assert(voiceIndex-base==(unsigned)count);
  render(NULL,820);
}
static void harbor_samples(void) {
  for(int l=1;l<=2;l++) {
    generate(7201+l,0);
    assert(expand_world(l,0));
    port_feedback(false);
    for(int i=0;i<3;i++) {
      Player *p=self();
      command(p,FERRY,i+1);
      command(p,SKY_TRIP,i+1);
      port_cues(3);
      CloudRun *r=s.cloud.run;
      r->time+=7;
      switch(port_kind(i)) {
        case SAFFRON:
          r->dial[0]=(r->dial[0]+1)%4; port_cues(2); break;
        case GLACIER:
          r->slide=1; port_cues(1);
          r->slide=0; port_cues(1); break;
        case CINDER_RIFT:
          p->pos=deck_point(cloud_center(i),ports[CINDER_RIFT].mark[0],36);
          r->time=70; port_cues(0);
          r->time=79; port_cues(2);
          r->time=113; port_cues(1);
          r->strikes=1; port_cues(1); break;
        case REEF:
          r->breath=18; port_cues(1);
          r->breath=129; port_cues(2);
          r->breath=0; r->strikes=1; port_cues(2); break;
        default: break;
      }
      r->marks=1; port_cues(2);
      r->marks=3; port_cues(2);
      r->marks=7; cloud_win(p,r); port_cues(7);
      command(p,SKY_TRIP,0); port_cues(2);
      s.cloud.spent[0]=65; s.cloud.gust[0]=8; port_cues(2);
      s.cloud.gust[0]=s.cloud.spent[0]=0; port_cues(0);
    }
  }
  puts("PASS six boarding, spin, ice, steam, breath, pickup, award and windstep cues, skipped ticks and repeated frames");
}
#include "pasturetest.h"
static int grazer_voices(void) {
  unsigned start=voiceIndex;
  grazer_feedback();
  int n=voiceIndex-start;
  for(int j=0;j<4;j++) grazer_feedback();
  assert(voiceIndex==start+n);
  if (n) {
    int16_t pcm[22050];
    mix_audio(NULL,(Uint8 *)pcm,sizeof pcm);
    int peak=0,active=0;
    for(int j=0;j<LEN(pcm);j++) {
      peak=max(peak,abs(pcm[j]));
      active+=abs(pcm[j])>100;
    }
    assert(peak>=1000 && peak<31000 && active>=500);
  }
  return n;
}
static void grazer_samples(void) {
  generate(1701,1);
  openpage(PLAY);
  pasture_field();
  memset(voices,0,sizeof voices);
  assert(!grazer_voices());
  button(3); assert(page==COMPANIONS && !grazer_voices());
  int stale=care_request(0,BEFRIEND,0);
  button(0); assert(companion(0) && grazer_voices()==3);
  command(self(),CARE,stale);
  assert(!grazer_voices());
  command(self(),CARE,care_request(0,SEEK_CACHE,0));
  assert(s.herd[0].scent && grazer_voices()==2);
  s.crit[0].pos=paw_center(s.herd[0].scent);
  s.tick+=4;
  grazer_step(0);
  assert(s.herd[0].order==POINTING && grazer_voices()==2);
  openpage(TITLE); assert(!grazer_voices());
  openpage(PLAY); assert(!grazer_voices()); // No replay on loading a find.
  self()->pos=add(s.crit[0].pos,v(0,0,2));
  face_animal(self(),0);
  command(self(),CARE,care_request(0,OPEN_CACHE,0));
  assert(grazer_voices()==4);
  sound=0;
  command(self(),CARE,care_request(0,WAIT_HERE,0));
  assert(!grazer_voices());
  sound=6;
  puts("PASS grazer bond, rejected order, whistle, digging and loot audio, paused frames, reload and mute");
}
static void project_samples(void) {
  generate(1701,1);
  openpage(PLAY);
  TownEvents events={0};
  town_feedback(&events);
  for(int town=0;town<2;town++) for(int i=0;i<LEN(projects);i++) {
    memset(voices,0,sizeof voices);
    int id=6+2*town+(projects[i].role==BAKER);
    self()->pos=add(s.crit[id].pos,v(0,0,2.1f));
    openpage(TALK);speaker=id;
    town_feedback(&events);
    unsigned start=voiceIndex,initial=emitted;
    s.trust[town]++;
    town_feedback(&events);
    assert(voiceIndex>=start+3 && emitted==initial && events.pending[town]==i+1);
    unsigned end=voiceIndex;
    town_feedback(&events);
    assert(end==voiceIndex && initial==emitted);
    int16_t pcm[22050];
    mix_audio(NULL,(Uint8 *)pcm,sizeof pcm);
    int peak=0,active=0;
    for(int j=0;j<LEN(pcm);j++) {
      peak=max(peak,abs(pcm[j]));
      active+=abs(pcm[j])>100;
    }
    assert(peak>=1000 && peak<31000 && active>=500);
    openpage(PLAY);town_feedback(&events);town_feedback(&events);
    assert(end==voiceIndex && emitted==initial+24 && !events.pending[town]);
  }
  openpage(TITLE);town_feedback(&events);
  unsigned start=voiceIndex,initial=emitted;
  self()->pos=v(39.5f,18,65.5f);
  s.tick=539;openpage(PLAY);town_feedback(&events);
  assert(voiceIndex==start && emitted==initial);
  s.tick++; town_feedback(&events);town_feedback(&events);
  assert(voiceIndex==start+1);
  sound=0; s.tick=629; town_feedback(&events);
  s.tick++; town_feedback(&events);
  assert(voiceIndex==start+1 && emitted==initial);
  sound=6;
  puts("PASS 8 project flourishes under TALK, one burst each in PLAY, mill, mute and no replay");
}
static void supper_samples(void) {
  generate(1701,1);
  openpage(PLAY);
  s.trust[0]=2;
  Player *p=self();
  p->pos=v(44.5f,18,66.5f);p->yaw=PI*.5f;p->pitch=-.38f;
  p->inv[BUSH]=4;p->inv[BEAN]=2;p->inv[BOARD]=2;
  TownEvents events={0};
  town_feedback(&events);
  for(int pass=0;pass<2;pass++) {
    sound=pass ? 0 : 6;
    unsigned initial=voiceIndex,particles=emitted;
    start_cooking(idx(46,18,66));
    cook_button(0,1100);
    assert(page==COOKBOOK && kitchen.screen==AT_STOVE);
    town_feedback(&events);
    for(int j=0;j<FLIPS;j++) {
      unsigned start=voiceIndex;
      D t=kitchen.start+(j ? TOSS_MS : 0)+pan_span(j)*flip_target(&kitchen.order,j)/100;
      pan_sound(t);pan_sound(t+1);pan_sound(t+2);
      assert(voiceIndex==start+!pass);
      cook_button(0,t+3);
      render(NULL,620);
    }
    assert(kitchen.screen==TASTE && flip_count(&kitchen.order)==3);
    unsigned start=voiceIndex;
    cook_button(0,kitchen.start+TOSS_MS+1);
    assert(page==PLAY && nourished(0,BERRY_BUN) && emitted==particles);
    town_feedback(&events);town_feedback(&events);
    assert(voiceIndex==start+(pass ? 0 : 4) && emitted==particles+15);
    if (pass) assert(voiceIndex==initial);
    render(NULL,900);
  }
  unsigned end=voiceIndex;
  sound=6;openpage(TITLE);town_feedback(&events);
  openpage(PLAY);town_feedback(&events);
  assert(voiceIndex==end && audioPeak<32767);
  puts("PASS one timing chime per target entry, three hits, one verified serving burst, no repeat on load and full mute");
}
static void host_thanks(void) {
  generate(1701,1);openpage(PLAY);
  TownEvents e={0};
  town_feedback(&e);
  for(int d=0;d<DISHES;d++) {
    sound=d==3 ? 0 : 6;
    speaker=6+d;
    self()->pos=add(s.crit[speaker].pos,v(0,0,2));
    openpage(TALK);town_feedback(&e);
    unsigned start=voiceIndex,stars=emitted;
    tracking=VISIT_ROUTE+d;
    s.favors|=1u<<d;
    town_feedback(&e);town_feedback(&e);
    unsigned end=voiceIndex;
    assert(end==start+(sound ? 3 : 0) && emitted==stars && !tracking && e.thanks==(1u<<d));
    openpage(PLANS);cur=MOSS_MILL+d;town_feedback(&e);
    openpage(PLAY);town_feedback(&e);town_feedback(&e);
    assert(voiceIndex==end && emitted==stars+16 && !e.thanks);
    render(NULL,600);
  }
  sound=6;openpage(TITLE);town_feedback(&e);
  unsigned old=voiceIndex,bits=emitted;
  openpage(PLAY);town_feedback(&e);
  assert(voiceIndex==old && emitted==bits && audioPeak<32767);
  puts("PASS four neighbor gifts, one flourish per share, delayed stars, no duplicates, full mute");
}
static void combat_samples(void) {
  generate(1701,0);
  s.tick=7600;
  assert(!scoreLevel);
  D hashes[5];
  int16_t pcm[22050];
  const char *names[]={"swing","hit","finish","hurt","defeat"};
  for(int i=0;i<5;i++) {
    memset(voices,0,sizeof voices);
    s.tick+=15;
    if (!i) swing_sound();
    else if (i<=2) {
      s.crit[11].hp=i==1 ? 2 : 0;
      s.impact[0]=(Impact){.target=12,.hitTick=s.tick};
      combat_feedback(true);
    } else {
      self()->hurt=0;
      self()->hp=i==3 ? 10 : 2;
      damage(self(),2,WISP);
      combat_feedback(true);
    }
    unsigned before=voiceIndex;
    combat_feedback(true);
    assert(voiceIndex==before);
    mix_audio(NULL,(Uint8 *)pcm,sizeof pcm);
    int peak=0,active=0;
    for(int j=0;j<LEN(pcm);j++) {
      peak=max(peak,abs(pcm[j]));
      active+=abs(pcm[j])>100;
    }
    hashes[i]=digest((U *)pcm,sizeof pcm);
    for(int j=0;j<i;j++) assert(hashes[i]!=hashes[j]);
    assert(peak>1500 && peak<32767 && active>500);
    printf("PASS %s, %d active samples, peak %d\n",names[i],active,peak);
  }
  unsigned before=voiceIndex;
  sound=0;
  swing_sound();
  hurt_sound(false,true);
  assert(before==voiceIndex);
  sound=6;
}
int main(int argc,char **argv) {
  FILE *file=argc==2 ? fopen(argv[1],"wb") : NULL;
  assert(argc==1 || file);
  assert(!SDL_Init(SDL_INIT_AUDIO));
  SDL_AudioSpec spec={.freq=22050,.format=AUDIO_S16SYS,.channels=1,.samples=512,.callback=mix_audio};
  audio=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
  assert(audio);
  for(int group=0;group<FXCount;group++) {
    int previous=-1;
    for(int pass=0;pass<50;pass++) {
      int mask=0;
      for(int j=0;j<groups[group].count;j++) {
        int i=variant(group);
        assert(i!=previous && i>=groups[group].first && i<groups[group].first+groups[group].count);
        int bit=1<<(i-groups[group].first);
        assert(!(mask&bit));
        mask|=bit;
        previous=i;
      }
    }
  }
  for(int i=0;i<LEN(clips);i++) {
    const int16_t *pcm=bankPCM+clips[i].start;
    int peak=0;
    for(int n=0;n<clips[i].length;n++) peak=max(peak,abs(pcm[n]));
    assert(peak>=25999 && peak<=26000);
    for(int j=0;j<i;j++)
      assert(clips[i].length!=clips[j].length ||
             memcmp(pcm,bankPCM+clips[j].start,clips[i].length*2));
  }
  int material[]={GRASS,BOARD,ROCK,SNOW,SEA,LOG,ROCK,DIRT,GLASS,COPPER,STAR,SAND,BRICK};
  for(int i=0;i<LEN(material);i++) {
    for(int j=0;j<5;j++) {
      surface(material[i],i<5 ? WALK_ON : j<3 ? STRIKE : j==3 ? BREAK_UP : PUT_DOWN,
              i<5 ? .42f : j<3 ? .62f : .9f);
      render(file,i<5 ? 340 : j<3 ? 220 : 620);
    }
    render(file,360);
  }
  unsigned cues=voiceIndex, samples=audibleSamples;
  for(int i=1;i<=3;i++) {seal_chord(i,false); render(NULL,640);}
  seal_chord(3,true); render(NULL,1000); render(NULL,600);
  assert(voiceIndex==cues+13 && audibleSamples>samples+10000);
  puts("PASS three seal chords and seven-note dawn fanfare");
  combat_samples();
  charm_samples();
  arrival_sample();
  neighbor_samples();
  relay_samples();
  project_samples();
  host_thanks();
  supper_samples();
  court_samples();
  harbor_samples();
  grazer_samples();
  assert(audioPeak>8000 && audioPeak<32767);
  // Compare the settled dive filter with dry playback at the same input.
  submerged=1;
  for (int i=0;i<8000;i++) underwater_mix(i&1 ? 12000 : -12000);
  assert(abs(underwater_mix(-12000))<1500);
  submerged=0;
  for (int i=0;i<8000;i++) underwater_mix(0);
  assert(underwater_mix(12000)==12000);
  puts("PASS underwater high-frequency attenuation and dry recovery");
  sound=0;
  unsigned before=voiceIndex;
  surface(BOARD,PUT_DOWN,1);
  assert(voiceIndex==before);
  tune();
  D state=s.rng;
  int cycles[2]={0};
  for (int load=0;load<2;load++) {
    motorLevel=8;
    motorLoad=load;
    // Measure the strongest fundamental by correlating successive periods.
    for (int i=0;i<4400;i++) drill_sample();
    int samples[22050];
    for (int i=0;i<22050;i++) samples[i]=drill_sample();
    double best=0;
    for (int period=160;period<240;period++) {
      double corr=0;
      for (int i=240;i<22050;i++) corr+=(double)samples[i]*samples[i-period];
      if (corr>best) { best=corr; cycles[load]=period; }
    }
    motorLevel=0;
    for (int i=0;i<6500;i++) drill_sample();
    assert(!drill_sample() && state==s.rng);
  }
  assert(cycles[0]>165 && cycles[0]<185 && cycles[1]>210 && cycles[1]<230);
  printf("PASS drill periods %d and %d samples, silent release\n",cycles[0],cycles[1]);
  for (int scene=0;scene<4;scene++) {
    habitat=scene==1 ? COAST : scene==3 ? CAVERN : ISLES;
    afterDark=scene==2;
    natureGain=6;
    int crossings=0,peak=0,prev=0;
    for (int i=0;i<22050*6;i++) {
      int sample=nature_sample();
      if (sample>0 && prev<=0) crossings++;
      peak=max(peak,abs(sample));
      prev=sample;
    }
    assert(peak>150 && peak<16000 && crossings>200);
    natureGain=0;
    for (int i=0;i<22050;i++) nature_sample();
    assert(!nature_sample() && s.rng==state);
  }
  patter=1; natureGain=6; habitat=ISLES; afterDark=0;
  for (int i=0;i<44100;i++) assert(!nature_sample());
  puts("PASS birds, gulls and surf, crickets, cave drops, rain suppression, fade and RNG isolation");
  SDL_CloseAudioDevice(audio);
  SDL_Quit();
  if(file) assert(!fclose(file));
  printf("PASS %d unique samples, %d shuffle groups, mute and mix peak %d\n",LEN(clips),FXCount,audioPeak);
}
