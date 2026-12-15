// Exercise the actual worker and the contiguous encoder against one another.
// Both remain in production. Only the private writer may retain packed pages.
#define main lumenwild_entry
#include "main.c"
#undef main

static int equal_stream(void) {
  int n=checkpoint_bytes(packet,&s,world);
  int m=encode_checkpoint(writer.bytes,&s,writer.blocks,pack_pages);
  assert(n==m && !memcmp(packet,writer.bytes,n));
  return n;
}
static void stage_compare(int expected) {
  stage_world();
  assert(writer.stagedBytes==expected);
  equal_stream();
}
static void boundaries(void) {
  for(int wide=0;wide<=1;wide++) {
    generate(42,0);
    if (wide) assert(expand_world(3,0));
    memset(world,AIR,SZ);
    stage_compare(SZ);
    stage_compare(0);
    for (int i=0;i<SZ;i+=SAVE_PAGE) {
      // A run crossing the boundary must be merged even when the
      // middle page had to keep raw data for the rest of its voxels.
      int j=i/SAVE_PAGE,edge=1+hash(j)%511;
      if(j%3==0) for (int k=edge;k<SAVE_PAGE-edge;k++) world[i+k]=k%2 ? ROCK : GRASS;
      if(j%3==1) for (int k=edge;k<SAVE_PAGE-edge;k++) world[i+k]=hash(k+j)%12;
    }
    memset(unstaged,1,sizeof unstaged);
    stage_compare(SZ);
    prime_world();
    stage_compare(0);
    assert(!writer.length[0] && writer.length[2]);
    for(int j=0;j<8;j++) {
      int k=SAVE_PAGE*(1+j*9);
      memset(world+k-SAVE_PAGE,j%2 ? ROSE : AIR,SAVE_PAGE);
      memset(world+k,j%2 ? ROSE : AIR,SAVE_PAGE);
      unstaged[k/SAVE_PAGE-1]=unstaged[k/SAVE_PAGE]=1;
      stage_compare(2*SAVE_PAGE);
    }
    // Worst case (twice the input), then a single run from start to end.
    for (int k=0;k<SZ;k++) world[k]=k%2;
    checkpoint_bytes(packet,&s,world);
    prime_world();
    assert(equal_stream()>2*SZ);
    memset(world,BOARD,SZ);
    checkpoint_bytes(packet,&s,world);
    prime_world();
    stage_compare(0);
    for(int j=0;j<8;j++) {
      int k=(j+5)*SAVE_PAGE+1-j;
      world[k]=ICE;
      refresh_column(k);
      stage_compare(SAVE_PAGE);
    }
  }
  puts("PASS canonical byte streams across short, split, 255, multi-page and raw runs at both world sizes");
}

static void check_disk(int n) {
  FILE *f=fopen(savefile,"rb");
  assert(f);
  assert(fread(writer.bytes,1,n,f)==(size_t)n && fgetc(f)==EOF && !ferror(f));
  assert(!fclose(f) && !memcmp(packet,writer.bytes,n));
}
static void retry_pair(int slot,int wide) {
  assert(!openworld(basepath,slot,0,7801+slot));
  if (wide) assert(expand_world(2,0));
  assert(savegame());
  int n=checkpoint_bytes(packet,&s,world);
  check_disk(n);
  int k=idx(W-6,42,W-1);
  nc=0;
  assert(change(k,BRICK));
  char path[680];
  snprintf(path,sizeof path,"%s.new",savefile);
  assert(!mkdir(path,0700));
  assert(begin_autosave() && writer.stagedBytes==SAVE_PAGE);
  assert(finish_write(true)<0 && dirty && diskFault);
  check_disk(n);
  assert(!rmdir(path));
  requested[1]=36;
  n=checkpoint_bytes(packet,&s,world);
  assert(begin_autosave() && !writer.stagedBytes);
  // The first snapshot must survive a paused edit with no tick change.
  assert(change(k,LAMP));
  requested[1]=37;
  assert(finish_write(true)>0 && dirty && !diskFault && stamp.ack[1]==36);
  check_disk(n);
  assert(begin_autosave() && writer.stagedBytes==SAVE_PAGE);
  assert(finish_write(true)>0 && !dirty && stamp.ack[1]==37);
  check_disk(checkpoint_bytes(packet,&s,world));
  assert(openworld(basepath,slot,0,0)==1 && world[k]==LAMP);
  s.tick++;
  n=checkpoint_bytes(packet,&s,world);
  assert(begin_autosave() && writer.stagedBytes==0);
  dirty=true;
  self()->inv[BOARD]++;
  assert(finish_write(true)>0 && dirty);
  check_disk(n);
  assert(savegame());
  check_disk(checkpoint_bytes(packet,&s,world));
  closeworld();
}
static int cmp_ticks(const void *a,const void *b) {
  Uint64 l=*(const Uint64 *)a,r=*(const Uint64 *)b;
  return (l>r)-(l<r);
}
static void timings(int wide) {
  generate(1701,0);
  if (wide) assert(expand_world(1,0));
  checkpoint_bytes(packet,&s,world);
  prime_world();
  enum { ROUNDS=17 };
  Uint64 full[ROUNDS],warm[ROUNDS],sparse[ROUNDS],prime[ROUNDS];
  int n=0;
  for(int i=0;i<ROUNDS;i++) {
    s.tick++;
    Uint64 start=SDL_GetPerformanceCounter();
    n=checkpoint_bytes(packet,&s,world);
    Uint64 packed=SDL_GetPerformanceCounter();
    stage_world();
    assert(!writer.stagedBytes && encode_checkpoint(writer.bytes,&s,writer.blocks,pack_pages)==n);
    Uint64 end=SDL_GetPerformanceCounter();
    assert(!memcmp(packet,writer.bytes,n));
    int k=idx(38+i,34,27);
    world[k]=LAMP;
    refresh_column(k);
    Uint64 edit=SDL_GetPerformanceCounter();
    stage_world();
    int m=encode_checkpoint(writer.bytes,&s,writer.blocks,pack_pages);
    Uint64 after=SDL_GetPerformanceCounter();
    assert(writer.stagedBytes==SAVE_PAGE && checkpoint_bytes(packet,&s,world)==m && !memcmp(packet,writer.bytes,m));
    Uint64 load=SDL_GetPerformanceCounter();
    prime_world();
    prime[i]=SDL_GetPerformanceCounter()-load;
    full[i]=packed-start;
    warm[i]=end-packed;
    sparse[i]=after-edit;
  }
  double us=1.e6/SDL_GetPerformanceFrequency();
  Uint64 *series[]={full,warm,sparse,prime};
  for (int i=0;i<LEN(series);i++) qsort(series[i],ROUNDS,sizeof *full,cmp_ticks);
  printf("save %d %d bytes %d trials median us full %.0f warm %.0f edit %.0f prime %.0f\n",
         W,n,ROUNDS,us*full[8],us*warm[8],us*sparse[8],us*prime[8]);
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  timings(0);
  timings(1);
  if(!getenv("LW_TIMING_ONLY")) boundaries();
  retry_pair(1,0);
  retry_pair(2,1);
  puts("PASS retry from retained image, same-tick block and pack edits, live guest requests and reopen");
}
