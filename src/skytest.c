#define main game_main
#include "main.c"
#undef main
static int fast,miss,hits,rays,shortened;
static void compare_ray(V o,V d,float far,RayRow row,AirRow *a) {
  const float *roof=sky_limits(d.y,fmaxf(fabsf(d.x),fabsf(d.z)));
  Hit h=render_hit(o,d,far,row,a,roof),ref=trace(o,d,far,VISUAL_RAY);
  assert(h.k==picture_index(ref.k) && h.prev==picture_index(ref.prev) && h.side==ref.side && h.t==ref.t);
  if (a->start[sector(d)]>0) {
    fast++;
    if (h.k>=0) hits++;
  }
  if (a->start[sector(d)]>=far || (roof && above_horizon(d,sector(d)))) miss++;
  else if (roof && roof[sector(d)]*row.b<far) shortened++;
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
        Hit h=sight_line(o,d,56,ray_row(o,dy),0,56),ref=trace(o,d,56,VISUAL_RAY);
        assert(h.k==picture_index(ref.k) && h.prev==picture_index(ref.prev) &&
               h.side==ref.side && h.t==ref.t);
      }
    }
  }
  puts("PASS six borders, signed zero, corner ties, changing sizes and independent save and display edits");
}
// Independent direct walk from every source to all affected vertices.
// Check the actual values, including the last vertices at x/z==W and y==H.
static void lamp_reference(void) {
  static U direct[H+1][WIDE_SIDE+1][WIDE_SIDE+1];
  memset(direct,DARK_CORNER,sizeof direct);
  prepare_landscape();
  int groups=0;
  for(int y=0;y<H;y++) for(int z=0;z<W;z++) for(int x=0;x<W;x++) {
    if(x%8==0 && lampBits[y][z][x/8+1]) groups++;
    if(!(optics[at(x,y,z)]&LIGHT_SOURCE)) continue;
    for(int j=max(y-7,0);j<=min(y+8,H);j++)
      for(int k=max(z-7,0);k<=min(z+8,W);k++)
        for(int i=max(x-7,0);i<=min(x+8,W);i++) {
          V d=v(i-x-.5f,j-y-.5f,k-z-.5f);
          direct[j][k][i]=min(direct[j][k][i],(int)dot(d,d));
        }
  }
  assert(groups==lampGroups);
  for(int y=0;y<=H;y++) for(int z=0;z<=W;z++)
    assert(!memcmp(direct[y][z],lampCorners[y][z],W+1));
}
static void stationary_lights(void) {
  for(int large=0;large<=1;large++) {
    generate_world(1701,1,true);
    if(large) assert(expand_world(6,0));
    lamp_reference();
    for(int i=0;i<8;i++) put(i%2 ? W-1 : 0,i&2 ? H-1 : 0,i&4 ? W-1 : 0,LAMP);
    for(int i=0;i<104;i++)
      put(W-16+i%13,35+i/13,8,LAMP);
    for(int j=0;j<64;j++)
      put(W/2+j%2-1,28+j%8,W/2-32+j,(j%3) ? BEAM : SUNLIT);
    stage_world();
    lamp_reference();
    for(int i=0;i<8;i++) put(i%2 ? W-1 : 0,i&2 ? H-1 : 0,i&4 ? W-1 : 0,ROCK);
    for(int i=0;i<104;i+=2) put(W-16+i%13,35+i/13,8,AIR);
    for(int j=0;j<64;j++) put(W/2+j%2-1,28+j%8,W/2-32+j,GLASS);
    lamp_reference();
    for(int j=0;j<4096;j++) put(hash(j)%W,hash(j+17)%H,hash(j+419)%W,LAMP);
    lamp_reference();
  }
  generate(1701,1);
  memset(world,AIR,SZ);
  put(64,25,71,LAMP);refresh_sky();
  lamp_reference();
  for(int side=0;side<3;side++) for(int i=0;i<12000;i++) {
    V q=v(58+(i*13%212)*.0625f,19+(i*59%213)*.0625f,65+(i*29%218)*.0625f);
    if(side==0) q.x=roundf(q.x);
    if(side==1) q.y=roundf(q.y);
    if(side==2) q.z=roundf(q.z);
    V d=add(q,v(-64.5f,-25.5f,-71.5f));
    int ref=max(40,290-(int)(9*dot(d,d)));
    assert(surface_light(40,q,side)==ref);
  }
  put(64,25,71,AIR);
  lamp_reference();
  assert(!lampGroups);
  puts("PASS nearest lamp at every corner, both world sizes, seams, dense walls, edited rows, last removal and 36000 isolated samples");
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
// With a steady view the geometry may be shared between scans. Compare
// against a fresh trace under changed lighting, aim, weather and water.
static void shade_again(Player *p) {
  collect_lights(p);
  draw_rows(p);
  assert(stillPass==REUSING);
  D rgb=digest((const U *)pixels,sizeof pixels),z=digest((const U *)depth,sizeof depth);
  stillPass=TRACING;
  draw_rows(p);
  assert(stillPass==STORING);
  assert(rgb==digest((const U *)pixels,sizeof pixels) && z==digest((const U *)depth,sizeof depth));
}
static void changed_view(Player *p) {
  collect_lights(p);
  draw_rows(p);
  assert(stillPass==TRACING);
  D rgb=digest((const U *)pixels,sizeof pixels),z=digest((const U *)depth,sizeof depth);
  draw_rows(p);
  assert(stillPass==STORING);
  assert(rgb==digest((const U *)pixels,sizeof pixels) && z==digest((const U *)depth,sizeof depth));
  shade_again(p);
}
static void still_views(void) {
  textures();
  for(int large=0;large<2;large++) {
    generate(1701,1);
    if (large) assert(expand_world(1,0));
    Player *p=self();
    s.tick=2000;
    p->pos=v(64.5f,18,65.5f);p->yaw=PI;p->pitch=-.32f;
    for(hd=0;hd<=1;hd++) {
      set_projection(195);
      changed_view(p);
      s.tick=DAY*3/4;shade_again(p);
      s.fitted[0]=HEADLAMP;shade_again(p);
      nc=0;
      int roof=idx(64,24,68),k=idx(64,18,68);
      assert(change(roof,ROCK));
      changed_view(p);
      D before=skyRevision;
      assert(change(k,GLASS) && before==skyRevision);
      changed_view(p);
      p->aim=k;p->mine=12;shade_again(p);
      p->mine=0;
      assert(change(k,AIR) && before==skyRevision);
      changed_view(p);
      assert(change(roof,AIR));
      changed_view(p);
      farclip=56;changed_view(p);
      s.tick=200;changed_view(p);
      s.tick=rain_start()+350;changed_view(p);
      s.tick=2145;changed_view(p);
      p->yaw=nextafterf(p->yaw,10);changed_view(p);
      p->pitch+=.019f;changed_view(p);
      set_projection(97);changed_view(p);
      set_projection(280);changed_view(p);
      p->pos=v(64.5f,13,85.5f);changed_view(p);
      assert(get(eyes(p))==SEA);
      s.tick+=122;shade_again(p);
      p->pos=v(64.5f,37,80.5f);changed_view(p);
      p->pitch=-.49f;changed_view(p);
      s.tick+=14;shade_again(p);
      s.tick=2000;farclip=36;s.fitted[0]=0;
      p->pos=v(64.5f,18,65.5f);p->yaw=PI;p->pitch=-.32f;
    }
  }
  hd=0;set_projection(195);
  puts("PASS steady views match full color and depth, lamps, glass beneath a roof, wave motion, mining, weather, turns, detail and zoom");
}
// Reference scan conversion of a single overlapping layer. The two
// render paths must agree even on screen edges and exact depth ties.
static void check_faces(void) {
  static float nearest[SH/2][SW/2];
  static D ink[SH/2][SW/2];
  memset(stampZ,0,sizeof stampZ);
  memset(stampInk,0,sizeof stampInk);
  for(int i=0;i<2048;i++) {
    float dx=1+hash(i+173)%91,ey=1+hash(i+457)%97;
    float dy=hash(i+77)%77-38.f,ex=hash(i+64)%67-33.f;
    float area=dx*ey-dy*ex;
    if (area<1.f) continue;
    int x0=hash(i+98)%SW,y0=hash(i+5)%SH;
    int x1=min(SW-1,x0+105),y1=min(SH-1,y0+115);
    Vertex a={x0+1.f+(i&1)*.81f,y0+.5f*(i%9),.2f+i*.001f};
    float du=(i%5-2)*.03f/area,dw=(i%7-3)*.04f/area;
    D code=hash(i);
    ghost_face(a,dx,dy,ex,ey,area,du,dw,x0,y0,x1,y1,code);
    x0&=~1;
    for(int y=y0&~1;y<=y1;y+=2) {
      float u=(x0+1-a.x)*ey-(y+1-a.y)*ex,w=(y+1-a.y)*dx-(x0+1-a.x)*dy;
      for(int x=x0;x<=x1;x+=2,u+=2*ey,w-=2*dy) {
        if (u<0 || w<0 || u+w>area) continue;
        float iz=a.iz+du*u+dw*w;
        if (iz>nearest[y/2][x/2]) {
          nearest[y/2][x/2]=iz;
          ink[y/2][x/2]=code;
        }
      }
    }
    for(int y=y0&~7;y<=y1+7 && y<SH;y+=2) for(int x=x0;x<=x1;x+=2) {
      assert(stampZ[y/8][x/2][(y/2)&3]==nearest[y/2][x/2]);
      assert(stampInk[y/8][x/2][(y/2)&3]==ink[y/2][x/2]);
    }
  }
  puts("PASS four-row preview matches scalar color and inverse depth on clipped triangles");
}
// The ghost's outline can cross the split twice in one block. Paint
// through an irregular mix of near and distant surfaces. The parallel
// pass must reproduce every color and depth, including denial tints.
static void check_drafts(void) {
  generate(405,1);
  static D base[SH][SW],serial[SH][SW];
  static float fog[SH][SW],visible[SH][SW];
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) {
    D h=hash(x+SW*y);
    base[y][x]=h&0xffffff;
    fog[y][x]=.16f+(h%5741)*.002f;
  }
  Plan r={0};
  for(int y=0;y<3;y++) for(int z=0;z<4;z++) for(int x=0;x<5;x++) {
    r.cells[r.n]=idx(62+x,18+y,60+z);
    r.blocks[r.n++]=x==2 && y==1 ? GLASS : z&1 ? BRICK : BOARD;
  }
  int overlap=0,directions=0;
  for(int i=0;i<192;i++) {
    int pivot=r.cells[i%r.n];
    float a=(i%48)*(2*PI/48),d=.9f+i%17*.41f;
    set_projection((float[]){97,123,168,195}[i/48]);
    Player p={.pos={64.5f+sinf(a)*d,17.997f+sinf(2*a)*2,62+cosf(a)*d},.yaw=-a,.pitch=(i%9-4)*.106f};
    Lens l=lens(&p);
    r.error=i%3==1 ? "OCCUPIED" : NULL;
    for(int pass=0;pass<2;pass++) {
      memcpy(pixels,base,sizeof pixels);
      memcpy(depth,fog,sizeof depth);
      if (!pass) {
        ghost_rows(l,&r,pivot,0,SH,NULL);
        V q=v(pivot%W,pivot/(W*W),pivot/W%W);
        outline_box(l,q,q,r.error ? PINK : GOLD);
        memcpy(serial,pixels,sizeof pixels);
        memcpy(visible,depth,sizeof depth);
        int line=ghost_split(l,&r);
        assert(line>=8 && line<=SH-8 && !(line&7));
        for(int x=0;x<SW;x+=2) {
          bool a=depth[line-2][x]!=fog[line-2][x],b=depth[line][x]!=fog[line][x];
          if (a!=b) { overlap++; directions|=1<<a; }
        }
      } else {
        ghost_build(l,&r,pivot);
        assert(!memcmp(serial,pixels,sizeof pixels) && !memcmp(visible,depth,sizeof depth));
      }
    }
  }
  assert(overlap>900 && directions==3);
  set_projection(195);
  printf("PASS 192 draft views, exact color and depth across %d outline crossings\n",overlap);
}
int main(void) {
  compare_light();
  stationary_lights();
  check_border();
  still_views();
  start_worker(); assert(worker);
  check_faces();
  check_drafts();
  still_views();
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
  assert(shortened>5000);
  printf("PASS %d upward rays ending above the last reachable roof\n",shortened);
  printf("PASS %d identical terrain rays including %d sky, %d fast starts and %d accelerated hits\n",
         rays,miss,fast,hits);
}
