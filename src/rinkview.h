#pragma once
// The overhead view never pans. Its solid ice rim keeps the animated
// sky and sea out of the shot. Reuse only the terrain and its depth.
// People, ice trails, markers and the HUD are still rendered every frame.
static struct {
  D image[SH][SW], revision;
  float z[SH][SW];
  V eye,lamps[LEN(lights)];
  int detail,range,day,count;
  bool ready;
} rink;
static void rink_floor(Player *cam) {
  int day=max(155,(int)(256*sun()));
  // The height of every visible ice cell is fixed. Only its lighting
  // changes. A moving headlamp can affect a dim board but not a bright one.
  int n=64+day*3/4<220 ? lightCount : 0;
  V o=eyes(cam);
  if (rink.ready && rink.revision==terrainRevision && rink.detail==hd &&
      rink.range==farclip && rink.day==day && rink.count==n &&
      !memcmp(&rink.eye,&o,sizeof o) && !memcmp(rink.lamps,lights,n*sizeof(V))) {
    memcpy(pixels,rink.image,sizeof pixels);
    memcpy(depth,rink.z,sizeof depth);
    return;
  }
  draw_rows(cam);
  memcpy(rink.image,pixels,sizeof pixels);
  memcpy(rink.z,depth,sizeof depth);
  memcpy(rink.lamps,lights,n*sizeof(V));
  rink.eye=o;
  rink.detail=hd;
  rink.range=farclip;
  rink.day=day;
  rink.count=n;
  rink.revision=terrainRevision;
  rink.ready=true;
}
