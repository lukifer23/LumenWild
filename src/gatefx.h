#pragma once
// Depth-tested ribbons around the opening, with two counter-moving arcs.
// A lone gate carries a quiet amber trail until it has a destination.
static void gate_scene(Player *cam,float phase) {
  if (!gateCount) return;
  Lens l=lens(cam);
  float a=((s.tick%180)+phase)*(2*PI/90.f);
  for (int i=0;i<gateCount;i++) {
    int k=waystones[i];
    V o=threshold(k);
    o.y+=.96f;
    V offset=add(o,mul(l.eye,-1));
    if (dot(offset,offset)>625 || dot(offset,l.forward)<-.5f) continue;
    bool along=gate_stride(k)==1;
    bool lit=gateCount>1 && !world[k+W*W] && !world[k+2*W*W];
    int n=lit ? 13 : 6;
    for(int j=0;j<n;j++) {
      float t=a-.18f*j;
      float u=.40f*sinf(t),v0=.88f*cosf(t);
      V d=v(along ? u : 0,v0,along ? 0 : u);
      speck(l,add(o,d),j ? .034f : .076f,lit ? TEAL : GOLD,238-14*j);
      if (lit) speck(l,add(o,mul(d,-1)),j ? .034f : .069f,0xbda6ff,235-14*j);
    }
  }
}
// Trigger only on an actual arrival in the authoritative state. A peer
// can block or dismantle the gate after we pressed A in the local menu.
static bool gate_feedback(bool playing) {
  if (awaitingGate<0) return false;
  if (!playing || (D)(s.tick-requestedGate)>75 || !gate_stride(awaitingGate)) {
    awaitingGate=-1;
    return false;
  }
  V q=threshold(awaitingGate);
  if (dist(self()->pos,q)>.8f) return false;
  awaitingGate=-1;
  chime(CHIME_SWEEP,.75f,.6f,0);
  chime(CHIME_READY,.51f,.75f,40);
  chime(CHIME_READY,.51f,1.125f,123);
  chime(CHIME_READY,.53f,1.5f,214);
  for(int i=0;i<28;i++) {
    float a=2*PI*i/28;
    V speed=v(.042f*cosf(a),.03f+.02f*(i%5),.042f*sinf(a));
    V pos=add(q,v(.34f*cosf(a),.5f+.35f*(i%4),.34f*sinf(a)));
    motes[emitted++%LEN(motes)]=(Mote){pos,speed,s.tick,i%2 ? TEAL : 0xc195ff,true};
  }
  return true;
}
