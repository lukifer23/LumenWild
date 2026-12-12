// Inspect both generations of the saved worlds after a normal --play run.
#define main lumenwild_entry
#include "main.c"
#undef main
int main(int argc,char **argv) {
  assert(argc==2);
  setvbuf(stdout,NULL,_IONBF,0);
  D seed=0;
  for(int i=1;i<=6;i++) {
    assert(openworld(argv[1],i,0,0)==1 && !badmain);
    assert(s.mode==min(i-1,3));
    printf("Slot %d mode %d seed %u tick %u day %d won %d loss %d\n",
           i,s.mode,s.seed,s.tick,s.days+1,s.won,s.loss);
    assert(!!s.loss==(i==4) && !!s.won==(i==5));
    if(i==4) {
      seed=s.seed;
      assert(s.tick==3*DAY);
    } else if(i==6) {
      assert(s.seed==seed && !s.days && s.tick>1120);
    } else {
      State prior;
      assert(read_slot(prev,&prior)==1 && prior.seed==s.seed);
      assert(s.tick>prior.tick+20);
      if(i==5) assert(s.seed==seed && s.days>=3 && prior.won && s.seals==3);
      else assert(s.p[0].inv[BOARD]==(i==3 ? 99 : 15) && at(64,18,68)==BOARD);
    }
    closeworld();
  }
  puts("PASS four modes, retained loss, same-seed retry and continued victory");
}
