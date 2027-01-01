// The sharpened picture and the two-core player figure.
#define main lw_main
#include "main.c"
#undef main
static D was[SH][SW],sharp[SH][SW];
static float wasDepth[SH][SW];
static void look(float yaw) { self()->yaw=yaw;set_projection(195);collect_lights(self());draw_rows(self()); }
static int apart(D a,D b) {
  return abs((int)(a>>16&255)-(int)(b>>16&255))+abs((int)(a>>8&255)-(int)(b>>8&255))+abs((int)(a&255)-(int)(b&255));
}
static double wrong(void) {
  int n=0;
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) n+=apart(pixels[y][x],sharp[y][x])>24;
  return 100.*n/(SW*SH);
}
// Every traced pixel keeps its exact colour, and the picture must come
// far closer to a full trace than repeating each ray four times does.
static void views(void) {
  struct { const char *name; V pos; float pitch; D tick; double most; } q[]={
    {"camp",self()->pos,-.15f,2400,.45},{"night",self()->pos,-.15f,7800,.45},
    {"village",{85.5f,18.05f,64.5f},-.12f,2400,.5},{"storm",{85.5f,18.05f,70.5f},-.1f,rain_start()+350,.5},
    {"roofs",{70.5f,30.05f,80.5f},-.5f,2400,.95},{"reef",{64.5f,13.f,87.5f},-.24f,2400,.95}};
  for(int i=0;i<LEN(q);i++) {
    self()->pos=q[i].pos;self()->pitch=q[i].pitch;s.tick=q[i].tick;
    double before=0,after=0;
    for(int n=0;n<16;n++) {
      float yaw=n*PI/8+.013f;
      hd=1;look(yaw);memcpy(sharp,pixels,sizeof sharp);
      hd=0;crispPicture=false;look(yaw);before+=wrong();memcpy(was,pixels,sizeof was);
      crispPicture=true;look(yaw+.5f);look(yaw);after+=wrong();
      for(int y=0;y<SH;y+=2) for(int x=0;x<SW;x+=2) assert(pixels[y][x]==was[y][x]);
      for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) assert(depth[y][x]>0 && depth[y][x]<=farclip);
    }
    printf("%-8s wrong pixels %.1f%% before, %.1f%% now\n",q[i].name,before/16,after/16);
    assert(after<before*q[i].most);
  }
  puts("PASS the sharpened picture against a full trace in six places");
}
// One thread, two threads and a resting camera all give the same picture.
static void workers(void) {
  self()->pos=v(85.5f,18.05f,64.5f);self()->pitch=-.12f;s.tick=2400;
  for(int n=0;n<12;n++) {
    float yaw=n*.5f+.02f;
    look(yaw);memcpy(was,pixels,sizeof was);memcpy(wasDepth,depth,sizeof wasDepth);
    look(yaw);look(yaw);assert(stillPass==REUSING);
    assert(!memcmp(was,pixels,sizeof was) && !memcmp(wasDepth,depth,sizeof wasDepth));
    look(yaw+1);start_worker();look(yaw);
    assert(!memcmp(was,pixels,sizeof was) && !memcmp(wasDepth,depth,sizeof wasDepth));
    stop_worker();
  }
  puts("PASS equal pictures from one core, two cores and a resting camera");
}
// A shadow darkens the floor. It must not copy one pixel over four.
static void shadows(void) {
  self()->pos=v(85.5f,18.05f,64.5f);self()->pitch=-.5f;s.tick=2400;
  int kept=0;
  for(int n=0;n<8;n++) {
    look(n*.8f);
    memcpy(was,pixels,sizeof was);
    V f=dir(self()),spot=add(eyes(self()),mul(f,-1.62f/fminf(-.2f,f.y)));
    spot.y=18;
    Lens l=lens(self());
    ground_shadow(&l,spot,.5f);
    for(int y=0;y<SH;y+=2) for(int x=0;x<SW;x+=2) {
      if(was[y][x]==pixels[y][x] || was[y][x+1]==pixels[y][x+1]) continue;
      kept+=was[y][x]!=was[y][x+1] && pixels[y][x]!=pixels[y][x+1];
    }
  }
  assert(kept>40);
  puts("PASS shadows keep the texels beneath them");
}
static void figure(void) {
  int poses=0;
  third=1;
  for(int n=0;n<60;n++) {
    self()->pos=v(85.5f,18.05f,64.5f+n%3);self()->yaw=n*.37f;self()->pitch=-.4f+n*.02f;
    actorStep=n%2 ? 2 : 0;s.outfit[me]=n%8;
    Player cam=*self(),pose=cam;
    if(!shoulder_view(&cam,&pose)) continue;
    poses++;
    for(int k=0;k<2;k++) {
      if(k) start_worker();
      for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) { pixels[y][x]=0;depth[y][x]=farclip; }
      explorer(&cam,&pose,me);
      if(k) { stop_worker();assert(!memcmp(was,pixels,sizeof was) && !memcmp(wasDepth,depth,sizeof wasDepth)); }
      else { memcpy(was,pixels,sizeof was);memcpy(wasDepth,depth,sizeof wasDepth); }
    }
    int drawn=0;
    for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) drawn+=was[y][x]!=0;
    assert(drawn>1000);
  }
  actorStep=0;third=0;s.outfit[me]=0;
  puts("PASS the player drawn by two cores matches one core");
  assert(poses>30);
}
// A long frame draws the texture reach in. Spare time lets it out again.
static void budget(void) {
  assert(crispReach==CRISP_REACH);
  for(int i=0;i<4;i++) { paintBegan=SDL_GetPerformanceCounter()-SDL_GetPerformanceFrequency()/50;crisp_budget(); }
  assert(crispReach==CRISP_LEAST);
  crisp_budget();assert(crispReach==CRISP_LEAST);
  look(.3f);memcpy(was,pixels,sizeof was);
  for(int i=0;i<90;i++) { paintBegan=SDL_GetPerformanceCounter();crisp_budget(); }
  assert(crispReach==CRISP_REACH);
  // Near the limit it holds still instead of swinging to and fro.
  crispReach=8;paintBegan=SDL_GetPerformanceCounter()-(Uint64)(.01295*SDL_GetPerformanceFrequency());crisp_budget();assert(crispReach==8);
  crispReach=CRISP_REACH;
  look(.31f);look(.3f);
  int changed=0;
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) changed+=was[y][x]!=pixels[y][x];
  assert(changed>200 && changed<SW*SH/3);
  puts("PASS texture reach follows the frame budget");
}
int main(void) {
  assert(!SDL_Init(0));
  generate(1701,0);openpage(PLAY);textures();
  views();workers();shadows();figure();budget();
  SDL_Quit();
}
