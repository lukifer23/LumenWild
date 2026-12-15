// Real map edits, clocked automation and checkpoints. Each test platform
// is a temporary build over a generated island and all save slots are private.
#define LW_LIGHT_REFERENCE
#define main lumenwild_entry
#include "main.c"
#undef main

static const int deckY=31;
static int bay(int x,int z) { return idx(64+x,deckY,64+z); }
static void empty_bay(void) {
  for(int x=24;x<=104;x++) for(int z=24;z<=104;z++) {
    put(x,deckY-1,z,ROCK);
    for(int y=deckY;y<=deckY+6;y++) put(x,y,z,AIR);
  }
  refresh_sky();
  Player *p=self();
  p->pos=v(64.5f,deckY,69.5f);
  p->ground=1;p->yaw=0;p->pitch=-atan2f(1.57f,5.f);
  p->slot=0;p->belt[0]=BOARD;
  for(int i=1;i<ITEMS;i++) p->inv[i]=60;
  nc=0;
}
static void platform(void) {
  generate(7604,1);
  empty_bay();
  for(int i=0;i<N;i++) in[i]=(Cmd){.slot=-1};
}
static int part_at(int type) {
  for(int i=0;i<lightGrid.count;i++) if(world[lightGrid.cells[i]]==type) return lightGrid.cells[i];
  return -1;
}
static void light_graph(void) {
  for(int d=0;d<4;d++) {
    platform();
    int from=bay(0,0),stride=glowX[d]+glowZ[d]*W;
    int end=from+stride*LIGHT_SPAN;
    assert(change(from,SUN_N+d) && change(end,SENSOR));
    assert(change(from+stride*3,GLASS));
    assert(change(from+stride*7,SEA));
    assert(lit_part(end) && lightGrid.distance[light_slot(from)]==47);
    assert(change(end,AIR) && change(end+stride,SENSOR));
    assert(!lit_part(end+stride) && lightGrid.distance[light_slot(from)]==49);
    assert(change(end,BEND_N+d) && lit_part(end+stride));
    assert(change(from+stride*8,ROCK) && !lit_part(end+stride));
    assert(lightGrid.distance[light_slot(from)]==15);
    assert(change(from+stride*8,AIR) && lit_part(end+stride));
    assert(change(end,AIR));
    assert(!lit_part(end+stride));
    // An emitter at the edge of the island cannot wrap to another row.
    int x=d==1 ? W-1 : d==3 ? 0 : 64,z=d==0 ? 0 : d==2 ? W-1 : 64;
    int edge=idx(x,37,z);
    assert(change(edge,SUN_N+d));
    trace_lights();
    assert(lightGrid.distance[light_slot(edge)]==0);
  }
  platform();
  for(int j=0;j<4;j++) assert(change(bay(j==1 || j==2 ? 5 : 0,j>1 ? 5 : 0),face_light(BEND_E,j)));
  int first=bay(0,0),last=bay(0,5);
  assert(!lit_part(first));
  assert(change(first-3,SUN_E) && change(last-3,SUN_E));
  assert(lit_part(first) && lit_part(last));
  assert(change(first-3,AIR) && lit_part(first));
  assert(change(last-3,AIR) && !lit_part(first) && !lit_part(last));
  puts("PASS four axes, glass, water, solid cutoff, edges, distance, relay, two lamps and dark cycles");
}
static void door_contact(void) {
  platform();
  Player *p=self();
  Hit ground=aim(p);
  assert(ground.prev==bay(0,0));
  build_or_use(p,ground,SUN_ARCH,0);
  int prismK=part_at(BEND_N),sensor=part_at(SENSOR),doorK=sensor-W*W*2;
  assert(prismK==bay(-2,0)+2*W*W && doorK==bay(0,0));
  assert(lit_part(prismK) && !lit_part(sensor));
  assert(world[doorK]==DOOR && world[doorK+W*W]==DOOR_TOP);
  Hit h={.k=prismK,.prev=prismK+W,.t=4};
  D quote=use_quote(p,h);
  use(p,h);
  assert(quote && use_quote(p,h)!=quote);
  assert(!check_use(p,h,(Cmd){.bits=USE|QUOTED_USE,.surface=quote}));
  assert(world[prismK]==BEND_E && lit_part(sensor));
  nc=LEN(changes)-2;
  drive_receivers();
  assert(world[sensor]==SENSOR && world[doorK]==DOOR && nc==LEN(changes)-2);
  nc=0;drive_receivers();
  assert(nc==3 && world[doorK]==OPEN_DOOR && world[doorK+W*W]==OPEN_TOP);
  assert(light_control(doorK) && light_control(doorK+W*W));
  use(p,(Hit){.k=doorK});
  assert(world[doorK]==OPEN_DOOR && strstr(p->note,"POWERED"));
  V doorway=v(64.5f,deckY,64.5f);
  assert(!blocked(doorway));
  V stand=p->pos;
  V wild=s.crit[1].pos;
  for(int id=0;id<3;id++) {
    if(id==0) p->pos=doorway;
    if(id==1) { s.p[1].active=1;s.p[1].pos=doorway; }
    if(id==2) s.crit[1].pos=doorway;
    assert(change(prismK,BEND_W));
    drive_receivers();
    assert(world[sensor]==SENSOR_WAIT && world[doorK]==OPEN_DOOR && !blocked(doorway));
    p->pos=stand;
    s.p[1].active=0;
    s.crit[1].pos=wild;
    nc=0;drive_receivers();
    assert(world[sensor]==SENSOR && world[doorK]==DOOR && world[doorK+W*W]==DOOR_TOP);
    assert(blocked(doorway) && nc==3);
    assert(change(prismK,BEND_E));
    drive_receivers();
    assert(world[sensor]==SENSOR_ON && !blocked(doorway));
  }
  assert(change(prismK,BEND_W));drive_receivers();
  use(p,(Hit){.k=doorK});
  assert(world[doorK]==OPEN_DOOR); // manual entry when disconnected
  assert(!passes_light(doorK) && !passes_light(doorK+W*W));
  assert(change(sensor,AIR) && passes_light(doorK) && passes_light(doorK+W*W));
  puts("PASS three-cell atomic update, stale turn, powered door, manual access, host, guest and grazer clearance");
}
static void music_and_tools(void) {
  platform();
  Player *p=self();
  int music=bay(3,0),sensor=music+W*W;
  assert(change(music,MUSIC_BOX));
  Hit h={.k=music,.prev=sensor,.side=1,.t=4};
  assert(!facing_plan(p,h,LIGHT_CATCH,0).error);
  use_pattern(p,h,LIGHT_CATCH);
  assert(world[music]==MUSIC_BOX && world[sensor]==SENSOR && p->inv[LAMP]==59);
  int lamp=sensor-5;
  assert(change(lamp,SUN_E));
  drive_receivers();
  assert(world[music]==MUSIC_ON && world[sensor]==SENSOR_ON);
  assert(change(lamp+2,BOARD));
  drive_receivers();
  assert(world[music]==MUSIC_BOX && world[sensor]==SENSOR);
  use(p,(Hit){.k=music});
  assert(world[music]==MUSIC_ON);
  p->inv[LAMP]=999;
  for(int i=0;i<cost(p,SENSOR);i++) mine(p,(Hit){.k=sensor});
  assert(world[sensor]==SENSOR && p->inv[BOARD]==59);
  p->inv[LAMP]=998;
  for(int i=0;i<cost(p,SENSOR);i++) mine(p,(Hit){.k=sensor});
  assert(!world[sensor] && p->inv[LAMP]==999 && p->inv[BOARD]==60);
  int top=bay(-3,0)+W*W;
  assert(change(top-W*W,DOOR) && change(top,DOOR_TOP));
  use_pattern(p,(Hit){.k=top,.prev=top+W*W,.side=1},LIGHT_CATCH);
  assert(world[top+W*W]==SENSOR && world[top]==DOOR_TOP && p->inv[LAMP]==998);
  puts("PASS receiver on door and music box, switch, manual play and complete two-material recovery");
}

static void powered_history(void) {
  for(int isDoor=0;isDoor<2;isDoor++) {
    platform();
    builder=(Builder){.on=true};
    Player *p=self();
    int paid[ITEMS],saved[ITEMS];
    memcpy(saved,p->inv,sizeof saved);
    int base=bay(0,0),mount=base+isDoor*W*W,sensor=mount+W*W;
    int src=sensor+3;
    assert(change(src,SUN_W));
    use_pattern(p,aim(p),isDoor ? ENTRY : CHIMES);
    assert(builder.at==1 && world[base]==(isDoor ? DOOR : MUSIC_BOX));
    use_pattern(p,(Hit){.k=mount,.prev=sensor,.side=1},LIGHT_CATCH);
    assert(builder.at==2 && world[sensor]==SENSOR);
    drive_receivers();
    memcpy(paid,p->inv,sizeof paid);
    assert(world[sensor]==SENSOR_ON && world[base]==(isDoor ? OPEN_DOOR : MUSIC_ON) && builder.at==2);
    // A switch can be undoable on a powered mount, including when the
    // receiver itself was the last thing the player added.
    nc=0;rewind_build(p,false);drive_receivers();
    assert(builder.at==1 && world[sensor]==AIR);
    rewind_build(p,true);drive_receivers();
    assert(builder.at==2 && world[sensor]==SENSOR_ON);
    if(isDoor) {
      p->pos=v(64.5f,deckY,64.5f);
      rewind_build(p,false);rewind_build(p,false);
      assert(builder.at==1 && world[base]==OPEN_DOOR);
      p->pos=v(64.5f,deckY,69.5f);
      rewind_build(p,true);drive_receivers();
    }
    for(int i=0;i<2;i++) {
      nc=0;rewind_build(p,false);rewind_build(p,false);
      assert(!builder.at && world[base]==AIR && !memcmp(saved,p->inv,sizeof saved));
      nc=0;rewind_build(p,true);rewind_build(p,true);drive_receivers();
      assert(builder.at==2 && world[sensor]==SENSOR_ON && !memcmp(paid,p->inv,sizeof paid));
    }
    // A physical manual toggle still invalidates the old transaction.
    assert(change(src,SUN_N));drive_receivers();
    use(p,(Hit){.k=base});
    assert(builder.at==1 && world[base]==(isDoor ? OPEN_DOOR : MUSIC_ON));
    close_builder();
  }
  puts("PASS powered and occupied door and music box history, manual switches, exact undo and redo");
}

static void check_relay_builds(void) {
  platform();
  int h=bay(0,0),p=h+4;
  assert(change(h,SUN_E) && change(p,BEND_N) && change(p-4*W,SENSOR));
  drive_receivers();
  assert(world[p-4*W]==SENSOR_ON);
  Design d;
  assert(!copy_design(v(64,deckY,60),v(68,deckY,64),&d));
  assert(d.n==3);
  Blueprint b;
  assert(design_recipe(&d,&b) && b.cost[BOARD]==3 && b.cost[LAMP]==1 &&
         b.cost[GLASS]==1 && b.cost[STAR]==1);
  for(int face=0;face<8;face++) {
    platform();
    Plan r=design_site(self(),aim(self()),&d,face,&b);
    assert(!r.error && r.n==3);
    apply_blocks(r.cells,r.blocks,r.n);
    drive_receivers();
    int source=part_at(SUN_N+(((face&4 ? 3 : 1)+face)&3));
    int bend=part_at(BEND_N+(face&3));
    int target=part_at(SENSOR_ON);
    assert(source>=0 && bend>=0 && target>=0 && lit_part(target));
    assert(lightGrid.distance[light_slot(source)]==7 && lightGrid.distance[light_slot(bend)]==7);
  }
  platform();
  for(int i=0;i<LIGHT_LIMIT-1;i++) assert(change(idx(10+i%64,42,9+i/64),SUN_N));
  Hit hit=aim(self());
  assert(design_site(self(),hit,&d,0,&b).error);
  assert(facing_plan(self(),hit,SUN_ARCH,0).error);
  assert(change(bay(5,0),SENSOR) && !change(bay(2,0),SENSOR));
  assert(lightGrid.count==LIGHT_LIMIT);
  assert(facing_plan(self(),hit,BEAM_LAMP,0).error && !facing_plan(self(),hit,ROW,0).error);
  assert(change(bay(5,0),AIR));
  assert(!facing_plan(self(),hit,BEAM_LAMP,0).error);
  puts("PASS active circuits copied without power, eight placements, exact bills and full island limit");
}
static void resume_light(void) {
  assert(!openworld(basepath,1,1,2118));
  empty_bay();
  assert(savegame());
  Head old=committedHeader;
  assert(old.magic==SKY_MAGIC);
  int base=bay(2,-1),relay=base+2*W*W,source=relay-6;
  assert(change(base,DOOR) && change(base+W*W,DOOR_TOP));
  assert(change(relay,SENSOR) && change(source,SUN_E));
  drive_receivers();
  assert(world[base]==OPEN_DOOR && world[relay]==SENSOR_ON);
  Player *p=self();
  p->pos=v(66.5f,deckY,63.5f);
  assert(change(source,SUN_N));drive_receivers();
  assert(world[relay]==SENSOR_WAIT && !blocked(p->pos));
  assert(savegame() && committedHeader.magic==LIGHT_MAGIC);
  char path[720];
  snprintf(path,sizeof path,"%s.pre43-%08x",savefile,old.sum);
  State prior;
  assert(loadfile(path,&prior)==1 && !prior.lightworks && work[base]==AIR && work[relay]==AIR);
  Head a;memcpy(&a,packet,sizeof a);
  assert(!memcmp(&a,&old,sizeof a));
  assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && lightGrid.count==2 && !badmain);
  drive_receivers();
  assert(!blocked(p->pos) && world[relay]==SENSOR_WAIT && world[base]==OPEN_DOOR);
  p->pos.z+=2;
  drive_receivers();
  assert(world[base]==DOOR && world[relay]==SENSOR);
  assert(change(source,SUN_E));drive_receivers();
  assert(begin_autosave() && finish_write(true));
  assert(openworld(basepath,1,1,0)==1 && world[base]==OPEN_DOOR && lit_part(relay));
  assert(valid(&s));
  int n=snapshot(0);
  State other;
  assert(decode(packet+16,n-16,&other,MAGIC) && other.lightworks==HAS_LIGHTWORKS);
  D bad=0;
  memcpy(packet+16+offsetof(State,lightworks),&bad,4);
  assert(!decode(packet+16,n-16,&other,MAGIC));
  closeworld();
  puts("PASS upgrade with exact rollback copy, paused in doorway, reopened and relit, worker save and rejected missing tag");
}
// At the seam a single shaft can cover both halves. Test all four
// directions, near-vertical views, moving flecks, clipped endpoints,
// multiple crossed beams, and the "fine" path for distant strokes.
static void light_seams(void) {
  generate(544,1);
  for(int x=43;x<=84;x++) for(int z=43;z<=84;z++) for(int y=26;y<44;y++)
    put(x,y,z,AIR);
  for(int n=0;n<48;n++) {
    int offset=54+n%20,y=30+n/20;
    put(52,y,offset,SUN_E);
    put(75,y,offset,SUN_W);
    put(offset,y,52,SUN_S);
    put(offset,y,75,SUN_N);
    put(70,y,offset,n%2 ? GLASS : ROCK);
  }
  refresh_sky();trace_lights();prepare_sparks();
  assert(lightGrid.count==LIGHT_LIMIT);
  assert(!SDL_Init(SDL_INIT_TIMER));
  start_worker();assert(worker);
  Player *p=self();
  int count=0;
  D variation=0;
  for(int i=0;i<144;i++) {
    float u=i*PI/12;
    p->pos=v(64.5f+8*sinf(u),28.9f+9*cosf(i*.19f),64.5f+10*cosf(u));
    p->yaw=remainderf(u*1.53f,2*PI);
    p->pitch=(i%3==0 ? -.78f : 1.32f)*cosf(i*.47f);
    s.tick=71+i;
    set_projection(i%3 ? 195 : 131);
    Lens l=lens(p);
    for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) {
      depth[y][x]=i%2 ? 42.f : (float)((x*13+y*7)%29);
      pixels[y][x]=0x19252e;
    }
    D z=digest((const U*)depth,sizeof depth);
    float phase=(s.tick%72+.375f)/12.f;
    referenceBeams=true;
    light_columns(l,phase,true,0,SW);
    referenceBeams=false;
    D color=digest((const U*)pixels,sizeof pixels);
    variation^=color;
    for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) pixels[y][x]=0x19252e;
    light_scene(l,.375f);
    assert(color==digest((const U*)pixels,sizeof pixels) && z==digest((const U*)depth,sizeof depth));
    assert(!rowJob);
    count++;
  }
  assert(variation);
  set_projection(195);
  stop_worker();SDL_Quit();
  printf("PASS %d vector and reference beam renders with crossed light, near-vertical views, depth and seam checks\n",count);
}

// Compare the fast direction against the original scalar math using
// the same depth and ink. Sweep clipping at every lane alignment,
// half-pixel rounding, reverse travel, moving pulses and occlusion.
static void beam_samples(void) {
  static D initial[SH][SW],reference[SH][SW];
  D key=0x14578b;
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) {
    key=hash(key+1);
    initial[y][x]=key&0xffffff;
    depth[y][x]=(key%13==0) ? .1f : (key%191)*.25f;
  }
  D before=digest((const U*)depth,sizeof depth);
  int samples=0;
  int batches=getenv("LW_BEAM_STRESS") ? 576 : 20;
  for(int batch=0;batch<batches;batch++) {
    D seed=key;
    for(int pass=0;pass<2;pass++) {
      key=seed;
      referenceBeams=!pass;
      memcpy(pixels,initial,sizeof initial);
      set_projection((float[]){97,131,195,293,585}[batch%5]);
      for(int i=0;i<192;i++) {
        D a=key=hash(key+1),b=key=hash(key+1),c=key=hash(key+1);
        int left=a%212,right=left+1+b%(SW-left-1);
        if(i<8) { left=i;right=SW-1-(i%3); }
        float p0=left-.49f+.97f*(a%31)/30;
        float p1=right+.49f-.97f*(b%31)/30;
        float q0=i%5 ? ((int)(c%2240)-160)*.125f : i%2 ? -.5f : 239.5f;
        float slope=i%7==0 ? 0 : i%4==1 ? ((int)(b%2001)-1000)*.001f :
                                         ((int)(b%2001)-1000)*.000129f;
        float q1=q0+slope*(p1-p0);
        float iz=i%2 ? .0277f+(c%1420)*.0001f : .17f+(a%3970)*.001f;
        float end=i%2 ? .028f+(b%1420)*.0001f : .035f+(c%2358)*.001f;
        if(i&2) { float t=p0;p0=p1;p1=t; }
        float phase=(c%7200)/1200.f;
        stroke_strip(false,left,right,p0,q0,q1,iz,end,fabsf(p1-p0),1.f/(p1-p0),
                     .07f,1.f+(a%140)*.1f,phase,b&0xffffff,true,left,right+1);
        if(pass) samples+=right-left+1;
      }
      if(!pass) memcpy(reference,pixels,sizeof reference);
      else assert(!memcmp(reference,pixels,sizeof reference));
    }
  }
  assert(!referenceBeams && digest((const U*)depth,sizeof depth)==before);
  set_projection(195);
  printf("PASS %d beam samples at five zooms, exact scalar color, unchanged depth\n",samples);
}
// Blend the halo and the core in one pass. Compare with two legacy discs,
// including half-pixel ties, clipping on both sides of the worker seam,
// both depth thresholds and points outside the near and far planes.
static void spark_samples(void) {
  static D initial[SH][SW],reference[SH][SW];
  D key=0x987651;
  int batches=getenv("LW_BEAM_STRESS") ? 480 : 20;
  int seen=0,count=0,visible=0;
  Lens l={.eye={0},.right={1,0,0},.up={0,1,0},.forward={0,0,1}};
  prepare_sparks();
  for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) {
    key=hash(key+1);
    initial[y][x]=key&0xffffff;
    depth[y][x]=(float[]){0,.514f,.994f,.99399f,2.4f,6,14,48}[key%8];
  }
  D before=digest((const U*)depth,sizeof depth);
  for(int batch=0;batch<batches;batch++) {
    D seed=key;
    set_projection((float[]){97,131,195,293,585}[batch%5]);
    for(int pass=0;pass<2;pass++) {
      memcpy(pixels,initial,sizeof initial);
      referenceBeams=!pass;
      key=seed;
      for(int i=0;i<384;i++) {
        D a=key=hash(key+1),b=key=hash(key+1),c=key=hash(key+1);
        int left=i%4==0 ? 160 : i%4==1 ? (int)(a%310) : 0;
        int right=i%4==2 ? 160 : i%4==1 ? left+1+b%(SW-left) : SW;
        float z=i%3 ? .096f*focal/(.51f+(c%1220)*.01f) :
          (float[]){-.5f,.5199f,.52f,1,2.406f,7,farclip,farclip+.01f}[(c/37)%8];
        float x=(i%2 ? left : right)+((int)(a%121)-60)*.25f;
        float y=((int)(b%2128)-104)*.125f;
        if(i%5==2) x=(left+right)/2+(i%7)*.25f;
        if(i%7==1) y=(a&1 ? SH : 0)+((int)(b%123)-61)*.25f;
        V q=v((x-160)*z/focal,(120-y)*z/focal,z);
        moving_spark(l,q,c&0xffffff,left,right);
        if(pass) {
          count++;
          if(z>=.52f && z<=farclip) seen|=1<<(int)limit(.096f*focal/z+.5f,1,11);
        }
      }
      if(!pass) memcpy(reference,pixels,sizeof reference);
      else {
        assert(!memcmp(reference,pixels,sizeof reference));
        visible+=memcmp(initial,reference,sizeof reference)!=0;
      }
    }
  }
  assert(visible==batches && seen==4094 && !referenceBeams);
  assert(digest((const U*)depth,sizeof depth)==before);
  set_projection(195);
  printf("PASS %d concentric sparks, all 11 radii, paired glints, depth and clipped edges\n",count);
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<sizeof basepath);
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();front();
  light_graph();
  door_contact();
  music_and_tools();powered_history();
  check_relay_builds();
  resume_light();
  light_seams();
  beam_samples();
  spark_samples();
  return 0;
}
