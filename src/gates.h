#pragma once
// An address is the threshold's world index. The guest never supplies
// a free-form position, and a disappearing gate can't reindex a journey.
static int gate_for(int k) {
  if (!gateCount || (unsigned)k>=SZ) return -1;
  int a=world[k],plane=W*W;
  if (a==STAR) return gate_stride(k) ? k : -1;
  if (a!=LAMP && a!=BLOCK && a!=BOARD) return -1;
  if (a==BLOCK && gate_stride(k-3*plane)) return k-3*plane;
  int y=(a==LAMP ? 3 : a==BOARD ? 1 : 0);
  for(int j=y;j<=y+(a==BOARD);j++) for(int d=1;d<=W;d*=W)
    for(int sign=-1;sign<=1;sign+=2) {
      int base=k-j*plane+sign*d;
      if (gate_stride(base)==d) return base;
    }
  return -1;
}
static V threshold(int k) {
  return v(k%W+.5f,k/(W*W)+1.01f,k/W%W+.5f);
}
// The glow occupies a plane between the posts. A visible point on that
// plane counts as an interaction, while R2 can still go through the arch.
static int gate_aim(Player *p,Hit h) {
  if (!gateCount) return -1;
  V o=eyes(p),d=dir(p);
  float end=h.t;
  int best=-1;
  for (int i=0;i<gateCount;i++) {
    int k=waystones[i];
    float x=k%W+.5f-o.x,z=k/W%W+.5f-o.z;
    if (fabsf(x)>6.5f || fabsf(z)>6.5f) continue;
    bool along=gate_stride(k)==1;
    float den=along ? d.z : d.x;
    if (fabsf(den)<.0001f) continue;
    float t=(along ? z : x)/den;
    if (t<.55f || t>=end || fabsf(along ? x-t*d.x : z-t*d.z)>.50f) continue;
    float height=o.y+t*d.y-k/(W*W);
    if (height>1 && height<3) { best=k; end=t; }
  }
  return best<0 ? gate_for(h.k) : best;
}
static bool dry_clear(Player *p,V q) {
  return !blocked(q) && get(q)!=SEA && get(add(q,v(0,1,0)))!=SEA &&
         !actor_collision(q,person,p,NULL);
}
// Reject an unsafe arrival instead of redirecting to a nearby roof,
// trench or respawn point. Face the side with a clear, walkable exit.
static const char *gate_exit(Player *p,int k,float *yaw) {
  int axis=gate_stride(k);
  if (!axis) return "FRAME IS INCOMPLETE";
  V q=threshold(k);
  if (!dry_clear(p,q)) return "THRESHOLD BLOCKED";
  for (int side=-1;side<=1;side+=2) {
    V to=add(q,axis==1 ? v(0,0,side) : v(side,0,0));
    if (!dry_clear(p,to)) continue;
    if (!solid(get(add(to,v(0,-.1f,0))))) {
      to.y-=1;
      if (!dry_clear(p,to) || !solid(get(add(to,v(0,-.1f,0))))) continue;
    }
    if (yaw) *yaw=axis==1 ? (side==1 ? PI : 0) : side*PI*.5f;
    return NULL;
  }
  return "CLEAR A SAFE EXIT";
}
static void way_trip(Player *p,int dest) {
  int id=p-s.p;
  if (training || s.loss || down(id)) return;
  if (s.far.sailing[id] || s.anglers[id].timer) { msg(p,"STEP ASHORE AND REEL IN FIRST"); return; }
  Hit h=aim(p);
  int k=gate_aim(p,h);
  if (k<0 || k==dest || in_sight(p,h,6)>=0) {
    msg(p,"FACE THE WAYGATE AND TRY AGAIN");
    return;
  }
  float yaw;
  const char *error=gate_exit(p,dest,&yaw);
  if (error) { msg(p,error); return; }
  s.jump[id]=(JumpWindow){0};
  s.anglers[id].airUsed=0;
  p->vy=0;
  p->mine=p->ground=0;
  p->pos=threshold(dest);
  p->pitch=-.1f;
  p->yaw=yaw;
  char note[44];
  snprintf(note,sizeof note,"WAYGATE   X%d   Y%d   Z%d",dest%W,dest/(W*W),dest/W%W);
  msg(p,note);
  dirty=milestone=true;
}
