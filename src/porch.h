#pragma once
// The bunting is tied to both eaves, above the ordinary walking
// space. Pull it down as soon as either knot loses its roof tile or
// a new block enters the space needed by the cloth.
static bool has_bunting(int town) {
  if (!town_stage(town,FRIENDS)) return false;
  int x=village_x(6+2*town);
  for(int i=-3;i<=3;i++)
    if (at(x+i,22,62)!=AIR || at(x+i,21,62)!=(abs(i)==3 ? town ? TILES : BRICK : AIR))
      return false;
  return true;
}
static void bunting(Lens l,int town,float t) {
  int x=village_x(6+2*town);
  V p=v(x+.5f,22,62.52f);
  if (!town_in_view(l,p,3.5f) || !has_bunting(town)) return;
  l=fitting_lens(l,p);
  bool market=s.trust[town]==LEN(projects);
  D colors[]={town ? 0xfe6685 : 0x17c6ae,0xffc34a,town ? 0x9c82f1 : 0xee5e6e,0xffedbc};
  Joint center=upright(p,0);
  for(int i=-1;i<=1;i+=2) {
    cube(l,center,3*i,.159f,0,.114f,.324f,.119f,0x603146);
    cube(l,center,3*i,.307f,0,.151f,.095f,.149f,market ? GOLD : colors[0]);
  }
  float phase=t*(2*PI/135);
  // Each cord segment joins two samples of the same shallow parabola.
  for(int i=0;i<8;i++) {
    float d=(i-3.5f)*.75f,slope=.12f*d;
    float y=.233f+.06f*(d*d+.140625f)-.54f;
    Joint line=bank(pivot(center,d,y,0,0),atanf(slope));
    cube(l,line,0,0,0,.761f*sqrtf(1+slope*slope),.039f,.04f,0x502842);
    float flutter=.24f*sinf(phase-.55f*i)+.11f*sinf(phase*3+i);
    Joint cloth=pivot(line,0,0,0,flutter);
    D fabric=colors[(i+town)%4];
    cube(l,cloth,0,-.156f,0,.437f,.318f,.046f,fabric);
    cube(l,cloth,0,-.365f,0,.287f,.132f,.046f,fabric);
    cube(l,cloth,0,-.481f,0,.132f,.117f,.047f,fabric);
    if (market) {
      Joint pin=bank(pivot(cloth,0,-.197f,0,0),PI*.25f);
      cube(l,pin,0,0,0,.157f,.157f,.061f,0x872e47);
      cube(l,pin,0,0,0,.099f,.099f,.079f,night_market(town) ? WHITE : GOLD);
    }
  }
}
static void yard_fitting(Lens l,Mount m,float t) {
  int k=m.cell,x=k%W,y=k/(W*W),z=k/W%W,dx=backX[m.face],dz=backZ[m.face];
  float yaw=atan2f(-dx,dz);
  if(world[k]==SEA) {
    V q=v(x+.5f+.44f*dx,y+3.5f,z+.5f+.44f*dz);
    if(!town_in_view(l,q,1.6f) ||
       site_occupant(x-abs(dz),y+2,z-abs(dx),x+abs(dz),y+4,z+abs(dx))) return;
    l=fitting_lens(l,q);
    Joint hub=upright(q,yaw);
    cube(l,hub,0,0,-.046f,.34f,.34f,.163f,0x582941);
    wind_wheel(l,hub,0,true,t);
  } else if(world[k]==CHEST) {
    // Hang the hem under the front glass pane and leave headroom.
    V q=v(x+.5f-2.408f*dx,y+1.942f,z+.5f-2.408f*dz);
    if(!town_in_view(l,q,1.6f)) return;
    l=fitting_lens(l,q);
    Joint edge=upright(q,yaw);
    for(int i=-3;i<=3;i++) {
      D color=i%2 ? 0xf46052 : 0xffdf91;
      float h=.027f*sinf(t*(2*PI/90)+i);
      cube(l,edge,i*.417f,0,0,.421f,.12f,.111f,color);
      cube(l,edge,i*.417f,-.063f+h,0,.322f,.085f,.115f,i%2 ? 0xad3640 : GOLD);
    }
  } else {
    // Five paper lanterns rise to the music. A low ceiling holds them
    // back. The four permanent posts light the walkable stage itself.
    for(int i=-2;i<=2;i++) {
      float phase=t*(2*PI/72)+i*1.55f;
      float back=i==0 ? -.73f : abs(i)==1 ? -1.66f : -.29f;
      float side=i ? (i<0 ? -1 : 1)*(.93f+.16f*sinf(phase)) : 0;
      V q=v(x+.5f+dx*back-dz*side,y+(i ? 3.05f : 3.69f)+.27f*cosf(phase),
            z+.5f+dz*back+dx*side);
      if (town_in_view(l,q,.86f) && clear_light(q))
        paper_lamp(fitting_lens(l,q),q,((D[]){0xf0759e,0x58e8db,GOLD,0xff7956,0xb48aff})[i+2],phase);
    }
  }
}
