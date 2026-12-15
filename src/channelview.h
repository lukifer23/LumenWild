#pragma once
// Project the gate, spray and tower light into the same depth buffer as
// the terrain. No marker can shine through a boathouse, hill or player.
static void water_arch(Lens l,int index,bool lead) {
  Buoy b=channel[index];
  V center=v(b.x+.5f,SEA_LINE+.12f,b.z+.5f);
  V d=add(center,mul(l.eye,-1));
  float z=dot(d,l.forward);
  if (z< -4 || z>farclip+3 || fabsf(dot(d,l.right))>view_span(z)+7) return;
  D color=!lead ? 0x54d7cf : index+1==LEN(channel) ? 0xff8260 : GOLD;
  V approach=index ? v(channel[index-1].x,0,channel[index-1].z) : v(134,0,64);
  Joint root=upright(center,atan2f(b.x-approach.x,approach.z-b.z));
  float bob=.06f*sinf(s.tick*.14f+index);
  for (int k=-1;k<=1;k+=2) {
    cube(l,root,k*4.27f,.19f+bob,0,.89f,.61f,.87f,0xb45832);
    cube(l,root,k*4.27f,.58f+bob,0,.69f,.21f,.68f,WHITE);
    cube(l,root,k*4.27f,1.11f+bob,0,.35f,.86f,.36f,color);
    mine_spark(l,local_point(root,k*4.27f,1.7f+bob,0),color,3,.03f);
  }
  for(int j=0;j<=12;j++) {
    Joint arc=bank(root,PI*(j+1)/14);
    D rim=(j+(int)(s.tick/4))%5 ? color : WHITE;
    cube(l,arc,4.38f,bob,0,.22f,.89f,.26f,rim);
    if (lead && j%3==0) cube(l,arc,4.68f,bob,0,.15f,.37f,.21f,TEAL);
  }
}
static void wake_spray(Lens l,Player *rider,int id) {
  int rate=s.far.wake[id];
  if (rate<2 || dist(rider->pos,l.eye)>23) return;
  bool dash=s.far.boosts[id]>DASH_RECHARGE-DASH_LEN;
  Joint hull=upright(rider->pos,rider->yaw);
  for(int j=0;j<rate;j++) {
    float t=fmodf(j*.37f+s.tick*.057f,1);
    for(int sign=-1;sign<=1;sign+=2) {
      V q=local_point(hull,sign*(.39f+t*(dash ? 1.85f : .96f)),
                      .06f+sinf(t*PI)*(dash ? .30f : .14f),-.33f-t*(dash ? 3.6f : 2.1f));
      mine_spark(l,q,dash ? GOLD : 0x9ce6ff,1+j%3,.01f);
    }
  }
}
static void voyage_scene(Player *cam) {
  Lens l=lens(cam);
  if (s.far.time[me]) {
    int i=s.far.gate[me];
    if (i+1<LEN(channel)) water_arch(l,i+1,false);
    water_arch(l,i,true);
  }
  for (int id=0;id<N;id++) if (present_player(id) && s.far.sailing[id])
    wake_spray(l,s.p+id,id);
  for(int i=0;i<3;i++) {
    if (!(s.far.lights&(1<<i))) continue;
    V center=v(shore_x(i,64,64)+.5f,36,shore_z(i,64,64)+.5f);
    if (dist(center,l.eye)>farclip+14) continue;
    float a=s.tick*.025f+2.1f*i;
    D color=coasts[coast_kind(s.far.layout,i)].color;
    Joint light=upright(center,a);
    for(int j=-1;j<=1;j+=2) for (int n=2;n<=28;n++) {
      float f=n*.62f;
      V q=local_point(light,.16f*sinf(f*3),.2f*sinf(a*5+f)-f*.14f,f*j);
      mine_spark(l,q,n%3 ? color : GOLD,n>20 ? 1 : 2,.08f);
    }
  }
}
// In first person, the prow and the rider's hands move as a unit. Leave
// the normal held item visible for attacks and building while afloat.
static void tiller_view(void) {
  Lens l={v(0,0,0),v(1,0,0),v(0,1,0),v(0,0,1),NULL};
  bool dash=s.far.boosts[me]>DASH_RECHARGE-DASH_LEN;
  float bob=.005f*sinf(s.tick*.12f)+.00043f*s.far.wake[me]*sinf(s.tick*.31f);
  Joint hull={v(0,-.263f+bob,.54f),v(1,0,0),v(0,1,0),v(0,0,1)};
  hull=bank(hull,.026f*sinf(.18f*s.tick));
  D coat=jacket(s.outfit[me],me);
  cube(l,hull,0,-.03f,.06f,.33f,.045f,.26f,0x9d5328);
  cube(l,hull,0,-.016f,.14f,.245f,.046f,.13f,0xe5a14a);
  cube(l,hull,0,.003f,.205f,.16f,.058f,.113f,coat);
  cube(l,hull,0,.023f,.263f,.077f,.062f,.05f,dash ? WHITE : GOLD);
  cube(l,hull,0,.013f,.16f,.023f,.02f,.12f,0x432e39);
  for(int k=-1;k<=1;k+=2) {
    cube(l,hull,k*.186f,-.007f,-.05f,.051f,.092f,.28f,0xd19144);
    cube(l,hull,k*.186f,.044f,-.045f,.054f,.021f,.29f,0x5e3731);
    cube(l,hull,k*.199f,.041f,-.104f,.09f,.087f,.138f,coat);
    cube(l,hull,k*.193f,.045f,-.04f,.093f,.091f,.021f,GOLD);
    cube(l,hull,k*.188f,.048f,.004f,.084f,.088f,.075f,0x492d30);
    cube(l,hull,k*.147f,.067f,.007f,.037f,.044f,.062f,0xae603e);
    if (s.far.wake[me]) {
      for(int n=0;n<(dash ? 7 : 3);n++) {
        float t=fmodf(.17f*n+s.tick*.081f,1);
        cube(l,hull,k*(.247f+t*.24f),.04f+sinf(t*PI)*(dash ? .16f : .06f),.1f-.19f*t,
             .012f,.014f,.034f,dash && n%3==0 ? GOLD : 0xb5f9ff);
      }
    }
  }
}
