#pragma once
// A Y exchange can finish under the conversation while simulation is
// paused. Play the flourish there, keep the burst for the first frame
// back on the island. Read the host's rank, never the local button.
typedef struct {
  int rank[2],pending[2];
  D seed,last;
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
static void town_feedback(TownEvents *e) {
  bool playing=page==PLAY && !s.loss && !down(me) && !sky.active && !training;
  bool listening=playing || page==TALK || (page==BOOK && tradeReturn>=0);
  bool fresh=listening && e->ready && s.seed==e->seed;
  bool ambient=playing && e->walking && fresh && e->last!=s.tick && s.tick-e->last<10;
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
