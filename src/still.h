#pragma once
// Holding still (for example while fishing or looking through the lens)
// gives identical ray/voxel intersections across many display scans.
// Save only geometry. Re-shade the sky, stars, ripples, fire, headlamps,
// mining cracks and all moving objects on every presentation.
typedef struct { int face; float distance; } RestRay;
static RestRay stillRays[SH][SW];
enum { TRACING, STORING, REUSING };
static int stillPass;
static int terrain_range(Player *cam) {
  V eye=eyes(cam);
  bool high=aloft(me) && eye.y>KEEL;
  return get(eye)==SEA ? 10 : high ? farclip :
         mist() ? min(farclip,21) : storm() ? min(farclip,26) : farclip;
}
static void check_view(Player *cam) {
  static struct {
    V eye;
    float yaw,pitch,focal;
    int far,detail,width;
    D version;
    bool worker;
  } previous;
  V o=eyes(cam);
  int range=terrain_range(cam);
  if (previous.version==terrainRevision && previous.width==W &&
      previous.yaw==cam->yaw && previous.pitch==cam->pitch &&
      previous.focal==focal && previous.detail==hd && previous.far==range &&
      previous.worker==!!worker && !memcmp(&o,&previous.eye,sizeof o)) {
    stillPass=stillPass==TRACING ? STORING : REUSING;
    return;
  }
  previous.eye=o;previous.yaw=cam->yaw;previous.pitch=cam->pitch;
  previous.focal=focal;previous.far=range;previous.detail=hd;
  previous.version=terrainRevision;previous.width=W;previous.worker=!!worker;
  stillPass=TRACING;
}
