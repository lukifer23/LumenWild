#pragma once
static void lamp_sparks(V q,int count,float spread,D tint,bool glow) {
  for(int i=0;i<count;i++) {
    float a=2.4f*i;
    V speed=v(cosf(a)*spread,.06f+.015f*(i%6),sinf(a)*spread);
    motes[emitted++%LEN(motes)]=(Mote){q,speed,s.tick,i%3 ? tint : glow ? WHITE : 0x7c463a,glow};
  }
}
// Several simulation ticks can share a present. Consume each event
// once and keep the warning audible over the tail of the last swing.
static void watch_feedback(void) {
  if (!on_watch() || !watchRun.cues) return;
  unsigned events=watchRun.cues;
  watchRun.cues=0;
  V top=add(watch_center(),v(0,1.97f,0));
  if(events&LAMP_FALL) {
    lamp_sparks(top,17,.085f,PINK,true);
    chime(CHIME_CRACK,1.02f,watchRun.health<=2 ? .74f : .94f,0);
  }
  if(events&LAMP_MEND) {
    lamp_sparks(top,16,.057f,TEAL,true);
    chime(CHIME_MEND,.92f,1,0);
  }
  if(events&LAMP_BREACH) {
    lamp_sparks(watchRun.cracks,14,.055f,0xf0b264,false);
    cue(FXSplit,.71f,.93f,25);
  }
  if(events&LAMP_OUT) {
    chime(CHIME_GATE,.91f,.68f,155);
    chime(CHIME_GATE,.74f,.51f,390);
  } else if(events&LAMP_WIN) {
    lamp_sparks(top,24,.106f,GOLD,true);
    chime(CHIME_MEND,.85f,1,114);
    chime(CHIME_MEND,.59f,1.5f,334);
    chime(CHIME_READY,.71f,1.33f,560);
  } else if(events&LAMP_GATE) {
    chime(CHIME_GATE,.87f,1,0);
    chime(CHIME_GATE,.50f,1.5f,87);
  } else if(events&LAMP_REST) chime(CHIME_MEND,.66f,.89f,153);
  else if(events&LAMP_COUNT) cue(FXChink,.55f,1.08f,0);
}
