// Follow roads from camp and solve the courts with ordinary movement and use.
// Run with a positive island count to extend the default seed sample.
#define main lumenwild_entry
#include "main.c"
#undef main
int main(int argc,char **argv) {
  int count=argc>1 ? atoi(argv[1]) : 16;
  assert(count>0 && count<=1000000);
  // Regression islands for narrow hillside paths and shrine occupancy.
  int regression[]={924251,667038};
  for(int j=1-LEN(regression);j<=count;j++) {
    int seed=j<=0 ? regression[-j] : (int)(hash(j)%1000000);
    generate(seed,1);
    for(int i=0;i<4;i++) {
      assert(valid(&s) && s.court[i]>=17 && locked_court(i));
      if (i) act_tick((Cmd){.slot=0,.op=RECALL});
      visit_shrine(i);
      assert(boon(i) && s.seals==i+1 && !blocked(self()->pos));
      act_tick((Cmd){.slot=0,.op=RECALL});
      int k=s.parcel[i],x=k%W,z=k/W%W;
      assert(world[k]==PARCEL);
      follow_road(i,z);
      walk_to(x+.5f+(x<64 ? 2 : -2),z+.5f);
      await_ground();
      assert(look_at(center_of(k)).k==k);
      act_tick((Cmd){.slot=0,.bits=USE});
      assert(parcel_count()==i+1 && world[k]==LAMP);
    }
  }
  printf("PASS all four trials and four parcel trails on %d seeded islands plus two regressions\n",count);
}
