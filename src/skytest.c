#define main game_main
#include "main.c"
#undef main
int main(void){
  start_worker(); assert(worker);
  int skipped=0,n=0;
  for(int seed=1;seed<=5;seed++){
    generate(seed*1701,1);
    for(int i=0;i<120;i++){
      int x=rnd()%W,z=rnd()%W;
      V o=v(x+(i%3==0 ? .00001f : .99999f),top(x,z)+(i%8-3)*.67f,z+.5f);
      for(int pass=0;pass<2;pass++){
        if(pass) change(idx(x,32,z),GLASS);
        sky_bounds(o);
        for(int j=0;j<2000;j++){
          V d=v((int)(rnd()%20001)-10000,rnd()%8500,(int)(rnd()%20001)-10000);
          d=mul(d,.0001f);n++;
          if(above_horizon(d)){skipped++;assert(trace(o,d,56,false).k<0);}
        }
        nc=0;
      }
    }
  }
  assert(skipped>0);
  stop_worker();
  printf("PASS %d culled rays among %d across five islands and edits\n",skipped,n);
}
