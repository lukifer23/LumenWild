#pragma once
// A cast starts at the actual tip in either view. Scale the same joints
// for the hand layer and the explorer, keeping the cork in world space.
static float angling_time(void) { return (s.tick%86400)+poseFraction-1; }
static V cork_center(Angler a) {
  V q=float_pos(a.cell);
  q.y+=.042f*sinf(angling_time()*(a.timer<=REEL_TICKS ? .86f : .14f));
  return q;
}
static void fishing_line(Lens l,V start,int id) {
  Angler a=s.anglers[id];
  V end=add(cork_center(a),v(0,.20f,0));
  Corner prev={0};
  int count=a.timer<=REEL_TICKS ? 5 : 12;
  for (int j=0;j<=count;j++) {
    float t=j/(float)count;
    V q=add(mul(start,1-t),mul(end,t));
    q.y-=t*(1-t)*(a.timer<=REEL_TICKS ? .12f : .67f);
    V d=add(q,mul(l.eye,-1));
    float z=dot(d,l.forward);
    Corner c=z<.25f ? (Corner){0} :
      (Corner){160+focal*dot(l.right,d)/z,120-focal*dot(l.up,d)/z,z};
    // A straight cast often puts the cork at exactly x=160. Retain
    // subpixel motion but keep tiny sin/atan differences from shifting
    // the last segment to the wrong side of that pixel on ARM.
    if (c.z>0) {
      c.x=fl(c.x*64+.5f)/64.f;
      c.y=fl(c.y*64+.5f)/64.f;
    }
    preview_edge(prev,c,a.timer<=REEL_TICKS && great_catch(a.timer) ? GOLD : 0xc6f7ef);
    prev=c;
  }
}
static V fish_rod(Lens l,Joint root,int id,float size,float tilt) {
  root.forward=mul(root.forward,size);
  root.up=mul(root.up,size);
  root.right=mul(root.right,size);
  float t=angling_time();
  Angler a=s.anglers[id];
  bool bite=a.timer<=REEL_TICKS;
  float pull=bite ? .125f+.038f*sinf(t*.77f) : .024f+.018f*sinf(t*.16f);
  Joint shaft=pivot(root,0,0,0,.858f+tilt-.36f*pull);
  D wrap=lure() ? 0x29cec0 : 0xe87838;
  cube(l,shaft,0,0,.01f,.035f,.038f,.198f,0x68353c);
  cube(l,shaft,0,0,.077f,.047f,.047f,.082f,wrap);
  cube(l,shaft,0,0,.093f,.05f,.051f,.014f,GOLD);
  cube(l,shaft,-.026f,.008f,.119f,.077f,.066f,.063f,0x233854);
  cube(l,shaft,-.033f,.008f,.119f,.028f,.076f,.067f,WHITE);
  cube(l,shaft,-.066f,.008f,.119f,.013f,.061f,.057f,GOLD);
  Joint crank=pivot(shaft,-.082f,.008f,.119f,bite ? t*.61f : t*.035f);
  cube(l,crank,0,.019f,0,.011f,.061f,.011f,INK);
  cube(l,crank,-.012f,.046f,0,.03f,.015f,.02f,wrap);
  shaft=pivot(shaft,0,0,.101f,0);
  for(int n=0;n<4;n++) {
    float w=.021f-.003f*n;
    cube(l,shaft,0,0,.059f,w,w,.132f,n&1 ? 0x985132 : 0xd3884d);
    cube(l,shaft,0,0,.112f,w+.006f,w+.006f,.029f,n==3 ? GOLD : wrap);
    shaft=pivot(shaft,0,0,.122f,-.121f-pull*(.48f+.26f*n));
  }
  return shaft.pos;
}
