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
  if(getenv("LW_OUTCOMES")) {
    assert(openworld(argv[1],7,0,0)==1 && !badmain);
    assert(s.mode==3 && s.seed==seed && s.loss && !s.won && s.tick==3*DAY);
    closeworld();
    assert(openworld(argv[1],8,0,0)==1 && !badmain);
    State won;
    assert(read_slot(prev,&won)==PRIMARY && won.won && !won.p[0].fly);
    assert(s.mode==3 && s.seed==seed && !s.loss && s.won && s.seals==3);
    assert(!s.p[0].inv[CORE] && at(64,18,64)==BEAM && s.p[0].fly && s.tick>won.tick+20);
    closeworld();
    assert(openworld(argv[1],9,0,0)==1 && !badmain);
    assert(s.mode==3 && s.seed==seed && !s.loss && !s.won && !s.days && s.tick>1120);
    closeworld();
    assert(openworld(argv[1],19,0,0)==1 && !badmain);
    State haven;
    assert(read_slot(prev,&haven)==PRIMARY && haven.tick>1120);
    assert(s.mode==1 && s.seed==seed && s.tick>haven.tick+20);
    printf("PASS Islands found slot 10, created Haven in 19 and resumed from %u to %u\n",haven.tick,s.tick);
    closeworld();
    puts("PASS live deadline, separate retry, final core, victory reload and flight");
  }
  puts("PASS four modes, retained loss, same-seed retry and continued victory");
}
