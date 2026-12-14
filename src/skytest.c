#define main game_main
#include "main.c"
#undef main
static int fast,miss,hits,rays;
static void compare_ray(V o,V d,float far,RayRow row,AirRow *a) {
  Hit h=render_hit(o,d,far,row,a),ref=trace(o,d,far,VISUAL_RAY);
  assert(h.k==ref.k && h.prev==ref.prev && h.side==ref.side && h.t==ref.t);
  if (a->start[sector(d)]>0) {
    fast++;
    if (h.k>=0) hits++;
  }
  if (a->start[sector(d)]>=far || above_horizon(d)) miss++;
  rays++;
}
int main(void) {
  start_worker(); assert(worker);
  for (int seed=1;seed<=5+GEOLOGIES;seed++) {
    generate(seed*1701,1);
    if (seed>5) assert(expand_world(seed-5,0));
    for (int i=0;i<120;i++) {
      int x=rnd()%W,z=rnd()%W;
      V o=v(x+(i%3==0 ? .00001f : .99999f),top(x,z)+(i%8-3)*.67f,z+.5f);
      for (int pass=0;pass<3;pass++) {
        if (pass==1) assert(change(idx(x,32,z),GLASS));
        if (pass==2) o.y=34+rnd()%14;
        sky_bounds(o);
        for (int j=0;j<32;j++) {
          float y=j<3 ? (j-1)*1.e-8f : ((int)(rnd()%24001)-12000)*.0001f;
          float far=(int[]){10,16,21,24,26,36,56}[j%7];
          RayRow row=ray_row(o,y);
          float minSpeed=j%4==0 ? 0 : (rnd()%125)*.01f;
          AirRow a=clear_air(o,row,far,minSpeed);
          for (int r=0;r<64;r++) {
            float x=((int)(rnd()%28001)-14000)*.0001f;
            float z=((int)(rnd()%28001)-14000)*.0001f;
            if (r==0) x=z=0;
            if (r<5) x=r%2 ? z : -z;
            if (r==5) z=0;
            if (r==6) x=0;
            if (fabsf(x)<minSpeed && fabsf(z)<minSpeed) x=minSpeed;
            compare_ray(o,v(x,y,z),far,row,&a);
          }
        }
        nc=0;
      }
    }
  }
  assert(miss>10000 && fast>miss/4 && hits>5000);
  stop_worker();
  printf("PASS %d identical terrain rays including %d sky, %d fast starts and %d accelerated hits\n",
         rays,miss,fast,hits);
}
