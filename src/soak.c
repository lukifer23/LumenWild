// Multiple hours of simulation time, starting with new player inventories.
// A separate stream supplies inputs and does not perturb world randomness.
#define main lumenwild_entry
#include "main.c"
#undef main

static int run_slot(const char *base,int id,int mode,D seed) {
  assert(openworld(base,id,mode,seed)==0 && savegame());
  int writes=0, edits=0;
  D r=hash(seed+id);
  for (int i=0;i<108000 && !s.loss;i++) {
    r=1664525u*r+1013904223u;
    Cmd c={.slot=-1,.dz=1,.yaw=.006f+.018f*sinf(i*.013f),
           .pit=.024f*(sinf(i*.041f)-.025f),.bits=SPRINT};
    if (i%300<90) c.bits|=DIG;
    if (i%70<15) c.bits|=JUMP;
    if (i%300>100 && i%29==0) c.bits|=USE;
    if (i%450==0) c.slot=(r>>16)%8;
    if (i%1091==0) c.bits|=ACT;
    if (i%2017==0) c.bits|=PING;
    if (i%5000==0) c.op=RECALL;
    if (i%1800==0 && mode==2) c.bits|=FLY;
    if (down(0)) c=(Cmd){.slot=-1,.op=RESPAWN};
    act_tick(c);
    edits+=nc;
    assert(valid(&s) && !blocked(self()->pos));
    if ((i+1)%3600==0 || s.loss) {
      State before=s;
      D terrain=digest(world,SZ);
      assert(savegame() && openworld(base,id,mode,seed)==1 && !badmain);
      assert(!memcmp(&before,&s,sizeof s) && digest(world,SZ)==terrain);
      writes++;
    }
  }
  assert(s.loss==(mode==3) && writes>0 && edits>0);
  printf("PASS slot %d %s seed %u tick %u edits %d save cycles %d deaths %d\n",
         id,modes[mode],seed,s.tick,edits,writes,self()->deaths);
  closeworld();
  return writes;
}
int main(int argc,char **argv) {
  assert(argc==2 && mkdir(argv[1],0700)==0);
  int total=0;
  for(int i=0;i<SLOTS;i++) total+=run_slot(argv[1],i+1,i%4,i==0 ? 0 : i==1 ? 999999 : hash(i)%1000000);
  for(int i=1;i<=SLOTS;i++) assert(!empty_slot(argv[1],i));
  assert(total==2238);
  printf("PASS %d occupied slots and %d durable checkpoints\n",SLOTS,total);
}
