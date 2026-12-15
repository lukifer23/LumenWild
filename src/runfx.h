#pragma once
// The local and tethered games both observe confirmed movement. Store a
// baseline across menus so loading a completed lap cannot award it twice.
typedef struct {
  D seed,tick;
  CourseRun lap[N];
  uint16_t serial[N];
  int seat;
  bool playing;
} RunEvents;
static void bell_spray(D tile,D hue,int count,float loft) {
  V q=paw_center(tile);
  for(int i=0;i<count;i++) {
    float a=2*PI*i/count;
    V ray=v(cosf(a),0,sinf(a));
    V pos=add(q,add(mul(ray,.27f),v(0,.061f+.097f*(i%3),0)));
    V vel=add(mul(ray,.031f+.007f*(i%4)),v(0,loft+.012f*(i%3),0));
    motes[emitted++%LEN(motes)]=(Mote){pos,vel,s.tick,i%4 ? hue : WHITE,true};
  }
}
static void mat_feedback(PadContact a,float gain) {
  bool spring=a.kind==MAT_LEAP || a.kind==MAT_BOUNCE;
  if(spring) {
    bool leap=a.kind==MAT_LEAP;
    chime(CHIME_SPRING,.67f*gain,leap ? 1.45f : .97f,0);
    chime(CHIME_CATCH,.48f*gain,1.26f,0);
    bell_spray(a.pad,PINK,12,leap ? .156f : .092f);
  } else {
    chime(CHIME_CATCH,.68f*gain,a.kind==MAT_CATCH ? .94f : .81f,0);
    cue(FXSoft,.30f*gain,1.06f,27);
    bell_spray(a.pad,a.kind==MAT_CATCH ? PINK : WHITE,7,.035f);
  }
}
static void clock_fanfare(bool record,float gain) {
  static const float best[]={1,1.25f,1.5f,2,2.5f};
  for(int i=0;i<(record ? 5 : 3);i++)
    chime(CHIME_GONG,.61f*gain,best[i],i*84);
  chime(CHIME_CATCH,.37f*gain,1.34f,0);
  if(record) chime(CHIME_GONG,.39f*gain,1,336);
}
static void bell_events(CourseRun prev,CourseRun now,float gain) {
  bool same=prev.mode && prev.lap.origin==now.lap.origin &&
      prev.lap.layout==now.lap.layout && prev.mode<=now.mode &&
      now.lap.ticks>=prev.lap.ticks;
  int old=same ? prev.mode : RUN_NONE;
  if(!now.mode) {
    if(prev.mode && prev.mode<RUN_DONE) chime(CHIME_FADE,.45f*gain,1.2f,0);
    return;
  }
  if(old==RUN_NONE && now.mode==RUN_WAIT) chime(CHIME_TURN,.58f*gain,1.18f,0);
  if(old<RUN_READY && now.mode==RUN_READY) {
    chime(CHIME_GONG,.49f*gain,.75f,0);
    chime(CHIME_GONG,.53f*gain,1,95);
    bell_spray(now.lap.origin,TEAL,10,.074f);
  }
  if(old<RUN_LIVE && now.mode==RUN_LIVE) chime(CHIME_TURN,.62f*gain,1.56f,0);
  int total=rung_count(now.lap.order),first=same ? rung_count(prev.lap.order) : 0;
  if(total>first) {
    static const float scale[]={1,1.125f,1.25f,1.5f,1.66667f,2,2.25f,2.5f};
    RunCourse c=live_course(now.lap.origin);
    if(layout_matches(&now.lap,&c)) for(int n=first;n<total;n++) {
      int id=ring_order(now.lap.order,n);
      chime(CHIME_GONG,.78f*gain,scale[n],(n-first)*54);
      bell_spray(c.bell[id],GOLD,12,.11f);
    }
  }
  if(old<RUN_DONE && now.mode>=RUN_DONE) {
    bool best=now.mode==RUN_BEST;
    clock_fanfare(best,gain);
    bell_spray(now.lap.origin,best ? GOLD : TEAL,best ? 26 : 18,.146f);
  }
}
static void race_feedback(RunEvents *e) {
  bool playing=page==PLAY && !sky.active && !training && !s.loss && !down(me);
  bool watch=playing && e->playing && e->seat==me && e->seed==s.seed && s.tick-e->tick<16;
  for(int i=0;i<N;i++) {
    CourseRun r=s.runs.run[i],old=e->lap[i];
    PadContact a=s.runs.pad[i];
    bool pad=a.kind && e->serial[i]!=a.serial;
    if(watch && s.p[i].active && (pad || old.mode!=r.mode || old.lap.order!=r.lap.order)) {
      float gain=i==me ? 1 : .58f*limit(1-dist(self()->pos,s.p[i].pos)/13,0,1);
      if(gain>.04f) {
        if(pad) mat_feedback(a,gain);
        bell_events(old,r,gain);
      }
    }
    e->serial[i]=a.serial;
    e->lap[i]=r;
  }
  e->seed=s.seed;e->tick=s.tick;e->seat=me;e->playing=playing;
}
