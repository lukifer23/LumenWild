#define main lumenwild_entry
#include "main.c"
#undef main
static void palette_grid(void) {
  const int items[]={BOARD,LOG,GRASS,LAMP,GLASS,TILES,COPPER,STAR,CHEST,BED,STEPS,BUSH,BEAN,FRUIT,FOOD,ROSE};
  Player *p=self();
  D draws[LEN(items)];
  for(int j=0;j<LEN(items);j++) {
    int k=items[j];
    p->inv[k]=3; p->belt[0]=k;
    p->slot=0;
    char name[24]; snprintf(name,sizeof name,"item%02d",j);
    paint();
    draws[j]=digest((U*)pixels,sizeof pixels);
    for(int t=0;t<j;t++) assert(draws[t]!=draws[j]);
    grab(basepath,name);
    assert(!done);
  }
}
static void speed(void) {
  Player *p=self();
  SDL_Init(SDL_INIT_TIMER);
  for(int quality=0;quality<=1;quality++) {
    handStep=quality ? 1 : 2;
    int items[]={BOARD,GLASS,LAMP,BED,FOOD,CHEST,BEAN,STEPS};
    D guard=0;
    double us=0;
    for(int i=0;i<200;i++) {
      int t=i%LEN(items);
      p->belt[0]=items[t];
      swing=(i%16)*.0625f;
      for (int y=0;y<SH;y++) for(int x=0;x<SW;x++) depth[y][x]=12;
      uint64_t start=SDL_GetPerformanceCounter();
      draw_hand(p);
      us+=(SDL_GetPerformanceCounter()-start)*1e6/SDL_GetPerformanceFrequency();
      int n=0;
      for(int y=0;y<SH;y+=handStep) for(int x=0;x<SW;x+=handStep) {
        if (depth[y][x]<0) n++;
        assert(isfinite(depth[y][x]));
        if (handStep==2 && depth[y][x]<0) {
          assert(pixels[y][x]==pixels[y+1][x] && pixels[y][x]==pixels[y+1][x+1]);
          assert(pixels[y][x]==pixels[y][x+1]);
        }
      }
      assert(n>300 && n<SW*SH/2);
      guard^=pixels[172][229];
    }
    printf("PASS %d pixel step %0.1f us/hand including placement arcs, hash %u\n",handStep,us/200,guard);
  }
  SDL_Quit();
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  strcpy(basepath,argv[1]); textures(); front(); new_mode(1);
  hd=0; self()->pitch=.04f; self()->yaw=.28f; self()->ttl=0;
  palette_grid();
  speed();
}
