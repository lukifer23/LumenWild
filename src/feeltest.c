// Mining that survives a brushed neighbor, even sound levels, voices that
// do not cut each other off, and music for the Underway.
#define main lumenwild_entry
#include "main.c"
#undef main
static void swings(Player *p,Hit h,int n) { for(int i=0;i<n;i++) dig_action(p,h,0); }
static void mining_feel(void) {
  raise_world(1701,0,true,0);
  Player *p=self();
  nc=0;p->cool=0;p->inv[PICK]=0;
  p->pos=v(64.5f,40.001f,66.5f);p->yaw=0;p->pitch=0;
  int a=idx(64,41,64),b=idx(65,41,64),dirt=idx(63,41,64);
  world[a]=world[b]=ROCK;world[dirt]=DIRT;
  Hit ha={.k=a,.prev=a+W,.t=1.5f},hb={.k=b,.prev=b+W,.t=1.5f},hd={.k=dirt,.prev=dirt+W,.t=1.5f};
  int full=cost(p,ROCK);
  swings(p,ha,full-1);assert(world[a]==ROCK && p->mine==full-1);
  swings(p,hb,1);assert(p->mine==(full-1)/2+1 && world[b]==ROCK);
  swings(p,ha,1);assert(world[a]==ROCK && p->mine<full/2);
  // Nearly through stone, then a slip onto soft ground: not taken at once.
  p->mine=full-1;swings(p,hd,1);
  assert(world[dirt]==DIRT && p->mine<=cost(p,DIRT)/2+1);
  // Hopping between two faces never beats working on one.
  p->mine=0;p->aim=a;
  int total=0;
  while(world[a]==ROCK && world[b]==ROCK && total<400) { swings(p,total&1 ? ha : hb,1);total++; }
  assert(total==400);
  puts("PASS a brushed neighbor keeps half the work and soft blocks are not taken by surprise");
}
static float loudness(int m,int action,float level) {
  double sum=0;
  for(int n=0;n<60;n++) {
    memset(voices,0,sizeof voices);
    surface(m,action,level);
    double window=0,best=0;
    static int heard[11025];
    for(int i=0;i<LEN(heard);i++) {
      heard[i]=foley_sample();
      window+=(double)heard[i]*heard[i];
      if(i>=2205) window-=(double)heard[i-2205]*heard[i-2205];
      if(window>best) best=window;
    }
    sum+=10*log10(best/2205/(32768.*32768.));
  }
  return sum/60;
}
static void levels(void) {
  static const int mats[]={ROCK,BOARD,DIRT,GRASS,GLASS,SNOW,SEA,WOOL,COPPER,STAR,SAND,BRICK};
  float ends[4][2];
  for(int a=0;a<4;a++) {
    float low=0,high=-99;
    for(int i=0;i<LEN(mats);i++) {
      float q=loudness(mats[i],a,a==WALK_ON ? .39f : 1);
      low=fminf(low,q);high=fmaxf(high,q);
    }
    assert(high-low<2);
    ends[a][0]=low;ends[a][1]=high;
  }
  assert(ends[WALK_ON][0]>-31 && ends[WALK_ON][1]<-28);
  puts("PASS twelve materials within 2 dB for steps, hits, breaks and placing");
}
static void voice_choice(void) {
  // One long sound among fifteen that end early must survive a burst.
  memset(voices,0,sizeof voices);voiceIndex=0;
  for(int i=0;i<LEN(voices);i++)
    voices[i]=(Voice){bankPCM,0,4096,(i==3 ? 2000 : 20)*4096,i==3 ? 77 : 1,0};
  for(int i=0;i<30;i++) foley_sample();
  for(int i=0;i<15;i++) cue(FXChink,.5f,1,0);
  assert(voices[3].gain==77 && voices[3].pos<voices[3].end);
  for(int i=0;i<LEN(voices);i++) assert(voices[i].pos<voices[i].end);
  // With every voice busy, the one about to finish makes room.
  for(int i=0;i<LEN(voices);i++) voices[i]=(Voice){bankPCM,0,4096,(i==9 ? 5 : 2000)*4096,77,0};
  cue(FXChink,.5f,1,0);
  for(int i=0;i<LEN(voices);i++) assert((voices[i].gain==77)==(i!=9));
  puts("PASS new sounds take idle voices first, then the one closest to its end");
}
static void deep_music(void) {
  raise_world(1701,0,true,0);
  openpage(PLAY);
  Player *p=self();
  soundtrack();assert(region!=MOON_HALL);
  p->pos=v(112,2.001f,66);soundtrack();assert(region==MOON_HALL);
  s.under.full=78;s.under.hp=70;soundtrack();assert(region==COURT_SONG);
  s.under.hp=20;soundtrack();assert(region==WATCH_DANGER);
  s.under.hp=0;soundtrack();assert(region==MOON_HALL);
  puts("PASS the Underway and the Delver have their own music");
}
int main(int argc,char **argv) {
  assert(argc==2 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  assert(!SDL_Init(SDL_INIT_AUDIO));
  textures();tune();tune_samples();
  SDL_AudioSpec spec={.freq=22050,.format=AUDIO_S16SYS,.channels=1,.samples=512,.callback=mix_audio};
  audio=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);assert(audio);
  mining_feel();levels();voice_choice();deep_music();
  SDL_CloseAudioDevice(audio);
  return 0;
}
