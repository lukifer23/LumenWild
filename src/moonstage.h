#pragma once
// Scripted views with boards built from legal moves. Share the scene
// setup between the desktop parity test and the on-console scan counter.
enum { GLASS_ARCH, GLASS_ROLL, GLASS_MAP, GLASS_COLONY, GLASS_SCOUT, GLASS_VIEWS };
#define GLASS_LABELS "hollow-steps","hollow-roll","hollow-map","hollow-flight","ore-scout"
static D galleryTick;
static MoonGame galleryRows[24];
static float oreYaw,orePitch;
static void stage_dig(void) {
  Player *p=self();
  for(int k=0;k<MINE_N;k++) {
    if(mine_cell(mine_x(k),mine_z(k))!=k) continue;
    V q=mine_pos(k);
    if(q.y>=14 || blocked(q)) continue;
    p->pos=q;
    V eye=eyes(p);
    Scout pick=exposed_ore(eye,3);
    if(pick.vein<0 || dist(eye,pick.hover)<2.1f) continue;
    V d=add(pick.hover,mul(eye,-1));
    oreYaw=atan2f(d.x,-d.z);orePitch=atan2f(d.y,hypotf(d.x,d.z));
    return;
  }
  assert(false);
}
static void stage_hollow(int view) {
  if(training) front();
  openpage(PLAY);
  generate(1701,1);
  assert(expand_world(4,0));
  Player *p=self();
  third=hideLights=false;
  p->ground=1;
  tracking=0;
  s.tick=2400;
  for(int i=0;i<SHORES;i++) {
    s.far.trials[i]|=4;
    put(shore_x(i,64,100),10,shore_z(i,64,100),SOCKET);
  }
  refresh_sky();
  for(int id=0;id<MOON_BOARDS;id++) {
    const MoonMap *a=moonMaps+id;
    MoonGame *b=s.hollow.game+id;
    p->pos=moon_point(id,24);
    assert(a->par<LEN(galleryRows));
    if(id==8) galleryTick=s.tick;
    for(int j=0;j<a->par;j++) {
      U lengths[MOON_NODES];
      int d=moon_route(a,b->cell,b->petals,lengths).direction;
      assert(d>=0 && moon_turn(p,moon_order(id,1+moon_direction(d,moon_mirror(&s,id)))));
      if(id==8) galleryRows[j]=*b;
      s.tick+=MOON_SLIDE_TICKS;
    }
    assert(moon_done(a,*b));
  }
  assert(wings(&s)==3 && valid_moons(&s));
  p->ttl=0;
  if(view==GLASS_SCOUT) stage_dig();
  if(view==GLASS_MAP) moon_open(8);
  if(view==GLASS_COLONY) third=true;
  if(view==GLASS_ARCH) tracking=HOLLOW_ROUTE;
  if(view!=GLASS_ROLL && view!=GLASS_MAP) galleryTick=s.tick+60;
  s.tick=galleryTick;
  hush_hollows();
}
static void hollow_turn(int view,float a) {
  Player *p=self();
  if(view==GLASS_ARCH) {
    p->pos=v(shore_x(0,64,109)+.5f,6.01f,shore_z(0,64,109)+.5f+8.5f*sinf(a));
    p->yaw=PI*.5f+.58f*sinf(2*a);p->pitch=-.08f+.18f*cosf(3*a);
  } else if(view==GLASS_SCOUT) {
    p->yaw=oreYaw+.49f*sinf(a);p->pitch=orePitch+.14f*cosf(2*a);
  } else {
    if(view==GLASS_MAP || view==GLASS_ROLL) {
      int i=min(moonMaps[8].par-1,(int)((s.tick-galleryTick)/MOON_SLIDE_TICKS));
      s.hollow.game[8]=galleryRows[i];
      moonDesk.version=galleryRows[i].revision;
      moonDesk.confirm=false;moonDesk.hint=-1;
    }
    p->pos=add(moon_point(8,24),v(2.26f*sinf(a),.01f,-2.26f*cosf(a)));
    p->yaw=PI+a;
    p->pitch=view==GLASS_ROLL ? -.74f+.31f*cosf(3*a) : -.16f+.33f*cosf(2*a);
  }
  assert(!blocked(p->pos));
}
