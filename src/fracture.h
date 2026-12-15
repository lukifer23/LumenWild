#pragma once
// Project cracks onto the face under the reticle. The seed depends on
// the cell, never on the frame, so the same veins grow as work advances.
static Corner crack_point(Lens l,V q) {
  V delta=add(q,mul(l.eye,-1));
  float z=dot(delta,l.forward);
  if (z<.25f) return (Corner){0};
  return (Corner){160+195*dot(delta,l.right)/z,120-195*dot(delta,l.up)/z,z};
}
static void fractures(Player *cam,Player *p,Hit h) {
  if (!p->mine || h.k<0 || h.prev<0 || h.k!=p->aim) return;
  Lens l=lens(cam);
  V center=v(h.k%W+.5f,h.k/(W*W)+.5f,h.k/W%W+.5f);
  V normal=v(h.side==0,h.side==1,h.side==2);
  if (h.prev<h.k) normal=mul(normal,-1);
  center=add(center,mul(normal,.508f));
  if (dot(add(l.eye,mul(center,-1)),normal)<=0) return;
  V u=h.side==0 ? v(0,0,1) : v(1,0,0);
  V w=h.side==1 ? v(0,0,1) : v(0,1,0);
  float progress=limit((float)p->mine/cost(self(),world[h.k]),0,1);
  for (int branch=0;branch<6;branch++) {
    D seed=hash(h.k*7+branch);
    float angle=branch*PI/3+(seed&255)*.002f;
    float length=limit(progress*1.4f-.10f*(branch%3),0,1)*4;
    Corner before=crack_point(l,center);
    for(int j=0;j<4 && j<length;j++) {
      float r=.115f*fminf(length,j+1);
      float a=angle+((int)((seed>>(j*6))&63)-32)*.009f;
      V offset=add(mul(u,cosf(a)*r),mul(w,sinf(a)*r));
      Corner after=crack_point(l,add(center,offset));
      Corner a1=before,b1=after;
      a1.y++; b1.y++;
      preview_edge(a1,b1,lit(tint[world[h.k]],330));
      preview_edge(before,after,INK);
      before=after;
    }
  }
}
