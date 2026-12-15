#define main game_main
#include "main.c"
#undef main
static int fast,miss,hits,rays;
static void compare_ray(V o,V d,float far,RayRow row,AirRow *a) {
  Hit h=render_hit(o,d,far,row,a),ref=trace(o,d,far,VISUAL_RAY);
  assert(h.k==picture_index(ref.k) && h.prev==picture_index(ref.prev) && h.side==ref.side && h.t==ref.t);
  if (a->start[sector(d)]>0) {
    fast++;
    if (h.k>=0) hits++;
  }
  if (a->start[sector(d)]>=far || above_horizon(d)) miss++;
  rays++;
}
// The visual grid owns a sentinel on all six sides. Cross the wide-map
// seam in both directions, switch worlds and edit before/after staging.
static void check_border(void) {
  for (int pass=0;pass<3;pass++) {
    generate(129+pass,1);
    if(pass==1) assert(expand_world(6,0));
    prepare_landscape();
    for (int y=-1;y<=H;y++) for(int z=-1;z<=W;z++) for(int x=-1;x<=W;x++) {
      int k=picture_cell(x,y,z);
      assert(renderGrid[k]==(inside(x,y,z) ? world[idx(x,y,z)] : OUTSIDE));
    }
    int cut=W/2;
    for(int m=0;m<6;m++) {
      int x=m%2 ? cut : cut-1;
      int k=idx(x,28,0);
      int a=((int[]){SEA,GLASS,SPROUT,OPEN_DOOR,ROCK,AIR})[m];
      nc=0;
      assert(change(k,a));
      if(m%2) stage_world();
      prepare_landscape();
      assert(renderGrid[picture_index(k)]==a);
      if(!(m%2)) assert(unstaged[k/SAVE_PAGE]);
    }
    for(int end=0;end<8;end++) {
      int x=end&1 ? W-1 : 0,y=end&2 ? H-1 : 0,z=end&4 ? W-1 : 0;
      put(x,y,z,AIR);
      prepare_landscape();
      V o=v(x?x+.99997f:-0.f,y?y+.99997f:-0.f,z?z+.99997f:-0.f);
      for(int dx=-1;dx<=1;dx++) for(int dy=-1;dy<=1;dy++) for(int dz=-1;dz<=1;dz++) {
        V d=v(dx,dy,dz);
        Hit h=sight_line(o,d,56,ray_row(o,dy),0),ref=trace(o,d,56,VISUAL_RAY);
        assert(h.k==picture_index(ref.k) && h.prev==picture_index(ref.prev) &&
               h.side==ref.side && h.t==ref.t);
      }
    }
  }
  puts("PASS six borders, signed zero, corner ties, changing sizes and independent save and display edits");
}
static void compare_light(void) {
  for (lightCount=0;lightCount<=LEN(lights);lightCount++) {
    for (int i=0;i<lightCount;i++) lights[i]=v(1.5f+i*.4f,18.5f+i%3,66.5f+i%7);
    align_lights();
    for (int n=0;n<32000;n++) {
      V pt=v((n*17%911)*.011f,16+(n*47%191)*.029f,61+(n*83%997)*.016f);
      int base=54+n%163,ref=base;
      for(int i=0;i<lightCount;i++) {
        V q=add(pt,mul(lights[i],-1));
        ref=max(ref,290-(int)(dot(q,q)*9));
      }
      assert(local_light(base,pt,lightCount)==ref);
    }
  }
  lightCount=0;
  puts("PASS 544000 reference lighting samples at every emitter count");
}
int main(void) {
  compare_light();
  check_border();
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
        prepare_landscape();
        // Alternate between both bounds at a fixed position, including
        // switching back to the standard lens after the wide survey.
        bool wide=(i+pass)%2;
        set_projection(wide ? 97 : 195);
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
            if (wide) { x*=1.635f; z*=1.635f; }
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
