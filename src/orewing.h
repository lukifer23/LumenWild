#pragma once
// Find a nearby, already exposed vein on any island. Use the player's
// eye, even in shoulder view. Check the ray again at draw time so turning
// a tight corner never gives a glimpse of a scout through rock or glass.
typedef struct { int vein; V hover; } Scout;
static Scout exposed_ore(V origin,int rank) {
  Scout found={.vein=-1};
  if(!rank || get(origin)==SEA) return found;
  int x0=fl(origin.x),z0=fl(origin.z),y0=fl(origin.y);
  float best=70;
  for(int y=max(1,y0-6);y<=min(15,y0+6);y++)
    for(int z=max(0,z0-8);z<=min(W-1,z0+8);z++) {
      int limitX=min(W-1,x0+8);
      for(int x=max(0,x0-8),k=idx(x,y,z);x<=limitX;x++,k++) {
        int ore=world[k];
        if(ore!=COPPER && (ore!=STAR || rank<2)) continue;
        V ray=add(ore_center(k),mul(origin,-1));
        float d=dot(ray,ray);
        if(d<1.9f || d>64) continue;
        // Within about one extra step prefer sunstone.
        d+=ore==COPPER && rank>1 ? 5 : 0;
        if(d>=best) continue;
        Hit h=trace(origin,ray,1.001f,BODY_RAY);
        if(h.k!=k || h.prev<0 || world[h.prev]!=AIR) continue;
        V hover=ore_center(h.prev);
        if(dist(hover,origin)<.78f || trace(origin,add(hover,mul(origin,-1)),1,BODY_RAY).k>=0) continue;
        found=(Scout){k,hover};best=d;
      }
    }
  return found;
}
static void wing_scout(Lens l) {
  Player *p=self();
  if(hideLights || p->pos.y>14 || !s.hollow.built || near_moon(p->pos)>=0 || !wings(&s)) return;
  V o=eyes(p);
  if(get(o)==SEA || get(l.eye)==SEA) return;
  static struct { int key,rank; D revision,tick,seen; Scout aim; } memo;
  int key=idx(fl(o.x),fl(o.y),fl(o.z)),rank=wings(&s);
  if(memo.key!=key || memo.revision!=terrainRevision || memo.rank!=rank || s.tick-memo.tick>=12) {
    Scout a=exposed_ore(o,rank);
    if(a.vein!=memo.aim.vein || memo.rank!=rank) memo.seen=s.tick;
    memo.aim=a;memo.tick=s.tick;memo.revision=terrainRevision;memo.key=key;memo.rank=rank;
  }
  Scout aim=memo.aim;
  if(aim.vein<0) return;
  V vein=ore_center(aim.vein);
  V path=add(vein,mul(o,-1));
  if(trace(o,path,1.001f,BODY_RAY).k!=aim.vein) return;
  D hue=world[aim.vein]==STAR ? 0x84cdff : 0xffaf65;
  float clock=(s.tick%3000+poseFraction)*PI/30;
  float born=limit((s.tick-memo.seen+poseFraction)*.12f,0,1);
  V hover=add(aim.hover,v(.10f*cosf(clock),.087f*sinf(2*clock),.10f*sinf(clock)));
  V d=add(l.eye,mul(hover,-1));
  if(dot(l.forward,d)>0 || dot(d,d)<.68f || trace(o,add(hover,mul(o,-1)),1,BODY_RAY).k>=0) return;
  flutter(l,hover,atan2f(d.x,-d.z),clock*4,.67f*born,hue,true);
  for(int i=0;i<4;i++) {
    float f=fmodf(clock*.55f+i*.25f,1);
    V spark=add(hover,mul(add(vein,mul(hover,-1)),.52f*f));
    speck(l,spark,.037f,hue,(int)(born*(89+146*f)));
  }
}
