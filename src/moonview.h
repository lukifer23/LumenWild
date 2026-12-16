#pragma once
// Four independently hinged wings, antennae, eyes and a luminous tail.
// A resting animal opens its wings a little as the next floor wakes.
static void flutter(Lens l,V v,float yaw,float clock,float size,D dye,bool flying) {
  int former=actorStep;
  actorStep=hd ? 0 : 2;
  Joint base=bank(upright(v,yaw),.13f*sinf(clock*.53f));
  base.right=mul(base.right,size);base.forward=mul(base.forward,size);base.up=mul(base.up,size);
  cube(l,base,0,0,0,.11f,.22f,.115f,0x2a1b40);
  cube(l,base,0,-.145f,-.016f,.065f,.09f,.074f,GOLD);
  cube(l,base,0,.112f,.005f,.14f,.096f,.1f,0x382048);
  for(int sign=-1;sign<=1;sign+=2) {
    cube(l,base,sign*.04f,.12f,.062f,.025f,.032f,.02f,WHITE);
    cube(l,base,sign*.071f,.193f,0,.014f,.08f,.02f,GOLD);
    cube(l,base,sign*.081f,.234f,0,.035f,.039f,.035f,WHITE);
    float p=flying ? .47f+.65f*sinf(clock) : .17f+.23f*sinf(clock*.35f);
    Joint top=bank(pivot(base,sign*.04f,.05f,0,0),sign*p);
    cube(l,top,sign*.123f,.025f,0,.24f,.155f,.036f,lit(dye,193));
    cube(l,top,sign*.206f,.095f,0,.164f,.137f,.039f,dye);
    cube(l,top,sign*.248f,.171f,0,.105f,.066f,.044f,WHITE);
    cube(l,top,sign*.173f,.073f,.003f,.085f,.078f,.056f,0x352855);
    cube(l,top,sign*.173f,.073f,.003f,.045f,.04f,.064f,GOLD);
    Joint lower=bank(pivot(base,sign*.034f,-.04f,0,0),sign*(p*.65f-.4f));
    cube(l,lower,sign*.082f,-.047f,0,.16f,.111f,.032f,lit(dye,178));
    cube(l,lower,sign*.14f,-.099f,0,.064f,.08f,.036f,dye);
    cube(l,lower,sign*.14f,-.151f,0,.049f,.032f,.038f,GOLD);
  }
  actorStep=former;
}
static V moon_point(int id,int cell) {
  int u=moon_u(id,cell%7),d=112+cell/7;
  return v(shore_x(id/3,u,d)+.5f,6.01f,shore_z(id/3,u,d)+.5f);
}
static void moon_inlay(Lens l,int id,float time) {
  MoonGame g=s.hollow.game[id];
  const MoonMap *a=moonMaps+id;
  int i=id/3,mirror=moon_mirror(&s,id);
  D dye=moonHue[i];
  bool active=moon_ready(&s,id),done=moon_done(a,g);
  V end=moon_point(id,moon_local(g.cell,mirror)),stone=end;
  bool slide=moon_moving(&g) && g.action!=MOON_AGAIN;
  float t=slide ? moon_progress(g,poseFraction) : 1;
  int former=actorStep;
  actorStep=hd ? 0 : 2;
  if(slide) {
    V start=moon_point(id,moon_local(g.from,mirror));
    V d=add(end,mul(start,-1));
    stone=add(start,mul(d,t));
    for(int k=1;k<=6;k++) {
      V tail=add(start,mul(d,fmaxf(0,t-k*.04f)));
      tail.y+=.025f;
      speck(l,tail,.15f-k*.012f,k&1 ? GOLD : 0xff6b43,198-k*21);
    }
  }
  // The stone slides in the floor. Bevels rise only a few pixels,
  // with the surrounding rim left flush and walkable.
  Joint cut=upright(stone,PI*.25f);
  cube(l,cut,0,.01f,0,.64f,.018f,.64f,0x9b432b);
  cube(l,cut,0,.025f,0,.54f,.018f,.54f,active ? 0xf6982c : 0xa28773);
  cube(l,cut,0,.042f,0,.32f,.018f,.32f,active ? GOLD : 0xbfaca6);
  cube(l,cut,0,.055f,0,.16f,.015f,.16f,WHITE);
  if(active) {
    V center=add(stone,v(0,.085f,0));
    speck(l,center,.32f+.035f*sinf(time),GOLD,95);
    for(int j=0;j<3;j++) {
      float angle=time+j*2.094395f;
      V q=add(center,v(.29f*cosf(angle),.19f+.13f*sinf(angle*2),.29f*sinf(angle)));
      speck(l,q,.039f,WHITE,228);
    }
  }
  for(int k=0;k<49;k++) {
    char tile=a->floor[k];
    if(tile!='1' && tile!='2' && tile!='N') continue;
    V point=moon_point(id,moon_local(k,mirror));
    bool litUp=tile=='N' ? done && t>=.96f : moon_lit(g,k,tile,t);
    D hue=tile=='N' ? GOLD : litUp ? TEAL : PINK;
    if(litUp && tile!='N') {
      Joint q=upright(point,0);
      for(int d=0;d<4;d++) cube(l,q,moonX[d]*.22f,.003f,moonZ[d]*.22f,.22f,.01f,.22f,hue);
    }
    if(active) for(int j=0;j<3;j++) {
      float drift=fmodf(time*.24f+k+j*.32f,1);
      V q=add(point,v(.12f*cosf(time+j),.07f+drift*.43f,.14f*sinf(time+j)));
      speck(l,q,.06f-drift*.03f,hue,(int)(220-160*drift));
    }
  }
  actorStep=former;
  V perch=moon_point(id,38);
  bool fly=!!g.best;
  V moth=add(perch,v(.24f*sinf(time),1.42f+.13f*sinf(time*1.5f),.22f*cosf(time)));
  if(fly) {
    // Clear the lintel's sight line and sweep down across the tiles.
    // Leave a short arc of light behind each wingbeat.
    float start=done ? smooth(limit((s.tick-g.when+poseFraction-9.f)/23.f,0,1)) : 1;
    float angle=time*.53f+id,radius=1.17f;
    V center=moon_point(id,24);
    for(int j=7;j>=0;j--) {
      float a=angle-j*.084f;
      float height=1.48f+.23f*sinf(2*a)+.10f*cosf(4*a);
      V orbit=add(center,v(radius*sinf(a),height,radius*cosf(a)));
      V point=add(moth,mul(add(orbit,mul(moth,-1)),start));
      if(j) speck(l,point,.056f-j*.004f,j&1 ? dye : GOLD,(int)(start*(174-21*j)));
      else moth=point;
    }
  }
  if(!terrain_overlap(moth,(Body){.35f,-.26f,.43f}) && dist(l.eye,moth)>.51f) {
    V aim=add(l.eye,mul(moth,-1));
    flutter(l,moth,atan2f(aim.x,-aim.z),time*4,1.55f,fly ? dye : mix(0xbf87c1,dye,139),fly);
    speck(l,moth,.45f,dye,fly ? 100 : 39);
  }
}
// Only animate rooms near the camera. A shoulder view can be in the
// hall while the player is already on the floor.
static void hollow_scene(Lens l) {
  if (!s.hollow.built || l.eye.y>14) return;
  int x=fl(l.eye.x),z=fl(l.eye.z),i=shore_id(x,z);
  float time=(s.tick%5400+poseFraction)*(PI/36);
  if(i<0) return;
  int d=shore_d(i,x,z),u=shore_u(i,x,z);
  if(d<95 || d>120 || abs(u-64)>15) return;
  for(int id=3*i;id<3*i+3;id++) {
    if((d>=112 && abs(u-moon_center(id))>5) || abs(u-moon_center(id))>9) continue;
    moon_inlay(l,id,time);
  }
}
