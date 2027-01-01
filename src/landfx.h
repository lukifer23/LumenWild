#pragma once
// Sparks over magma, fireflies over the fen, and the mountain's breath.
static void land_feedback(bool playing) {
  static int lit=-1;
  static D owner;
  static U gift;
  static bool venting;
  if (!new_land() || !playing) { lit=-1;venting=false;return; }
  int n=wicks_lit();
  if (owner!=s.seed) { owner=s.seed;lit=-1; }
  if (lit>=0 && n>lit) {
    chime(CHIME_TRAIL,.7f,.8f+.14f*n,0);
    cue(s.land.style==EMBERFALL ? FXForge : FXSetGlass,.8f,.7f,40);
    if (n==WICKS) chime(CHIME_TRAIL,.7f,1.5f,240);
  }
  if (lit>=0 && s.land.gift[me]>gift) { chime(CHIME_TRAIL,.8f,1.2f,0);chime(CHIME_TRAIL,.7f,1.6f,160); }
  lit=n;gift=s.land.gift[me];
  V o=self()->pos;
  if (s.land.style==EMBERFALL) {
    float near=limit(1-hypotf(o.x-PEAK_X-7.5f,o.z-PEAK_Z-.5f)/20,0,1);
    bool on=breathing();
    if (on && !venting && near>0) { cue(FXWater,.8f*near,.5f,0);cue(FXSnow,.7f*near,.55f,60); }
    venting=on;
    if (s.land.burn[me]==BURN_EVERY/2 && floor_under(self())==MAGMA) cue(FXWater,.5f,1.7f,0);
  }
  if (!liveEffects || s.tick%3) return;
  // One short probe each time. It lands on glowing rock only nearby.
  D r=dice();
  int x=fl(o.x)+(int)(r%19)-9,z=fl(o.z)+(int)((r>>8)%19)-9;
  if (!inside(x,1,z)) return;
  if (s.land.style==EMBERFALL) {
    for (int y=min(H-2,fl(o.y)+4);y>max(1,fl(o.y)-7);y--) if (at(x,y,z)==MAGMA && at(x,y+1,z)==AIR) {
      motes[emitted++%LEN(motes)]=(Mote){v(x+.5f,y+1.05f,z+.5f),
        v((int)((r>>16)%9)*.004f-.016f,.06f+.006f*((r>>20)%7),(int)((r>>24)%9)*.004f-.016f),s.tick,r&1 ? 0xffc04a : 0xff6a2a,true};
      break;
    }
  } else if (sun()<.5f) {
    int y=skyline[x+z*W];
    if (y<H-3 && abs(y-fl(o.y))<7) motes[emitted++%LEN(motes)]=(Mote){v(x+.5f,y+.5f+.2f*((r>>16)%6),z+.5f),
        v(.02f*sinf(r),.012f,.02f*cosf(r)),s.tick,0xc6ff7a,true};
  }
}
