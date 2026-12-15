#pragma once
// Cosmetic only. The open pair already has the correct collision on the
// frame of the sound. A sweep over the two jambs marks that change even
// if the player is looking away from the receiver that powered the gate.
static struct { D seed,tick;int w; } gateFlash[HALLS];
static void vault_lights(Lens l,float fraction) {
  if(!has_halls(&s) || l.eye.y>11 || l.eye.x<29 || l.eye.x>59 ||
      l.eye.z<33 || l.eye.z>92) return;
  float time=((s.tick%360)+fraction)*(2*PI/360);
  for(int j=0;j<HALLS;j++) {
    int z=room_z(j);
    if(fabsf(l.eye.z-z-.5f)>10) continue;
    D color=j==0 ? 0xffbf50 : j==1 ? 0x41ebf0 : 0xf09bff;
    float u=gateFlash[j].w==W && gateFlash[j].seed==s.seed ?
      (s.tick-gateFlash[j].tick+fraction)/16.f : 2;
    if(u<1 && room_clear(&s,j)) {
      float lift=u*(2-u);
      int bright=fl(382*(1-u*u));
      for(int side=-1;side<=1;side+=2) {
        float edge=z+.5f+.47f*side;
        for(int t=0;t<7;t++) {
          float h=HALL_Y+2*lift-.083f*t;
          if(h>HALL_Y) trail_glint(l,v(39.025f,h,edge),.087f,color,bright-20*t>0 ? bright-20*t : 0);
        }
        trail_glint(l,v(39.025f,HALL_Y+2*lift,edge),.049f,WHITE,bright+40);
      }
      // The glyph contracts to a point as the gate clears the sill.
      for(int i=0;i<12;i++) {
        float a=PI*(i/6.f+.72f*u);
        V q=v(39.015f,5+lift+.39f*(1-lift)*sinf(a),z+.5f+.39f*(1-lift)*cosf(a));
        trail_glint(l,q,.046f,i%3 ? TEAL : WHITE,bright);
      }
    }
    if(room_clear(&s,j) && !room_taken(&s,j)) {
      for(int n=0;n<6;n++) {
        float orbit=2*time+n*(PI/3);
        V q=v(36.5f+.46f*cosf(orbit),6.13f+.072f*sinf(3*orbit+time),z+.5f+.46f*sinf(orbit));
        trail_glint(l,q,.052f,n%2 ? TEAL : GOLD,372);
      }
    }
    // Amber sparks rise, drops fall beside the tide pools and the
    // last hall's stars drift across the upper rafters. Integer speeds
    // keep the loop continuous at the end of each twelve-second period.
    if(l.eye.x>=52) continue;
    for(int n=0;n<17;n++) {
      D r=hash(s.seed+3107*j+21*n);
      float a=time*(2+n%3)+.041f*(r&255);
      float f=a/(2*PI);f-=fl(f);
      float x=39.6f+((r>>8)%62)*.1f;
      float dz=.31f*sinf(a)+((r>>17)%93-46.f)*.1f;
      float y=j==2 ? 7.14f+f*.89f : j==1 ? 7.38f-3.22f*f : 4.19f+3.05f*f;
      if(j==1) dz=(n%2 ? 1 : -1)*(3.4f+.47f*sinf(a));
      if(j==2) x+=.53f*cosf(a);
      // Fade in at the ends. A mote cannot become a flashing pixel
      // across the screen when the camera walks right through it.
      V q=v(x,y,z+.5f+dz);
      float d=dot(l.forward,add(q,mul(l.eye,-1)));
      if(d<1.45f || d>11) continue;
      int light=fl(167*limit(6*f,0,1)*limit(6*(1-f),0,1));
      trail_glint(l,q,j==1 ? .027f : .031f,n%4 ? color : WHITE,light);
    }
  }
}
