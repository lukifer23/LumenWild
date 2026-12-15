#pragma once
// A Y exchange can finish under the conversation while simulation is
// paused. Play the flourish there, keep the burst for the first frame
// back on the island. Read the host's rank, never the local button.
typedef struct {
  int rank[2],pending[2];
  D seed,last,served[N],favors,thanks;
  bool ready,walking;
} TownEvents;
static void project_music(int town,int rank) {
  float root=town ? 1.125f : 1;
  if (rank==1) {
    chime(CHIME_PUMP,.49f,root,0);
    chime(CHIME_DROP,.61f,root,152);
    chime(CHIME_DROP,.54f,1.5f*root,303);
  } else if (rank==2) {
    cue(FXSetGlass,.39f,1.25f,0);
    chime(CHIME_OVEN,.49f,root,72);
    chime(CHIME_OVEN,.52f,root*1.25f,244);
  } else {
    chime(CHIME_SPOON,.56f,root*.75f,0);
    chime(CHIME_SPOON,.6f,root,121);
    chime(CHIME_SPOON,.6f,root*1.25f,241);
    if (rank==LEN(projects)) {
      chime(CHIME_OVEN,.52f,root,367);
      chime(CHIME_GLINT,.37f,root*1.5f,469);
    }
  }
}
// Each planted foot passes through a straight leg twice per stride.
// Read distance actually covered by the worker, including a sidestep.
// Snapping to a new world or a stale network pose has zero stride.
static void lane_footfalls(void) {
  V ear=eyes(self());
  if(get(ear)==SEA) return;
  for(int i=0;i<LEN(workerGaits);i++) {
    WorkerGait *g=workerGaits+i;
    if(!g->valid || g->tick!=s.tick || !visible_mob(s.crit+6+i)) continue;
    Footfall a=g->from,b=g->to;
    if((a.stride<0)==(b.stride<0) || b.pace<.2f) continue;
    float range=dist(b.pos,self()->pos);
    if(range>=8.f) continue;
    float side=b.stride<0 ? .14f : -.14f;
    V foot=add(b.pos,v(cosf(b.yaw)*side,.08f,sinf(b.yaw)*side));
    if(trace(ear,add(foot,mul(ear,-1)),.99f,BODY_RAY).k>=0) continue;
    int ground=get(add(foot,v(0,-.18f,0)));
    if(!solid(ground)) continue;
    surface(ground,WALK_ON,.196f*b.pace*(1-range/8.f));
    if(range<5.5f && (ground==GRASS || ground==SNOW || ground==DIRT || ground==SAND)) {
      V kick=mul(add(a.pos,mul(b.pos,-1)),.35f);
      for(int n=-1;n<=1;n+=2) {
        V drift=add(kick,v(.009f*n,.042f+.009f*n,.017f*n));
        D color=lit(tint[ground],n<0 ? 217 : 300);
        motes[emitted++%LEN(motes)]=(Mote){foot,drift,s.tick,color,false};
      }
    }
  }
}
static void town_feedback(TownEvents *e) {
  bool playing=page==PLAY && !s.loss && !down(me) && !sky.active && !training;
  bool listening=playing || page==COOKBOOK || page==TALK || (page==BOOK && tradeReturn>=0);
  watch_neighbors(playing,e->walking && e->seed==s.seed);
  if (page==PLANS && gift_plan(cur)) listening=true;
  bool fresh=listening && e->ready && s.seed==e->seed;
  bool ambient=playing && e->walking && fresh && e->last!=s.tick && s.tick-e->last<10;
  if(ambient) lane_footfalls();
  // A menu confirmation by a guest can fail at the host. The steam,
  // clink and star shower follow a real serving in the island snapshot.
  for(int i=0;i<N;i++) {
    Cook *c=s.cook+i;
    bool ate=fresh && c->served>e->served[i] && c->left && s.p[i].active;
    e->served[i]=c->served;
    if (!ate || (!playing && i!=me)) continue;
    V pos=add(s.p[i].pos,v(0,1.34f,0));
    float volume=i==me ? 1 : limit(1-dist(eyes(self()),pos)/9,0,1);
    if (volume<.08f) continue;
    cue(FXRustle,.48f*volume,1.14f,0);
    chime(CHIME_SPOON,.4f*volume,.85f,90);
    chime(CHIME_OVEN,.51f*volume,1+.16f*c->stars,213);
    if (i==me && c->stars==FLIPS) chime(CHIME_GLINT,.39f,1.4f,348);
    for(int j=0;j<15;j++) {
      float a=j*2.4f;
      V velocity=v(.051f*cosf(a),.061f+.012f*(j%5),.051f*sinf(a));
      V q=add(pos,v(.47f*cosf(a),0,.47f*sinf(a)));
      D color=j%3 ? dishes[c->meal-1].color : GOLD;
      motes[emitted++%LEN(motes)]=(Mote){q,velocity,s.tick,color,true};
    }
  }
  if (!fresh) e->thanks=0;
  // Celebrate the host's first confirmation. If it happened over the
  // portrait, save the paper stars for the return to the street.
  for(int d=0;d<DISHES;d++) {
    D bit=1u<<d;
    V q=s.crit[6+d].pos;
    if(fresh && (s.favors&~e->favors&bit)) {
      if (tracking==VISIT_ROUTE+d) tracking=0;
      if(dist(self()->pos,q)<12) {
        float pitch=(float[]){.75f,.94f,1.125f,1.25f}[d];
        chime(CHIME_SPOON,.52f,pitch,0);
        chime(CHIME_DROP,.53f,pitch*1.25f,92);
        chime(CHIME_GLINT,.6f,pitch*1.5f,193);
        e->thanks|=bit;
      }
    }
    if (playing && (e->thanks&bit)) {
      e->thanks&=~bit;
      if(dist(self()->pos,q)>12) continue;
      for(int j=0;j<16;j++) {
        float a=2*PI*j/16;
        V rise=v(.039f*cosf(a),.046f+.019f*(j%3),.039f*sinf(a));
        D ink=j%2 ? GOLD : dishes[d].color;
        motes[emitted++%LEN(motes)]=(Mote){add(q,v(0,1.96f,0)),rise,s.tick,ink,true};
      }
    }
  }
  e->favors=s.favors;
  for(int town=0;town<2;town++) {
    int rank=s.trust[town];
    if (!fresh || rank<e->rank[town]) e->pending[town]=0;
    if (fresh && rank>e->rank[town]) {
      project_music(town,rank);
      e->pending[town]=rank;
    }
    e->rank[town]=rank;
    if (playing && e->pending[town]) {
      int baker=projects[e->pending[town]-1].role==BAKER;
      V pos=s.crit[6+2*town+baker].pos;
      if (dist(pos,self()->pos)<16) for(int i=0;i<24;i++) {
        float a=i*2.4f;
        V velocity=v(.063f*cosf(a),.08f+.009f*(i%9),.063f*sinf(a));
        D c=i%2 ? GOLD : town ? PINK : TEAL;
        motes[emitted++%LEN(motes)]=(Mote){add(pos,v(0,1.9f,0)),velocity,s.tick,c,true};
      }
      e->pending[town]=0;
    }
    if (!rank || !ambient || e->last/90==s.tick/90) continue;
    V pos=v(lane_x(6+2*town)+.5f,21.7f,63.1f);
    V d=add(pos,mul(eyes(self()),-1));
    float vol=limit(1-sqrtf(dot(d,d))/10,0,1);
    if (vol>.08f && mill_turns(town) && trace(eyes(self()),d,.98f,BODY_RAY).k<0) {
      chime(CHIME_PUMP,.36f*vol,.85f+.07f*(s.tick/90%4),0);
      if (s.tick/90%3==1) chime(CHIME_DROP,.22f*vol,1.2f,181);
    }
  }
  e->seed=s.seed;e->ready=listening;e->walking=playing;e->last=s.tick;
}
