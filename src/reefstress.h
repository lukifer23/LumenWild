#pragma once
enum { REEF_JETTY,REEF_LOST,REEF_HOME,REEF_DASH,REEF_NIGHT,REEF_ALBUM,REEF_CHART,REEF_VIEWS };
#define REEF_LABELS "cove-pier","cove-call","cove-family","shellback","seagrass","cove-log","cove-map"
static void reef_setup(int view) {
  generate_world(1701,1,true);openpage(PLAY);third=view==REEF_HOME;
  kitPin=(BuildPin){0};tracking=0;pattern=SINGLE;
  in[0]=(Cmd){.slot=-1};
  Player *p=self();
  p->pos=v(64.5f,18.01f,82.5f);p->pitch=-.16f;p->yaw=2.30f;
  p->ground=0;p->vy=0;p->ttl=0;
  s.tick=view==REEF_NIGHT ? 3*DAY/4 : 1800;
  if(view>=REEF_HOME) {
    assert(settle_cove(0));
    s.reef.home=7;
    memset(s.reef.site[0],0,sizeof s.reef.site[0]);
    assert(outfit_ready(SHELLBACK));s.outfit[0]=SHELLBACK;
    if(view>=REEF_ALBUM) {
      open_covelog(0,0);covelog.map=view==REEF_CHART;
      memset(depth,0,sizeof depth);
    }
  } else tracking=to_shell(0,view==REEF_LOST);
  assert(valid(&s) && valid_coves(&s,(BlockRead){.blocks=world}));
}
static void reef_turn(int view,float a,int i) {
  if(view>=REEF_ALBUM) {
    cur=(max(0,i)/15)%(YOUNG+1);
    return;
  }
  Player *p=self();
  V q;
  assert(turtle_at(0,view==REEF_LOST,1,&q));
  if(view==REEF_JETTY) p->pos=v(64.5f+.19f*sinf(a),18.01f,82.25f+.64f*cosf(a));
  else if(view==REEF_LOST) p->pos=v(57.63f+.28f*sinf(a),16.01f+.1f*(1+cosf(a)),85.35f+.48f*sinf(a));
  else if(view==REEF_NIGHT) {
    p->pos=v(64.5f+.52f*sinf(2*a),13.18f,88.2f+1.63f*cosf(a));
    q=add(p->pos,v(sinf(a),1.25f,-cosf(a)));
  } else {
    p->pos=v(65.48f+.77f*sinf(a),15.1f+.27f*cosf(a),88.4f+.74f*cosf(a));
    if(view==REEF_DASH) {
      int t=(i+96)%24;
      s.reef.glide[0]=max(0,BURST_TICKS-t);
      s.reef.rest[0]=BURST_WAIT-t;
    }
  }
  V d=add(q,mul(eyes(p),-1));
  p->yaw=atan2f(d.x,-d.z)+.097f*sinf(a*3);
  p->pitch=atan2f(d.y,hypotf(d.x,d.z))+.054f*cosf(a*2);
  p->vy=0;p->ttl=0;
  assert(!blocked(p->pos));
}
