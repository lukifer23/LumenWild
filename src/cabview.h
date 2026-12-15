#pragma once
// A moving throttle and a separate brake. The three lamps have the
// same left-to-right order as the stations on the route card.
static void driver_view(void) {
  Lens l={v(0,0,0),v(1,0,0),v(0,1,0),v(0,0,1),NULL};
  Cart *c=s.railway.cart+me;
  D coat=jacket(s.outfit[me],me),trim=rail_trim(me);
  float t=s.tick%8192+poseFraction-1;
  Motion m=pose_at(me);
  RailPose drive=m.aboard && m.tick==s.tick ? m.chassis : chassis_pose(c);
  float speed=drive.throttle;
  float sway=.006f*sinf(t*.38f)*speed;
  float bob=.003f*sinf(t*.85f)*speed;
  Joint cab={v(sway,-.25f+bob,.51f),v(1,0,0),v(0,1,0),v(0,0,1)};
  cab=bank(cab,.06f*drive.roll+.012f*sinf(t*.32f)*speed);
  cube(l,cab,0,-.03f,.035f,.65f,.127f,.121f,0x833928);
  cube(l,cab,0,.035f,.034f,.66f,.021f,.136f,0x502936);
  cube(l,cab,0,.047f,.005f,.65f,.011f,.079f,trim);
  cube(l,cab,0,.036f,.004f,.21f,.085f,.112f,INK);
  cube(l,cab,0,.077f,.002f,.217f,.009f,.121f,coat);
  for(int i=0;i<3;i++) {
    float x=(i-1)*.063f;
    bool litUp=c->clock ? !!(c->mail&(1<<i)) : speed>.24f*i+.07f;
    D lamp=c->clock ? drop_colors[i] : c->charge ? TEAL : GOLD;
    cube(l,cab,x,.043f,-.056f,.044f,.046f,.018f,trim);
    cube(l,cab,x,.043f,-.066f,.034f,.035f,.009f,litUp ? lamp : lit(lamp,60));
    if(litUp) cube(l,cab,x-.005f,.048f,-.072f,.013f,.012f,.004f,WHITE);
  }
  // The brass whistle gives a puff of square steam as it sounds.
  for(int k=-1;k<=1;k+=2) {
    cube(l,cab,k*.299f,.028f,-.059f,.055f,.092f,.286f,coat);
    cube(l,cab,k*.299f,.076f,-.059f,.052f,.015f,.288f,trim);
    cube(l,cab,k*.266f,.067f,.06f,.032f,.068f,.029f,0x522637);
    cube(l,cab,k*.266f,.102f,.06f,.043f,.021f,.044f,trim);
    if(c->whistle || c->charge) for(int i=0;i<5;i++) {
      float u=fmodf(.08f*t+i*.2f+1,1),a=.024f*(1-u)+.005f;
      cube(l,cab,k*(.266f+.06f*u),.124f+.16f*u,.06f-.209f*u,a,a,.018f,
           c->charge ? (i%2 ? GOLD : TEAL) : i%2 ? WHITE : DIM);
    }
    float push=k>0 ? speed : .12f+.62f*drive.brake;
    Joint lever=pivot(cab,k*.169f,.019f,-.075f,.24f-push*.49f);
    cube(l,lever,0,.051f,0,.025f,.11f,.025f,INK);
    cube(l,lever,0,.102f,0,.128f,.031f,.033f,0x70313a);
    cube(l,lever,-k*.065f,.102f,0,.015f,.044f,.045f,k>0 ? TEAL : PINK);
    Joint wrist=pivot(lever,.013f*k,.102f,-.003f,.31f);
    cube(l,wrist,0,-.017f,-.109f,.091f,.092f,.095f,coat);
    cube(l,wrist,0,0,-.071f,.093f,.084f,.021f,outfits[s.outfit[me]].scarf);
    cube(l,wrist,0,0,-.057f,.096f,.086f,.014f,trim);
    cube(l,wrist,0,0,-.012f,.084f,.077f,.074f,0x452c36);
    cube(l,wrist,-k*.043f,.01f,-.021f,.033f,.041f,.061f,0xc17943);
    cube(l,wrist,0,.039f,-.014f,.067f,.009f,.05f,0x8d5141);
  }
}
