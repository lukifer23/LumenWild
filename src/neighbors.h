#pragma once
// Work schedules and hit boxes stay at the latest authoritative tick.
// Interpolate the walk and the turn separately. A worker who stops at
// the player should settle their feet even halfway along a garden bed.
typedef struct { V pos; float yaw,stride,pace; } Footfall;
typedef struct { Footfall from,to; D tick; bool valid; } WorkerGait;
static WorkerGait workerGaits[4];
static void watch_neighbors(bool playing,bool same) {
  for(int i=0;i<LEN(workerGaits);i++) {
    WorkerGait *walk=workerGaits+i;
    Mob *m=s.crit+6+i;
    if (!playing || !neighbor_on(&s,i)) { walk->valid=false;continue; }
    D dt=s.tick-walk->tick;
    float travel=dist(m->pos,walk->to.pos);
    if (!same || !walk->valid || dt>3 || travel>.15f*dt+.001f) {
      Footfall stand={m->pos,m->a,0,0};
      *walk=(WorkerGait){stand,stand,s.tick,true};
    } else if(dt) {
      Footfall a=walk->to;
      float angle=remainderf(m->a-a.yaw,2*PI);
      float turn=limit(angle,-.38f*dt,.38f*dt);
      float pace=limit(travel/(.043f*dt),0,1);
      walk->from=a;
      walk->to=(Footfall){m->pos,remainderf(a.yaw+turn,2*PI),remainderf(a.stride+travel*4.8f,2*PI),
                         a.pace+limit(pace-a.pace,-.3f*dt,.33f*dt)};
      walk->tick=s.tick;
    }
  }
}
static float worker_pose(Mob *m,int id) {
  WorkerGait *walk=workerGaits+(id-6);
  if (!walk->valid || walk->tick!=s.tick || dist(m->pos,walk->to.pos)>.001f)
    return m->wait ? 0 : sinf((m->pos.x+m->pos.z)*PI)*.51f;
  float f=1-poseFraction;
  Footfall a=walk->from,b=walk->to;
  V feet=add(b.pos,mul(add(a.pos,mul(b.pos,-1)),f));
  if(f && !terrain_overlap(feet,body(m))) m->pos=feet;
  m->a=b.yaw+remainderf(a.yaw-b.yaw,2*PI)*f;
  float phase=b.stride+remainderf(a.stride-b.stride,2*PI)*f;
  return sinf(phase)*.54f*(b.pace+(a.pace-b.pace)*f);
}
// Hand tools swing with the worker's wrist. Raise the bail as the
// gardener tips the copper can and let each drop fall from its spout.
static void watering_can(Lens l,Joint hand,float pour,float beat) {
  Joint can=pivot(hand,0,0,.105f,-.34f*pour);
  cube(l,can,0,-.078f,0,.249f,.204f,.246f,0xa44936);
  cube(l,can,0,-.056f,0,.262f,.111f,.252f,0xe28850);
  cube(l,can,0,.029f,0,.275f,.036f,.262f,GOLD);
  cube(l,can,0,.049f,0,.203f,.018f,.194f,0x36c3d2);
  cube(l,can,0,.206f,0,.22f,.034f,.033f,0x71363a);
  for(int i=-1;i<=1;i+=2) cube(l,can,i*.093f,.124f,0,.032f,.138f,.031f,0x75383a);
  Joint spout=pivot(can,0,-.091f,.12f,.30f);
  cube(l,spout,0,0,.134f,.062f,.064f,.287f,0xc05e3b);
  cube(l,spout,0,0,.27f,.116f,.108f,.072f,GOLD);
  if (pour<=.4f) return;
  V start=local_point(spout,0,0,.32f);
  for(int i=0;i<3;i++) {
    float progress=fmodf(beat+18+i*6,18)/18;
    V q=add(start,mul(hand.forward,.18f*progress));
    q.y-=.23f*progress+.56f*progress*progress;
    if (solid(get(q))) continue;
    cube(l,upright(q,0),0,0,0,.055f,.08f,.055f,i==1 ? WHITE : TEAL);
  }
}
static void kitchen_spoon(Lens l,Joint hand,float reach) {
  Joint spoon=pivot(hand,0,-.033f,0,.31f-.62f*reach);
  cube(l,spoon,0,.024f,.114f,.049f,.047f,.401f,0x945035);
  cube(l,spoon,0,.024f,-.099f,.071f,.072f,.05f,GOLD);
  cube(l,spoon,0,.018f,.346f,.138f,.064f,.169f,0xce8442);
  cube(l,spoon,0,.02f,.371f,.092f,.066f,.072f,0xfff1ae);
}
// Colored rosettes match the food in the book. Wear one even after
// closing the game and returning on another day.
static void favor_pin(Lens l,Joint head,int d) {
  Joint pin=bank(pivot(head,-.142f,.337f,.264f,0),PI*.25f);
  cube(l,pin,0,0,0,.141f,.141f,.052f,0x49243b);
  cube(l,pin,0,0,.026f,.11f,.11f,.052f,GOLD);
  cube(l,pin,0,0,.054f,.077f,.077f,.042f,dishes[d].color);
  cube(l,pin,.016f,.018f,.076f,.024f,.026f,.008f,WHITE);
}
