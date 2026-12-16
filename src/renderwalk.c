// Offscreen playback with a moving camera. No window, audio or saves.
// Compare one and two render threads on identical paths. With --time,
// report the two-thread paint cost without the reference pass.
static int render_entry(int,char **) __attribute__((unused));
#define main render_entry
#include "main.c"
#undef main
#include "framesetup.h"
#include "railstress.h"
#include "cookstress.h"
#include "lodgestress.h"
#include "runstress.h"
#include "kitstress.h"
#include "reefstress.h"
#include "poststress.h"
#include "watchstress.h"
#include "moonstage.h"

enum { ROTATE, MARKET, DOWNSTAIRS, UPSTAIRS, HEARTH, LAGOON_VIEW, STORM_VIEW, RIDGE_VIEW,
       TANKS, TANK_NIGHT, TANK_NEAR, TANK_FAR, BUILDER, FACADE, DEN_VIEW, PIER_VIEW,
       CLOUD_VIEW, MAIL_DRIVER, MAIL_CHASE, MAIL_PAIR, MAIL_SURFACE, MAIL_SKY_PAIR,
       YARD_FIRST, TRAIL_ROAD=YARD_FIRST+YARD_GAME, TRAIL_BELL, TRAIL_SEARCH, LIGHT_DOOR, LIGHT_LIMIT_VIEW,
       HALL_SURFACE, HALL_AMBER, HALL_TIDE, HALL_LOOM, LODGE_CAST, LODGE_COAT, RUN_FIRST, RUN_CHASE, GATHER_VIEW, BILL_VIEW, COVE_FIRST, SIGN_FIRST=COVE_FIRST+REEF_VIEWS, LAMP_FIRST=SIGN_FIRST+SIGN_VIEWS, GLASS_FIRST=LAMP_FIRST+LAMP_VIEWS, VIEW_COUNT=GLASS_FIRST+GLASS_VIEWS, FRAMES=64 };
static const char *cases[]={
  "camp","market","descent","ascent","dusk","reef","storm","flight",
  "glass","night","near","far","wide","plan","den","pier","harbor","driver","chase","pair","viaduct","sky-pair",
  "plain","pump","rain","festival","tray","bank","mills","stages","face","lights","notes","detour","sun-arch","192-lamps",
  "vault-surface","amber","twin-tide","star-loom","lodge","innkeeper","bell-run","skyrunner","gather","receipt",REEF_LABELS,SIGN_LABELS,LAMP_LABELS,GLASS_LABELS};
_Static_assert(LEN(cases)==VIEW_COUNT,"one label per scene");

static void enter_scene(int i) {
  openpage(PLAY);
  close_builder();
  draftMode=HAND_FREE;
  memset(&desk,0,sizeof desk);
  set_projection(195);
  third=i==MARKET || i==STORM_VIEW || i==RIDGE_VIEW;
  pattern=SINGLE;tracking=0;walkRoute.state=WALK_IDLE;
  kitPin=(BuildPin){0};
  if(i>=GLASS_FIRST) stage_hollow(i-GLASS_FIRST);
  else if(i>=LAMP_FIRST) watch_setup(i-LAMP_FIRST);
  else if(i>=SIGN_FIRST) waymark_setup(i-SIGN_FIRST);
  else if(i>=COVE_FIRST) reef_setup(i-COVE_FIRST);
  else if(i>=GATHER_VIEW) supply_setup(i==BILL_VIEW);
  else if(i>=RUN_FIRST) circuit_setup(i==RUN_CHASE);
  else if(i>=LODGE_CAST) veranda_setup(i==LODGE_COAT);
  else if(i>=HALL_SURFACE) {
    generate_world(1701,1,true);
    memset(gateFlash,0,sizeof gateFlash);
    if(i==HALL_SURFACE) return;
    int j=i-HALL_AMBER;
    VaultMap m=vault_map(s.seed,j);
    nc=0;
    for(int r=0;r<m.count;r++) {
      Crystal c=m.mirror[r];
      assert(change(crystal_cell(c,W),BEND_N+((c.aim+3*(r+1==m.count))&3)));
    }
    drive_receivers();
    assert(!room_clear(&s,j));
  } else if(i>=LIGHT_DOOR) {
    generate(1702,1);
    for(int x=48;x<82;x++) for(int z=48;z<97;z++) {
      put(x,29,z,(x+z)%3 ? ROCK : TILES);
      for(int y=30;y<H;y++) put(x,y,z,AIR);
    }
    refresh_sky();nc=0;
    Player *p=self();
    p->pos=v(64.5f,30,69.5f);p->ground=1;p->slot=0;p->belt[0]=BOARD;
    p->yaw=0;p->pitch=-atan2f(1.57f,5.f);
    if(i==LIGHT_DOOR) {
      for(int k=1;k<ITEMS;k++) p->inv[k]=60;
      use_pattern(p,aim(p),SUN_ARCH);
      assert(lightGrid.count==3 && at(62,32,64)==BEND_N);
    } else {
      for(int j=0;j<LIGHT_LIMIT;j++) assert(change(idx(52,30+j%6,56+j/6),SUN_E));
      assert(lightGrid.count==LIGHT_LIMIT);
    }
  } else if(i>=TRAIL_ROAD) {
    generate(1701,1);
    assert(expand_world(1,0));
    tracking=TRACK_PLACE+(i==TRAIL_ROAD ? FROST : i==TRAIL_BELL ? ECHO : RALLY);
    if(i==TRAIL_SEARCH) {
      // A literal, unreachable mark exercises a full budget of nodes
      // on every frame, including the start of a fresh search.
      s.pinTime=600;
      s.pinX=s.pinZ=127;
    }
  } else if(i>=YARD_FIRST) yard_setup(i-YARD_FIRST);
  else if(i>=MAIL_DRIVER) line_setup(i-MAIL_DRIVER);
  else if (i>=TANKS && i<=TANK_FAR) tide_setup(3);
  else if (i==BUILDER || i==FACADE) {
    tide_setup(6);
    if (i==FACADE) { desk.wide=false;desk.widen=0; }
  } else if (i==DEN_VIEW) pasture_setup(4);
  else if (i==PIER_VIEW) tide_setup(0);
  else if (i==LAGOON_VIEW) tide_setup(1);
  else if (i==CLOUD_VIEW) visit_port(1);
  else {
    generate(1701,1);
    assert(expand_world(1,0));
  }
}
static void move_camera(int scene,int frame) {
  if(scene>=GLASS_FIRST) {
    s.tick=galleryTick+frame*30/55;
    hollow_turn(scene-GLASS_FIRST,2*PI*frame/FRAMES);
    return;
  }
  if(scene>=LAMP_FIRST) {
    s.tick=6600+frame*30/55;
    watch_turn(scene-LAMP_FIRST,2*PI*frame/FRAMES);
    return;
  }
  if(scene>=SIGN_FIRST) {
    s.tick=(scene==SIGN_FIRST+SIGN_DUSK ? 3*DAY/4 : 1800)+frame*30/55;
    waymark_turn(scene-SIGN_FIRST,2*PI*frame/FRAMES,frame);
    return;
  }
  if(scene>=COVE_FIRST) {
    s.tick=(scene==COVE_FIRST+REEF_NIGHT ? 3*DAY/4 : 1800)+frame*30/55;
    reef_turn(scene-COVE_FIRST,2*PI*frame/FRAMES,frame);
    return;
  }
  if(scene>=GATHER_VIEW) {
    s.tick=3230+frame*30/55;
    supply_turn(2*PI*frame/FRAMES,frame);
    return;
  }
  if(scene>=RUN_FIRST) {
    s.tick=2978+frame*30/55;
    s.runs.run[0].lap.ticks=75+frame*30/55;
    circuit_view(2*PI*frame/FRAMES);
    return;
  }
  if(scene>=LODGE_CAST) {
    s.tick=4651+frame*30/55;
    veranda_turn(2*PI*frame/FRAMES);
    return;
  }
  if(scene>=HALL_SURFACE) {
    Player *p=self();
    float a=2*PI*frame/FRAMES;
    s.tick=4651+frame*30/55;
    if(scene==HALL_SURFACE) {
      p->pos=v(64.5f,18,66.5f);p->yaw=a;p->pitch=.35f*sinf(2*a)-.17f;
      return;
    }
    int j=scene-HALL_AMBER;
    p->pos=v(46.64f+.15f*cosf(a),HALL_Y,room_z(j)+.5f+1.09f*sinf(a));
    p->yaw=-PI*.5f+.45f*sinf(a);p->pitch=.04f+.22f*cosf(a);
    p->ground=1;
    if(frame==12) {
      VaultMap m=vault_map(s.seed,j);
      use_light(p,crystal_cell(m.mirror[m.count-1],W));
      drive_receivers();
      assert(room_clear(&s,j));
      gateFlash[j].tick=s.tick;gateFlash[j].seed=s.seed;gateFlash[j].w=W;
    }
    assert(!blocked(p->pos));
    return;
  }
  if(scene>=LIGHT_DOOR) {
    Player *p=self();
    float a=2*PI*frame/FRAMES;
    s.tick=DAY*3/4+frame*30/55;
    nc=0;
    if(scene==LIGHT_DOOR) {
      assert(change(idx(62,32,64),BEND_N+frame/16));
      drive_receivers();
      assert((at(64,30,64)==OPEN_DOOR)==(frame/16==1));
      p->pos=v(64.5f+2.5f*sinf(a),30,67.9f+1.5f*cosf(a));
      p->yaw=-.54f*sinf(a);p->pitch=.086f+.15f*cosf(a);
    } else {
      p->pos=v(64.5f+8.f*sinf(a),30+.91f*(1+cosf(a)),89.f+.65f*cosf(a));
      p->yaw=.23f*sinf(a);p->pitch=.14f*cosf(a);
    }
    assert(!blocked(p->pos));
    return;
  }
  if(scene>=TRAIL_ROAD) {
    Player *p=self();
    float f=frame/(float)FRAMES,a=2*PI*f;
    s.tick=(scene==TRAIL_ROAD ? DAY*3/4 : 1700)+frame*30/55;
    if(scene==TRAIL_BELL) {
      p->pos=v(px[ECHO]+.5f+.76f*sinf(a),s.court[ECHO],pz[ECHO]-2.5f);
      p->yaw=.68f*sinf(a);p->pitch=.13f*cosf(a)-.12f;
    } else {
      p->pos=v(61.5f-6*f,18,64.5f+.17f*cosf(a));
      p->yaw=-PI*.5f+.18f*sinf(a);p->pitch=.08f*cosf(a)-.23f;
    }
    assert(!blocked(p->pos));
    return;
  }
  if(scene>=YARD_FIRST) {
    int j=scene-YARD_FIRST;
    s.tick=yard_start(j)+frame*30/55;
    yard_view(j,frame*2.f*PI/FRAMES);
    assert(!blocked(self()->pos));
    return;
  }
  if(scene>=MAIL_DRIVER) {
    for(int j=0;j<8;j++) line_step();
    return;
  }
  Player *p=self();
  float f=frame/(float)FRAMES;
  float a=f*2*PI;
  bool night=scene==HEARTH || scene==TANK_NIGHT || scene==DEN_VIEW;
  s.tick=(scene==STORM_VIEW ? rain_start()+350 : night ? DAY*3/4 : 1800)+frame*30/55;
  p->yaw=a;
  p->pitch=.41f*sinf(a*2)-.12f;
  switch(scene) {
  case ROTATE: case HEARTH:
    p->pos=v(64.5f,18,66.5f);break;
  case MARKET: case STORM_VIEW:
    p->pos=v(85.5f,18.05f,64.5f+4.f*sinf(a));
    p->yaw=a*.52f-.9f; p->pitch=-.17f+.16f*cosf(a);break;
  case DOWNSTAIRS: case UPSTAIRS: {
    float z=scene==DOWNSTAIRS ? 59-15*f : 44+15*f;
    p->pos=v(68.5f+.28f*sinf(a),limit(z+.32f-40,7,18),z);
    p->pitch=(scene==UPSTAIRS ? .29f : -.48f)+.19f*sinf(a);
    p->yaw=(scene==UPSTAIRS ? PI : 0)+.27f*cosf(a);
    break;
  }
  case RIDGE_VIEW:
    p->fly=1;
    p->pos=v(192.5f+20*cosf(a),37.05f+1.5f*sinf(2*a),192.5f+20*sinf(a));
    p->yaw+=PI;p->pitch=-.21f;break;
  case TANKS: case TANK_NIGHT: case TANK_NEAR: case TANK_FAR:
    p->yaw=.16f*sinf(a);
    p->pos.z=scene==TANK_NEAR ? 68.9f : scene==TANK_FAR ? 73.f : 70.5f;
    p->pitch=scene==TANK_NEAR ? .03f : scene==TANK_FAR ? .22f : .27f;
    break;
  case BUILDER: case FACADE:
    p->pitch=-.342f;
    p->yaw=.16f*sinf(a);
    desk.face=frame/(FRAMES/8);
    break;
  case PIER_VIEW:
    p->yaw=1.973f;p->pitch=-.288f;break;
  case DEN_VIEW:
    p->yaw=.31f*sinf(a);p->pitch=.026f;break;
  }
  assert(!blocked(p->pos));
}
typedef struct { D color,z; } Image;
static Image reference[VIEW_COUNT][FRAMES];
static void walk_scene(int scene,FILE *report,bool check) {
  enter_scene(scene);
  double times[FRAMES];
  D color=0,z=0;
  for(int i=-8;i<FRAMES;i++) {
    move_camera(scene,(i+FRAMES)%FRAMES);
    Uint64 start=SDL_GetPerformanceCounter();
    paint();
    double work=elapsed_ms(start,SDL_GetPerformanceCounter());
    if(scene==TRAIL_BELL) assert(needle.focus==bell(ECHO,1)+1);
    if(scene==TRAIL_SEARCH) assert(walkRoute.state==WALK_SEARCH);
    if(i<0) continue;
    times[i]=work;
    Image image={digest((U*)pixels,sizeof pixels),digest((U*)depth,sizeof depth)};
    color=hash(color^image.color);
    z=hash(z^image.z);
    if (!report) reference[scene][i]=image;
    if (check && memcmp(&reference[scene][i],&image,sizeof image)) {
      fprintf(stderr,"Render mismatch at %s frame %d\n",cases[scene],i);
      abort();
    }
  }
  if(scene>=LAMP_FIRST) { front();third=false; }
  if(report) {
    qsort(times,FRAMES,sizeof times[0],compare_ms);
    fprintf(report,"%s,%d,%.3f,%.3f,%.3f,%08x,%08x\n",cases[scene],FRAMES,
        (times[FRAMES/2-1]+times[FRAMES/2])*.5,times[FRAMES*95/100],times[FRAMES-1],color,z);
  }
}
// Full and standard detail, including the Field Lens ID under each
// visible pixel. Compare a direct draw with the split pass at the seam.
static void closeups(void) {
  static D colors[SH][SW];
  static float distances[SH][SW];
  static Silhouette mask,first;
  yard_setup(YARD_CLOSE);
  int views=0;
  for(int detail=0;detail<2;detail++) for(int id=6;id<=10;id++) for (int j=0;j<20;j++) {
    hd=detail;
    set_projection(j%3==0 ? 275 : 195);
    s.tick=(j&1 ? DAY*3/4 : 1200)+19*j;
    Mob m=s.crit[id];
    m.pos=v(89.5f,18,64.5f);m.a=PI+.36f*sinf(j);
    m.wait=j%4==0 ? 58 : 0;
    Player cam=*self();
    cam.pos=add(m.pos,v(.18f*sinf(j*2),.23f*cosf(j),.71f+j*.046f));
    cam.pitch=-.31f+.21f*sinf(.6f*j);
    for (int pass=0;pass<2;pass++) {
      memset(&mask,0,sizeof mask);
      finder=&mask;subject_tag(study_kind(id));
      memset(pixels,0,sizeof pixels);
      for(int y=0;y<SH;y++) for(int x=0;x<SW;x++) depth[y][x]=x<32 ? .24f : 16.f;
      if (!pass) {
        draw_resident(&cam,m,id,s.tick,false);
        memcpy(colors,pixels,sizeof colors);
        memcpy(distances,depth,sizeof distances);
        first=mask;
      } else {
        assert(dist(m.pos,cam.pos)<1.72f);
        trader(&cam,m,id);
        assert(!rowJob && !memcmp(colors,pixels,sizeof colors) &&
               !memcmp(distances,depth,sizeof distances) && !memcmp(first.image,mask.image,sizeof mask.image));
      }
      finder=NULL;
    }
    views++;
  }
  hd=0;set_projection(195);
  printf("PASS %d nearby residents matched in both detail modes including Field Lens silhouettes\n",views);
}
int main(int argc,char **argv) {
  assert(argc==1 || argc==2);
  bool check=argc==1 || strcmp(argv[1],"--time");
  FILE *report=stdout;
  if(check && argc==2) {
    char path[660];
    assert(strlen(argv[1])<600 && !mkdir(argv[1],0700));
    snprintf(path,sizeof path,"%s/walk.csv",argv[1]);
    report=fopen(path,"w");
    assert(report);
  }
  setvbuf(report,NULL,_IONBF,0);
  assert(!SDL_Init(SDL_INIT_TIMER));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures();
  fprintf(report,"scene,frames,median_ms,p95_ms,peak_ms,color,depth\n");
  if(check) for(int i=0;i<VIEW_COUNT;i++) walk_scene(i,NULL,false);
  start_worker();assert(worker);
  for(int i=0;i<VIEW_COUNT;i++) walk_scene(i,report,check);
  if(report!=stdout) assert(!fclose(report));
  kitPin=(BuildPin){0};
  openpage(PLAY);
  if(check)closeups();
  stop_worker();
  SDL_Quit();
  if(check)printf("PASS %d views including stairs, flight, storm, aquariums, plans, railways and kitchens, matching color and depth with trail lights, prism vaults, all four Lodge guests, eight race bells, gathering, bulk review, the cove, underwater dash, Cove Log, signed posts, lettering, directory, four Lantern Watch courts, the Moonwing Hollows and ore scout\n",VIEW_COUNT*FRAMES);
}
