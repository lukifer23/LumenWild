// Random buttons, damaged saves and garbled co-op updates, built with the
// memory checks on. Each part has a fixed seed, so a failure repeats.
#define main lumenwild_entry
#include "main.c"
#undef main
static D seedling=1701;
static D roll(void) {
  seedling^=seedling<<13;seedling^=seedling>>17;seedling^=seedling<<5;
  return seedling;
}
static void quiet(void) { memset(in,0,sizeof in);for(int i=0;i<N;i++) in[i].slot=-1; }
static void islands(const char *base) {
  for(int i=1;i<=3;i++) {
    newLayout=i==3 ? 2 : 0;
    assert(openworld(base,i,i-1,1700+i)==0 && savegame());
    for(int k=0;k<30;k++) { quiet();step();nc=0; }
    assert(savegame());
    closeworld();
  }
  newLayout=0;
}
// Pages which belong to an object are opened the way the game opens them.
static void visit(int g) {
  if(g==STUDIO || g==CREW || g==CONNECT || g==WAITING || g==LOST_LINK) return;
  if((g==PORT_LOG || g==CROSSINGS) && !s.far.layout) return;
  if(g==COVE_LOG) { open_covelog(roll()%COVES,-1);return; }
  openpage(g);
}
static void mash(const char *base) {
  strcpy(basepath,base);front();
  bool seen[KEEPER_PAGE+1]={0};
  int pages=0,played=0;
  for(int n=0;n<9000;n++) {
    if(done) { done=0;front(); }
    if(page==TITLE && roll()%3==0) { slot=1+roll()%3;if(openworld(base,slot,0,1)==1) openpage(PLAY); }
    else if(page!=TITLE && played && roll()%25==0) visit(roll()%(KEEPER_PAGE+1));
    int b=roll()%15;
    if(b==5) b=0;
    if(page==CREW || page==CONNECT || page==WAITING || page==LOST_LINK) b=1;
    if(!seen[page]) { seen[page]=true;pages++; }
    if(page==PLAY && roll()%4) {
      for(int k=1+roll()%8;k>0;k--) {
        quiet();
        Cmd *c=in+me;
        c->bits=roll()&(JUMP|DOWN|SPRINT|DIG|USE|ACT|WINDSTEP);
        c->dx=(int)(roll()%3)-1;c->dz=roll()%5>0;
        c->yaw=((int)(roll()%200)-100)*.004f;c->pit=((int)(roll()%200)-100)*.002f;
        if(roll()%9==0) c->slot=roll()%8;
        if(builder.on || draftMode) c->bits&=~(USE|DIG);
        step();nc=0;played++;
        assert(valid(&s));
      }
    } else if(roll()%12==0) trigger_edge(roll()%2);
    else button(b);
    if(n%16==0 && played) for(int k=0;k<40;k++) {
      int x=roll()%W,y=roll()%H,z=roll()%W;
      assert(open_sky(x,y,z)==outdoors(idx(x,y,z)));
    }
    freeze=0;
    if(down(me) && roll()%3==0) command(self(),RESPAWN,0);
    if(roll()%3==0) paint();
  }
  closeworld();front();
  assert(pages>35 && played>5000);
  printf("PASS 9000 random presses over %d pages and %d ticks leave every island valid\n",pages,played);
}
static U whole[1<<23],now[1<<23];
static size_t slurp(const char *name,U *to) {
  FILE *f=fopen(name,"rb");
  assert(f);
  size_t n=fread(to,1,sizeof whole,f);
  fclose(f);
  return n;
}
static void rot(const char *base) {
  char from[652],to[652],folder[640];
  snprintf(folder,sizeof folder,"%s/rot",base);assert(!mkdir(folder,0700));
  snprintf(from,sizeof from,"%s/isle1.lw",base);snprintf(to,sizeof to,"%s/isle1.lw",folder);
  size_t n=slurp(from,whole);
  for(int k=0;k<250;k++) {
    U *copy=now;
    memcpy(copy,whole,n);
    size_t size=n;
    if(k && k%3==0) size=roll()%n;
    else if(k) for(int j=1+roll()%6;j>0;j--) copy[roll()%(k%2 ? min((int)n,4096) : (int)n)]^=1<<roll()%8;
    bool same=size==n && !memcmp(copy,whole,n);
    FILE *f=fopen(to,"wb");
    assert(f && fwrite(copy,1,size,f)==size && !fclose(f));
    D sum=digest(copy,size);
    assert((openworld(folder,1,0,1)==1)==same);
    closeworld();
    if(!same) { size_t left=slurp(to,now);assert(left==size && digest(now,left)==sum); }
  }
  puts("PASS an intact save opens, 249 damaged ones are refused and left as they were");
}
static void garble(const char *base) {
  static U good[CAP],bad[CAP];
  assert(openworld(base,2,0,1)==1);
  openpage(PLAY);me=0;nc=0;
  s.p[0].mine=INT_MAX;s.p[0].cool=-9;
  encode_tick();
  Head h;
  memcpy(&h,packet,16);memcpy(good,packet+16,h.len);
  s.p[0].mine=s.p[0].cool=0;
  State keep=s;
  client=1;joined=1;
  Peer host={0};
  host.fd=-1;
  assert(handle(&host,3,good,h.len) && s.p[0].mine==999 && !s.p[0].cool);
  paint();
  int taken=0;
  for(int k=0;k<6000;k++) {
    s=keep;
    memcpy(bad,good,h.len);
    int n=h.len;
    if(k%3==0) n=roll()%(h.len+1);
    else for(int j=1+roll()%6;j>0;j--) bad[roll()%h.len]=roll();
    if(handle(&host,3,bad,n)) { assert(valid(&s));if(taken++%8==0) paint(); }
  }
  s=keep;client=joined=0;
  closeworld();
  printf("PASS 6000 garbled updates, %d accepted, none harmful\n",taken);
}
int main(int argc,char **argv) {
  assert(argc==2 && !mkdir(argv[1],0700) && !SDL_Init(0));
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();
  islands(argv[1]);rot(argv[1]);garble(argv[1]);mash(argv[1]);
}
