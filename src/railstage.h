#pragma once
// The signal colors match the envelopes on the map. Keep decorative
// geometry at the sides or above the loading gauge. Letters are lights,
// and lift away from the eye as the cart reaches the middle of the arch.
static void flying_letter(Lens l,V center,int station,float t,float range) {
  float approach=limit((3-range)*.48f,0,1);
  if(approach>=1) return;
  float yaw=atan2f(l.eye.x-center.x,center.z-l.eye.z)+.26f*sinf(.093f*t);
  center.y+=1.26f+.108f*sinf(.117f*t)+.89f*approach;
  Joint root=bank(upright(center,yaw),.09f*sinf(t*.123f));
  D color=drop_colors[station];
  cube(l,root,0,0,0,.84f,.55f,.12f,0x371933);
  cube(l,root,0,0,.045f,.79f,.497f,.095f,color);
  cube(l,root,0,0,.079f,.693f,.41f,.07f,WHITE);
  for(int k=-1;k<=1;k+=2) {
    cube(l,bank(pivot(root,k*.172f,.068f,.12f,0),k*.589f),0,0,0,.408f,.039f,.034f,0x8b4741);
    Joint wing=bank(pivot(root,k*.39f,.108f,0,0),k*(.38f+.49f*sinf(t*.29f)));
    for(int i=0;i<3;i++)
      cube(l,wing,k*(.22f-i*.049f),-.088f*i,0,.45f-.109f*i,.08f,.065f,i==2 ? color : WHITE);
  }
  cube(l,bank(root,.7854f),0,-.052f,.144f,.147f,.147f,.048f,0xc53b3c);
  speck(l,local_point(root,.038f,-.079f,.166f),.052f,GOLD,241);
}
static void pool_blossoms(Lens l,Joint root,float t) {
  for(int k=-1;k<=1;k+=2) for(int j=-1;j<=1;j+=2) {
    V pos=local_point(root,k*2.12f,.044f+.021f*sinf(t*.103f+k),j*2.53f);
    if (get(add(pos,v(0,-.17f,0)))!=SEA) continue;
    Joint flower=upright(pos,k*j+.1f*sinf(t*.046f));
    cube(l,flower,0,0,0,.676f,.067f,.713f,0x2faa78);
    cube(l,flower,.13f,0,0,.545f,.06f,.924f,0x288575);
    for(int i=0;i<4;i++) {
      Joint petal=upright(pos,PI*.5f*i);
      cube(l,pivot(petal,0,.141f,.172f,.675f),0,0,0,.158f,.087f,.259f,i%2 ? PINK : 0xffcacf);
    }
    cube(l,flower,0,.15f,0,.138f,.186f,.14f,GOLD);
  }
}
static void station_signal(Lens l,Joint root,int kind,float t,bool near) {
  D color=drop_colors[kind];
  for(int k=-1;k<=1;k+=2) {
    float x=1.444f*k;
    // The two railside lamps can be salvaged by the player.
    if(get(local_point(root,k*2,1.5f,0))!=LAMP) continue;
    cube(l,root,x,1.5f,0,.116f,1.15f,1.12f,0x582634);
    cube(l,root,k*1.371f,1.5f,0,.095f,.97f,.877f,color);
    if(!near) continue;
    cube(l,root,k*1.31f,1.5f,0,.08f,.729f,.674f,WHITE);
    for(int j=-1;j<=1;j+=2) {
      cube(l,root,k*1.408f,1.5f,j*.526f,.271f,1.22f,.083f,color);
      cube(l,root,k*1.389f,1.5f+.533f*j,0,.325f,.082f,1.23f,GOLD);
    }
  }
  // Keep trim attached to the blocks that support it. The player can
  // mine the crossbeam without taking down the lamps or the flowers.
  if(kind==POOLS && near) pool_blossoms(l,root,t);
  V beam=local_point(root,0,LINE_BEAM-LINE_Y,0);
  if(!solid(get(beam))) return;
  root.pos=beam;
  if(kind==BELFRY) {
    // Three blue bells, each swinging at its own rate.
    for(int i=-1;i<=1;i++) {
      float a=sinf(t*(.072f+i*.011f)+i)*.27f;
      Joint bell=bank(pivot(root,i*.89f,0,0,0),a);
      cube(l,bell,0,-.138f,0,.09f,.41f,.095f,0x813337);
      cube(l,bell,0,-.402f,0,.405f,.424f,.425f,color);
      cube(l,bell,0,-.64f,0,.61f,.122f,.568f,WHITE);
      cube(l,bell,0,-.701f,0,.651f,.098f,.589f,GOLD);
      cube(l,bank(bell,-a*.77f),0,-.807f,0,.148f,.15f,.152f,0xf18a41);
    }
  } else if(kind==SMELTER) {
    for(int i=-1;i<=1;i++) {
      Joint wheel=pivot(root,i*.842f,-.481f,0,0);
      float a=(i ? t : -t)*.055f;
      for(int j=0;j<4;j++)
        cube(l,bank(wheel,j*PI*.25f+a),0,0,0,.864f,.217f,.171f,j%2 ? 0xa14526 : color);
      cube(l,bank(wheel,a),0,0,0,.47f,.47f,.216f,0x582337);
      cube(l,wheel,0,0,0,.185f,.19f,.261f,GOLD);
    }
  } else {
    for(int i=-3;i<=3;i++) {
      float amount=.22f+.45f*fabsf(sinf(i*.81f));
      Joint vine=bank(pivot(root,i*.363f,0,0,0),.13f*sinf(.063f*t+i));
      cube(l,vine,0,-amount*.5f,0,.064f,amount,.055f,0x26916f);
      Joint petal=bank(pivot(vine,0,-amount,0,0),.7854f);
      cube(l,petal,0,0,0,.285f,.287f,.194f,i%2 ? color : PINK);
      cube(l,petal,0,0,0,.124f,.127f,.218f,WHITE);
    }
  }
}
static void station_wisps(Lens l,Joint root,int kind,float t) {
  for(int i=0;i<32;i++) {
    float f=fmodf(t*(kind==BELFRY ? .017f : .038f)+.621f*i+1,1);
    float x=(i%2 ? -1 : 1)*(.835f+1.93f*fabsf(cosf(i*7.14f)))+.19f*sinf(i+t*.084f);
    float z=(i%7-3)*.87f;
    float y=kind==POOLS ? .96f+.66f*sinf(i*.97f+t*.072f) :
            kind==BELFRY ? 2.99f-2.91f*f : .26f+1.96f*f;
    D color=kind==POOLS ? (i%3 ? 0xb6ff77 : GOLD) :
            kind==BELFRY ? (i%3 ? WHITE : 0x84d7ff) : i%3 ? 0xff601c : GOLD;
    speck(l,local_point(root,x,y,z),kind==BELFRY ? .046f : .071f,color,254-abs((int)(340*f)-170));
  }
}
// Copper and enamel direction boards on the two outside walls of a
// bend. They point into the curve from either approach. The face of
// each backing block stays editable, like the rest of the gallery.
static void bend_board(Lens l,V corner,int approach,int turn) {
  Joint root=upright(corner,rail_angle(approach));
  root.pos=local_point(root,0,1.5f,3.5f);
  V d=add(root.pos,mul(l.eye,-1));
  float depth=dot(l.forward,d);
  if(depth<=0 || depth>min(farclip,17) || dot(d,root.forward)<.1f ||
      fabsf(dot(l.right,d))>view_span(depth)+1.6f ||
      fabsf(dot(l.up,d))>view_span(depth)+.6f) return;
  for(int i=-1;i<=1;i++) if(get(local_point(root,i,0,.5f))!=(i ? TILES : LAMP) ||
                            get(local_point(root,i,0,-.5f))!=AIR) return;
  cube(l,root,0,0,-.042f,2.63f,.94f,.078f,0xb46136);
  cube(l,root,0,0,-.085f,2.51f,.81f,.05f,0x182944);
  for(int i=-1;i<=1;i++) {
    D ink=i==turn ? WHITE : i ? 0xf7aa40 : 0xffdf69;
    for(int j=-1;j<=1;j++) {
      Joint strip=bank(pivot(root,i*.686f,j*.146f,-.122f,0),-turn*j*.675f);
      cube(l,strip,0,0,0,.533f,.16f,.03f,ink);
    }
  }
  if(depth<9) for(int i=-1;i<=1;i+=2)
    cube(l,root,i*1.16f,0,-.125f,.089f,.503f,.035f,TEAL);
}
static void track_boards(Lens l,RailMap m) {
  for(int x=-1;x<=1;x+=2) for(int z=-1;z<=1;z+=2) {
    V corner=v((x<0 ? m.west : m.east)+.5f,LINE_Y,(z<0 ? m.north : m.fork)+.5f);
    if(fabsf(l.eye.x-corner.x)>21 || fabsf(l.eye.z-corner.z)>21) continue;
    bend_board(l,corner,z<0 ? 0 : 2,x*z);
    bend_board(l,corner,x>0 ? 1 : 3,-x*z);
  }
}
static void rail_scene(Player *cam) {
  if(!has_line(&s) || cam->pos.y>12 || cam->pos.z>51) return;
  Lens l=lens(cam);
  RailMap m=line_map(s.seed);
  Cart *c=s.railway.cart+me;
  track_boards(l,m);
  float t=s.tick%8192+poseFraction-1;
  for(int i=0;i<3;i++) {
    V pos=v(line_x(m,i)+.5f,LINE_Y,m.gate[i]+.5f);
    V d=add(add(pos,v(0,1.6f,0)),mul(l.eye,-1));
    float z=dot(l.forward,d);
    if(z< -4 || z>min(farclip,19) || fabsf(dot(d,l.right))>view_span(z)+4 ||
       fabsf(dot(d,l.up))>view_span(z)+4) continue;
    Joint arch=upright(pos,0);
    station_signal(l,arch,i,t,z<10);
    if(z<9) station_wisps(l,arch,i,t);
    if(c->clock && !(c->mail&(1<<i)) && z>.24f)
      flying_letter(l,pos,i,t,fminf(dist(self()->pos,pos),z));
  }
  if((tracking==LINE_ROUTE || line_way_out()) && by_line(self())) line_lights(l);
  if(!c->flash) return;
  // Stars arc up from either side, leaving the center and the next
  // switch in view. A return to the depot gets the larger burst.
  bool finished=!c->clock;
  for(int i=0;i<(finished ? 36 : 18);i++) {
    float f=((CART_GLOW-c->flash)+poseFraction)/CART_GLOW-.029f*(i%6);
    if(f<=0 || f>=1) continue;
    float x=(i%2 ? 1 : -1)*(.26f+f*(i%7*.28f+1));
    float y=.4f-1.14f*f+(1.23f+i%5*.38f)*sinf(f*PI);
    V q=local_point((Joint){l.eye,l.right,l.up,l.forward},x,y-1.03f,2.65f+.17f*(i%4));
    speck(l,q,.049f,i%4==3 ? GOLD : drop_colors[i%3],245-130*f);
  }
}
