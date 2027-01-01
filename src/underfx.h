#pragma once
// Every trap is heard before it lands, from the same clock that moves it.
static void under_feedback(bool playing) {
  static D last;
  static U phase,clang,flash,opened,gear,fall[PADS];
  const Under *u=&s.under;
  V o=self()->pos;
  int room=playing ? under_room(o) : -1;
  if (!u->built || s.tick==last) return;
  last=s.tick;
  if (room==DART_HALL) for (int b=0;b<BANDS;b++) {
    float near=limit(1-fabsf(o.z-dart_z(b,1))/9,0,1);
    int t=dart_clock(b);
    if (t<2 && near>0) cue(FXLatch,.45f*near,1.25f,0);
    if ((t==DART_WARN || t==DART_WARN+1) && near>0) { cue(FXTurn,.7f*near,1.6f,0);cue(FXChip,.5f*near,1.4f,330); }
  }
  if (room==CRUSHERS) for (int i=0;i<BARS;i++) {
    float near=limit(1-fabsf(o.z-bar_z(i)-1)/12,0,1);
    int t=bar_clock(i);
    if (t/2==BAR_WARN/2 && near>0) cue(FXCreak,.6f*near,.7f,0);
    if (t/2==(BAR_DROP+4)/2 && near>0) { cue(FXThud,near,.55f,0);cue(FXRockfall,.6f*near,.7f,20); }
  }
  for (int i=0;i<PADS;i++) {
    if (room==BROKEN_FLOOR && u->fall[i] && !fall[i]) cue(FXCreak,.6f,1.2f,0);
    if (room==BROKEN_FLOOR && u->fall[i]>PAD_DROP && fall[i]<=PAD_DROP) cue(FXSplit,.8f,.8f,0);
    fall[i]=u->fall[i];
  }
  if (room==DEEP_HALL || room==DEEP_VAULT) {
    if (u->phase!=phase) {
      if (u->phase==STALKS && !phase) { cue(FXCreak,1,.45f,0);cue(FXForge,1,.6f,180); }
      if (u->phase==WINDS) cue(delver_move()==DO_RUSH ? FXForge : FXCreak,.9f,delver_move()==DO_ROCKS ? .6f : .85f,0);
      if (u->phase==RUSHES) cue(FXDig,1,.6f,0);
      if (u->phase==QUAKES || (u->phase==OPENS && phase==WINDS)) { cue(FXRockfall,1,.6f,0);cue(FXThud,1,.5f,20); }
      if (u->phase==OPENS) cue(FXWater,.6f,1.5f,60);
      if (!u->phase && u->rest>(D)s.days) { chime(CHIME_TRAIL,.8f,.9f,0);chime(CHIME_TRAIL,.8f,1.2f,200);chime(CHIME_TRAIL,.8f,1.6f,400); }
    }
    if (u->clang>clang) { cue(FXSetStone,.8f,1.5f,0);cue(FXChink,.6f,.72f,25); }
    if (u->flash>flash) {
      cue(FXChink,.8f,1,0);cue(FXHard,.7f,.8f,20);
      for (int j=0;j<14;j++) motes[emitted++%LEN(motes)]=(Mote){add(u->pos,v(0,1.5f,0)),
        v(.09f*cosf(j*2.4f),.07f+.02f*(j%4),.09f*sinf(j*2.4f)),s.tick,j&1 ? 0xffd070 : 0xff7a35,true};
    }
  }
  if (playing && u->opened>opened && (u->opened&WAY_OPEN)) { cue(FXForge,.7f,1,0);chime(CHIME_TRAIL,.7f,1,120); }
  if (playing && u->gear[me]>gear) { chime(CHIME_TRAIL,.8f,1.1f,0);chime(CHIME_TRAIL,.8f,1.5f,170); }
  phase=u->phase;clang=u->clang;flash=u->flash;opened=u->opened;gear=u->gear[me];
}
