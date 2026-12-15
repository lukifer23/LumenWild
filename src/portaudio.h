#pragma once
// Listen to changes in the accepted snapshot. Several video frames may
// show a tick, and a guest can receive more than one tick in a frame.
static void port_feedback(bool playing) {
  static struct { D seed,tick; int seat; CloudRun run; U spent; bool tracking; } heard;
  CloudRun old=heard.run,*r=s.cloud.run+me;
  U spent=s.cloud.spent[me];
  bool gust=spent>heard.spent;
  bool stale=!heard.tracking || s.seed!=heard.seed || s.tick-heard.tick>45 || me!=heard.seat;
  heard.seed=s.seed; heard.tick=s.tick; heard.seat=me;
  heard.tracking=harbors(); heard.run=*r; heard.spent=spent;
  if(stale || !harbors() || !playing || s.loss || down(me)) return;
  if (gust && s.cloud.gust[me]) {
    chime(CHIME_SAIL,.76f,1.65f,0);
    chime(CHIME_SWEEP,.49f,1.14f,22);
  }
  if(!r->isle) {
    if(old.isle) {
      chime(CHIME_SAIL,.53f,.86f,0);
      cue(FXDeck,.68f,.93f,263);
    }
    return;
  }
  int i=r->isle-1,kind=port_kind(i);
  if(r->isle!=old.isle || r->time<old.time || (old.finished && !r->finished)) {
    chime(CHIME_SAIL,.66f,1,0);
    chime(CHIME_LIGHT,.57f,.75f,66);
    chime(CHIME_LIGHT,.60f,1,182);
    return;
  }
  if(r->finished) {
    if(!old.finished) {
      for(int k=0;k<5;k++) {
        float pitch=(float[]){.75f,1,1.26f,1.5f,2}[k];
        chime(CHIME_LIGHT,.65f,pitch,k*112);
      }
      if(r->reward) {
        chime(CHIME_ENTRY,.52f,.89f,460);
        chime(CHIME_GLINT,.38f,1.1f,696);
      }
    }
    return;
  }
  if (r->marks & ~old.marks) {
    float pitch=three_count(r->marks)==1 ? 1 : 1.26f;
    chime(CHIME_LIGHT,.72f,pitch,0);
    chime(CHIME_LIGHT,.56f,pitch*1.5f,91);
  }
  if(kind==SAFFRON && memcmp(r->dial,old.dial,sizeof r->dial)) {
    cue(FXLatch,.42f,1.17f,0);
    chime(CHIME_GLASS,.55f,old.marks==r->marks ? 1.f : old.marks>r->marks ? .66f : 1.12f,53);
  }
  if(kind==GLACIER && old.slide!=r->slide) {
    if(r->slide) chime(CHIME_RINK,.68f,1.f+.064f*r->slide,0);
    else cue(FXSnow,.53f,1.21f,0);
  }
  if(kind==CINDER_RIFT) {
    Tile c=cloud_center(i);
    for(int j=0;j<3;j++) {
      int state=vent_cycle(r,j);
      if((r->marks&(1<<j)) || vent_cycle(&old,j)==state) continue;
      V q=deck_point(c,ports[kind].mark[j],36);
      float v=limit(1-dist(self()->pos,q)/13,0,1);
      if(v<.05f) continue;
      if(state==VENT_WARN) {
        chime(CHIME_ARMOR,.6f*v,1.35f,0);
        chime(CHIME_ARMOR,.5f*v,1.1f,174);
      } else if(state==VENT_HOT) chime(CHIME_STEAM,.78f*v,.99f,0);
      else chime(CHIME_READY,.42f*v,.84f,0);
    }
    if(r->strikes>old.strikes) chime(CHIME_BARK,.75f,.82f,0);
  }
  if(kind==REEF) {
    if(r->strikes>old.strikes) {
      chime(CHIME_SPRAY,.69f,.85f,0);
      cue(FXDeck,.61f,.85f,259);
    }
    if (r->breath>=120 && old.breath<120) {
      chime(CHIME_ALARM,.56f,.9f,0);
      chime(CHIME_ALARM,.54f,1.1f,183);
    } else if(r->breath && (old.breath==0 || r->breath/39>old.breath/39))
      chime(CHIME_DIVE,.42f,1.12f-.0022f*r->breath,0);
  }
}
