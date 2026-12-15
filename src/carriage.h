#pragma once
static D rail_trim(int id) {
  int rank=s.railway.log[id].medals;
  return rank==3 ? GOLD : rank==2 ? 0xc6eaff : rank ? 0xfa9157 : 0xd08c53;
}
// Each axle turns about local X. The two intersecting square rims make
// an eight-sided wheel, with a bright off-center hub pin on each end.
static void rail_wagon(Lens l,Joint root,int id,float distance,D coat,float spin) {
  Cart *c=s.railway.cart+id;
  D trim=rail_trim(id);
  spin*=2*PI/CART_SPIN;
  bool near=distance<9;
  cube(l,root,0,.206f,0,.64f,.147f,.73f,0x33263b);
  cube(l,root,0,.374f,0,.675f,.253f,.71f,0xa84932);
  for (int side=-1;side<=1;side+=2) {
    cube(l,root,side*.324f,.478f,0,.063f,.25f,.72f,coat);
    cube(l,root,side*.327f,.605f,0,.074f,.061f,.73f,trim);
    cube(l,root,0,.488f,side*.33f,.69f,.256f,.074f,0x703039);
    cube(l,root,0,.587f,side*.34f,.70f,.058f,.073f,trim);
    if(near) {
      cube(l,root,side*.34f,.329f,0,.032f,.035f,.704f,trim);
      cube(l,root,side*.292f,.43f,-.367f,.068f,.254f,.028f,coat);
      cube(l,root,side*.274f,.807f,.323f,.044f,.43f,.048f,INK);
    }
    for (int axle=-1;axle<=1;axle+=2) {
      Joint wheel=pivot(root,.312f*side,.127f,.222f*axle,spin);
      cube(l,wheel,0,0,0,.105f,.184f,.184f,INK);
      if(near) {
        cube(l,pivot(wheel,0,0,0,PI/4),0,0,0,.109f,.185f,.185f,0x313149);
        cube(l,wheel,.057f*side,0,0,.02f,.079f,.08f,trim);
        cube(l,wheel,.063f*side,.063f,0,.02f,.039f,.032f,c->charge ? TEAL : WHITE);
      }
    }
    if(near && c->speed) {
      int n=c->charge ? 7 : c->speed>240 ? 3 : 1;
      for(int i=0;i<n;i++) {
        float t=fmodf((s.tick%4096+poseFraction)*.119f+i*.33f+side*.14f+1,1);
        cube(l,root,.32f*side*(1+.52f*t),.137f+.29f*t*(1-t),-.31f-.71f*t,
             .026f,.026f,.043f+.072f*t,c->charge ? TEAL : i%2 ? GOLD : 0xfa8041);
      }
    }
  }
  cube(l,root,0,.974f,.317f,.646f,.061f,.066f,trim);
  cube(l,root,0,.435f,.378f,.253f,.201f,.075f,INK);
  cube(l,root,0,.446f,.42f,.156f,.12f,.047f,c->charge ? TEAL : WHITE);
  if(near) {
    cube(l,root,0,.399f,-.375f,.348f,.223f,.055f,0x2a1f38);
    for(int i=0;i<3;i++)
      cube(l,root,(i-1)*.099f,.41f,-.412f,.068f,.073f,.044f,c->mail&(1<<i) ? TEAL : trim);
  }
}
static void conductor(Lens l,Joint head,Joint root,int id,D coat) {
  int rank=0;
  for(int i=0;i<N;i++) rank=max(rank,s.railway.log[i].medals);
  D brass=rank==3 ? GOLD : rank==2 ? 0xc6eaff : 0xffaa57;
  // Cap, enamel badge, striped braces and a hanging pocket watch.
  cube(l,head,0,.274f,-.012f,.67f,.153f,.59f,coat);
  cube(l,head,0,.226f,.015f,.696f,.055f,.62f,0xa54839);
  cube(l,head,0,.133f,.26f,.636f,.049f,.354f,0x202138);
  if(!(s.fitted[id]&HEADLAMP)) {
    Joint plate=bank(pivot(head,0,.254f,.331f,0),PI*.25f);
    cube(l,plate,0,0,0,.139f,.139f,.024f,brass);
    cube(l,plate,0,0,.02f,.077f,.077f,.02f,INK);
    for(int side=-1;side<=1;side+=2) cube(l,head,side*.153f,.235f,.333f,.139f,.034f,.024f,brass);
  }
  for(int side=-1;side<=1;side+=2) {
    cube(l,root,.202f*side,1,.183f,.074f,.51f,.044f,0xad5137);
    cube(l,root,.202f*side,1.111f,.214f,.08f,.072f,.026f,brass);
    cube(l,root,.202f*side,1.111f,.229f,.049f,.033f,.012f,coat);
  }
  Joint watch=pivot(root,-.119f,.93f,.221f,0);
  cube(l,bank(watch,PI/4),0,0,0,.121f,.121f,.055f,brass);
  cube(l,watch,0,0,.034f,.097f,.097f,.016f,WHITE);
  cube(l,watch,.009f,0,.045f,.04f,.014f,.009f,INK);
  cube(l,watch,0,.021f,.045f,.012f,.04f,.009f,INK);
}
