#pragma once
// Observe the host's changes rather than controller intent. A portrait
// can pause a solo world, so the reward can arrive on the *same* tick.
typedef struct {
  Bond prior;
  D hearts;
  bool happy;
} GrazerEcho;
static GrazerEcho animalFx[HERD];
static void paw_dust(V q,D color,int count,bool low) {
  for(int j=0;j<count;j++) {
    D r=hash(s.tick+41+j*873u);
    float a=r%212*(2*PI/212);
    bool star=!low || j%2;
    V w=v(.048f*sinf(a),star ? .04f+.006f*(r%5) : .103f+.015f*(r%4),.048f*cosf(a));
    motes[emitted++%LEN(motes)]=(Mote){q,w,s.tick,j%3 ? color : GOLD,star};
  }
}
static void grazer_feedback(void) {
  static D tick,seed;
  static bool ready;
  bool current=page==PLAY || page==COMPANIONS || (page==NAME_ENTRY && entry.origin==COMPANIONS);
  current=current && !training && !sky.active && !s.loss;
  bool listen=current && ready && seed==s.seed && s.tick-tick<25;
  ready=current;
  seed=s.seed;
  D elapsed=s.tick-tick;
  tick=s.tick;
  for(int i=0;i<HERD;i++) {
    GrazerEcho *e=animalFx+i;
    Bond old=e->prior;
    const Bond *b=s.herd+i;
    e->prior=*b;
    if (!listen || !b->order || s.tick-e->hearts>30) e->happy=false;
    if (!listen || !b->order) continue;
    Mob m=s.crit[i];
    float range=dist(self()->pos,m.pos);
    float vol=limit(1-range/15,0,1),pitch=.89f+.064f*wool_kind(i);
    if (vol<.04f) continue;
    V high=add(m.pos,v(0,.84f,0));
    V low=add(m.pos,v(0,.11f,0));
    bool found=b->order==POINTING && old.order!=POINTING;
    bool charged=b->walked==TRAIL_FULL && old.walked<TRAIL_FULL;
    bool taken=old.order==POINTING && b->order==LEADING && !b->walked;
    if (!old.order || taken || b->gifts<old.gifts) {
      e->happy=true; e->hearts=tick;
      paw_dust(high,ribbons[b->collar],12,false);
      cue(FXRustle,.42f*vol,1.18f,0);
      chime(CHIME_COLLAR,.58f*vol,pitch,7);
      if (taken) {
        chime(CHIME_READY,.66f*vol,1,85);
        chime(CHIME_GLINT,.55f*vol,1.25f,198);
      } else chime(CHIME_BLEAT,.71f*vol,pitch,110);
    } else if (charged || found || b->gifts>old.gifts) {
      paw_dust(found ? low : high,GOLD,12,found);
      chime(CHIME_BLEAT,.62f*vol,pitch,0);
      chime(CHIME_COLLAR,.53f*vol,1.36f,157);
    } else if (b->order!=old.order || b->keeper!=old.keeper) {
      if (b->order==SEARCHING || b->order==LEADING) {
        chime(CHIME_WHISTLE,.52f*vol,b->order==LEADING ? .88f : 1.05f,0);
        chime(CHIME_COLLAR,.33f*vol,pitch,238);
      } else chime(CHIME_BLEAT,.47f*vol,.88f*pitch,25);
    } else if (b->collar!=old.collar || b->joy>old.joy) {
      paw_dust(high,ribbons[b->collar],8,false);
      chime(CHIME_COLLAR,.59f*vol,pitch,0);
      chime(CHIME_COLLAR,.32f*vol,pitch*1.49f,128);
    }
    if (!elapsed || page!=PLAY) continue;
    if (b->order==POINTING && !found && tick%12<elapsed) {
      Joint j=upright(m.pos,m.a);
      paw_dust(local_point(j,.16f,.086f,.30f),GOLD,6,true);
      if (tick%48<elapsed) cue(FXDig,.22f*vol,1.3f,0);
    }
    if (b->stride && (b->gait>>7)!=(old.gait>>7)) {
      if (b->order==SEARCHING) paw_dust(low,GOLD,4,true);
      if (range<7 && !(b->gait>>7)) cue(FXSoft,.186f*vol,1.33f,0);
    }
  }
}
static void grazer_scene(Player *cam) {
  Lens l=lens(cam);
  for(int i=0;i<HERD;i++) {
    const Bond *b=s.herd+i;
    GrazerEcho *e=animalFx+i;
    if (!b->order || (!e->happy && b->order!=POINTING)) continue;
    V q=add(s.crit[i].pos,mul(l.eye,-1));
    float z=dot(l.forward,q);
    if (z<.65f || z>15) continue;
    if (e->happy) {
      float t=(s.tick-e->hearts+poseFraction)/31.f;
      // A two-tone heart rises from either side of the collar. Depth
      // test each pixel so the effect disappears behind a doorway.
      for(int side=-1;side<=1;side+=2) {
        V offset=add(q,mul(l.right,side*(.37f+.095f*sinf(t*PI))));
        offset.y+=.89f+.52f*t;
        float d=dot(l.forward,offset);
        if (d<.44f) continue;
        int x=160+focal*dot(l.right,offset)/d;
        int y=120-focal*dot(l.up,offset)/d;
        for(int h=0;h<8;h++) for(int u=-4;u<=4;u++) {
          if ((!h && (!u || abs(u)==4)) || abs(u)>min(4,7-h)) continue;
          int a=x+u,c=y+h;
          if ((unsigned)a>=SW || (unsigned)c>=SH || d>=depth[c][a]) continue;
          D col=(h==1 && u==-2) ? WHITE : h<5 ? PINK : 0xd93a61;
          pixels[c][a]=mix(col,pixels[c][a],(int)limit((t-.7f)*848,0,255));
        }
      }
    } else {
      float a=((s.tick%96)+poseFraction)*(2*PI/96);
      V center=add(s.crit[i].pos,v(0,1.41f+.053f*sinf(2*a),0));
      if (solid(get(center))) continue;
      Joint gem=bank(upright(center,a),PI/4);
      cube(l,gem,0,0,0,.17f,.17f,.053f,GOLD);
      cube(l,gem,0,0,0,.083f,.083f,.069f,0xfffcbe);
    }
  }
}
