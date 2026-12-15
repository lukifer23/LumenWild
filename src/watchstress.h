#pragma once
// Moving-camera coverage of the glowing dial, split Eclipse entrance,
// five live actors, and cover on all four playable sites.
enum { LAMP_ORBIT, LAMP_TIDE, LAMP_BANK, LAMP_KEEP, LAMP_VIEWS };
#define LAMP_LABELS "watch-lamp","watch-tide","watch-banks","watch-keep"
static void watch_setup(int view) {
  assert(!*savefile && !client && listenfd<0);
  open_watch(view,view==LAMP_BANK ? STAR_ROD : GALE_BELL,false);
  assert(on_watch());
  LanternWatch *w=&watchRun;
  w->eclipse=view!=LAMP_ORBIT;
  watch_plan(3);
  w->cleared=w->spawned=w->eclipse ? 7 : 5;
  s.tick=6600;
  w->delay=270;
  if(view==LAMP_TIDE || view==LAMP_BANK) {
    w->delay=0;w->draw=8;
    watch_arrive();
    assert(w->alive==5);
    if(view==LAMP_TIDE) {
      for(int n=0;n<3;n++) put(RING_X-1,RING_Y+n,RING_Z+2,BOARD);
      refresh_sky();
    }
  }
  third=view==LAMP_BANK;
  resume_combat();
}
static void watch_turn(int view,float a) {
  Player *p=self();
  if(view==LAMP_ORBIT) {
    float r=1.47f+.41f*sinf(4*a);
    p->pos=v(RING_X+.5f+r*sinf(a),RING_Y+.01f,RING_Z+.5f-r*cosf(a));
    p->yaw=PI+a;
    p->pitch=-.26f+.44f*sinf(3*a);
  } else {
    p->yaw=.58f+a;
    p->pitch=-.19f+.19f*cosf(a);
  }
  assert(!blocked(p->pos));
}
