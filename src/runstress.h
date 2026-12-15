#pragma once
// An eight-bell spectator lane and a Skyrunner in both views. Use the real course
// scanner, first-person hands, depth-tested targets and chase model.
static void circuit_setup(bool chase) {
  generate(1701,1);
  openpage(PLAY);
  third=chase;
  for(int x=47;x<=81;x++) for(int z=49;z<=79;z++)
    for(int y=29;y<H;y++) put(x,y,z,y==29 ? GRASS : AIR);
  for(int x=56;x<=72;x++) for(int z=54;z<=67;z++)
    put(x,29,z,TIDAL_PLANK);
  for(int j=0;j<8;j++) {
    int x=61+j,z=64-(j&1);
    int h=(j==0 || j==7) ? 2 : 0;
    for(int n=0;n<h;n++) put(x,29+n,z,BOARD);
    put(x,29+h,z,RUN_BELL);
    put(x,29,58+j%3,SPRING_MAT);
  }
  put(64,29,65,RUN_CLOCK);
  put(58,30,62,MUSIC_ON);
  put(71,30,62,MUSIC_ON);
  refresh_sky();
  nc=0;
  s.runs=(RunBook){.built=1};
  Player *p=self();
  p->ground=1;p->pos=v(64.5f,30,65.5f);
  p->yaw=0;p->pitch=-.18f;p->slot=0;p->belt[0]=BOARD;
  int k=idx(64,29,65);
  clock_press(p,k);
  CourseRun *r=s.runs.run;
  assert(r->mode==RUN_WAIT && r->lap.count==8);
  r->mode=RUN_LIVE;r->lap.ticks=30;
  r->lap.order=0x87654321;
  run_finish(p,r,live_course(r->lap.origin));
  assert(outfit_ready(SKYRUNNER));
  s.outfit[0]=SKYRUNNER;
  clock_press(p,k);
  r->mode=RUN_LIVE;r->lap.ticks=30;
  p->pos=v(64.5f,30,68.5f);
  p->ttl=0;
  assert(valid(&s) && valid_run_tiles(&s,(BlockRead){.blocks=world}));
}
static void circuit_view(float a) {
  Player *p=self();
  p->pos=v(64.5f+2.8f*sinf(a),30,68.5f+1.36f*cosf(a));
  p->yaw=atan2f(64.5f-p->pos.x,p->pos.z-63.5f)+.22f*sinf(2*a);
  p->pitch=-.21f+.12f*cosf(a);
  assert(!blocked(p->pos));
}
