#pragma once
// Trigger audio from transitions in the confirmed simulation. Counting
// frames would double cues on the native panel or miss them on a guest.
static void court_feedback(bool playing) {
  static Hunt prev;
  static int seat;
  static D seed,tick;
  const Hunt *h=&s.hunt;
  bool fresh=s.seed!=seed || me!=seat || s.tick-tick>45;
  seat=me; seed=s.seed; tick=s.tick;
  if (!playing || fresh || !h->entered) { prev=*h; return; }
  bool wasIn=prev.party&(1<<me);
  if (challenging(me)) {
    int i=h->area-1;
    float key=(float[]){1.25f,.94f,1.12f,.76f}[i];
    if (!wasIn) {
      chime(CHIME_ARMOR,.82f,.81f,0);
      chime(CHIME_FIT,.63f,key,112);
    }
    if (h->phase!=prev.phase || !wasIn) {
      switch(h->phase) {
      case WINDUP:
        chime(CHIME_ALARM,.69f,key,0);
        chime(CHIME_ALARM,.47f,key*1.122f,175);
        break;
      case RELEASING:
        chime(CHIME_ICE+i,.87f,1,0);
        cue((enum Cue[]){FXShatter,FXCreak,FXWater,FXSplit}[i],.55f,.86f,36);
        break;
      case WEAK:
        chime(CHIME_BURST,.49f,.78f,0);
        chime(CHIME_READY,.46f,1.17f,74);
        break;
      }
    }
    if (h->phase==WINDUP && h->timer<=8 && (prev.phase!=WINDUP || prev.timer>8))
      chime(CHIME_ARMOR,.52f,1.79f,0);
  }
  if (wasIn && !challenging(me)) {
    int i=prev.area-1;
    if ((h->won&(1<<i)) && h->cleared!=prev.cleared && s.tick-h->cleared<45) {
      for(int n=0;n<5;n++) {
        float pitch=(float[]){.75f,.944f,1.125f,1.5f,1.875f}[n];
        chime(n==4 ? CHIME_READY : CHIME_FIT,.71f,pitch,94*n);
      }
      for(int n=0;n<36;n++) {
        float a=n*2.4f;
        V start=add(s.crit[GUARDIAN].pos,v(0,1,0));
        V vel=v(cosf(a)*.137f,.045f+.036f*(n%6),sinf(a)*.137f);
        motes[emitted++%LEN(motes)]=(Mote){start,vel,s.tick,n%3 ? keepers[i].glow : WHITE,true};
      }
    } else if (!down(me) && !(h->won&~prev.won))
      chime(CHIME_SURF,.44f,.64f,0);
  }
  if (wasIn && h->vitality[me]<prev.vitality[me] && (h->struck&(1<<me)))
    cue(FXBruise,.73f,.96f,0);
  const Relics *r=&h->relic[me],*old=&prev.relic[me];
  if (r->burst>old->burst) {
    chime(CHIME_ICE,.49f,1.19f,0);
    chime(CHIME_SWEEP,.33f,1.53f,56);
  }
  if (r->saved>old->saved) {
    chime(CHIME_BARK,.66f,.97f,0);
    for(int n=0;n<3;n++) chime(CHIME_READY,.59f,.69f+.23f*n,120+n*78);
  }
  if (r->echo>old->echo) chime(CHIME_OWL,.32f,1.85f,51);
  if (r->bubbles && !old->bubbles) chime(CHIME_SPRAY,.34f,1.55f,0);
  prev=*h;
}
