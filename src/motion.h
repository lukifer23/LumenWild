#pragma once
// Presentation history stays outside saves and network snapshots. Sample
// displacement once per observed simulation tick, even at high frame rates.
typedef struct {
  V pos;
  D tick;
  float phase, speed, forward, side, landing, wing, arm;
  bool valid, grounded, wet, rising;
} Motion;
static Motion motion[N],lastMotion[N];
static float poseFraction=1;
static Motion pose_at(int id) {
  Motion out=motion[id], prev=lastMotion[id];
  if (poseFraction>=1 || !prev.valid || !out.valid || (D)(out.tick-prev.tick)!=1 ||
      dist(out.pos,prev.pos)>1.4f) return out;
  float f=1-poseFraction;
  out.phase+=remainderf(prev.phase-out.phase,2*PI)*f;
  out.forward+=(prev.forward-out.forward)*f;
  out.side+=(prev.side-out.side)*f;
  out.speed+=(prev.speed-out.speed)*f;
  out.landing+=(prev.landing-out.landing)*f;
  out.wing+=(prev.wing-out.wing)*f;
  out.arm+=(prev.arm-out.arm)*f;
  return out;
}
enum { STEP_SOUND=1, LAND_SOUND=2, SPLASH_SOUND=4, SAIL_SOUND=8, JUMP_SOUND=16 };
static bool sailing(Player *p) {
  return get(p->pos)!=SEA && (p->fly ||
    (!p->ground && p->vy==-.075f && can_glide()));
}
static int observe(Motion *m, Player *p) {
  if (!p->active) { m->valid=false; return 0; }
  V d=add(p->pos,mul(m->pos,-1));
  float travel=hypotf(d.x,d.z);
  D dt=s.tick-m->tick;
  bool wet=get(p->pos)==SEA, wing=sailing(p);
  bool rising=!wet && !p->fly && p->vy>.18f;
  if (!m->valid || dt>8 || travel>(s.far.sailing[p-s.p] ? .71f : p->fly ? .56f : .36f)*dt+.02f || fabsf(d.y)>1.1f*dt+.02f) {
    *m=(Motion){.valid=true,.tick=s.tick,.pos=p->pos,.grounded=p->ground,
                .wet=wet,.wing=wing,.rising=rising};
    return 0;
  }
  if (!dt) return 0;
  int events=0;
  float blend=1-powf(.64f,dt);
  float speed=wet || p->fly || !p->ground ? 0 : limit(travel/(dt*.131f),0,1.4f);
  float k=speed/fmaxf(.0001f,travel);
  float sa=sinf(p->yaw),ca=cosf(p->yaw);
  m->forward+=((d.x*sa-d.z*ca)*k-m->forward)*blend;
  m->side+=((d.x*ca+d.z*sa)*k-m->side)*blend;
  m->speed+=(speed-m->speed)*blend;
  if (m->speed<.002f) m->forward=m->side=m->speed=0;
  if (p->ground || wet) {
    // Shorter steps at a walk, longer at a run. The trailing foot leaves
    // the ground as the opposite foot reaches the end of its arc.
    float before=m->phase;
    m->phase+=travel*PI/(wet ? 1.55f : 1.03f+.29f*speed);
    if (fl((before+PI*.5f)/PI)!=fl((m->phase+PI*.5f)/PI)) events|=STEP_SOUND;
    m->phase=fmodf(m->phase,2*PI);
  }
  m->landing*=powf(.65f,dt);
  if (!m->grounded && p->ground && !wet && !m->wet && !p->fly && d.y<-.035f) {
    m->landing=limit(-d.y*4,.3f,1);
    events=LAND_SOUND;
  }
  if (wet!=m->wet) events=SPLASH_SOUND;
  if (rising && !m->rising && d.y>0) events|=JUMP_SOUND;
  if (wing && m->wing<.01f) events|=SAIL_SOUND;
  m->wing+=((float)wing-m->wing)*blend;
  if (m->wing<.01f) m->wing=0;
  m->arm+=((p->mine ? .75f+.25f*sinf(s.tick*.85f) : 0)-m->arm)*blend;
  m->grounded=p->ground;
  m->rising=rising;
  m->wet=wet;
  m->pos=p->pos;
  m->tick=s.tick;
  return events;
}
