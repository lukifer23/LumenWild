#pragma once
// Animate in the fish's local frame. The same joints are used in open
// water, in the Tide Log and inside a single illuminated glass block.
static Joint tail_turn(Joint j,float back,float angle) {
  j.pos=local_point(j,0,0,-back);
  V r=j.right;
  j.right=add(mul(r,cosf(angle)),mul(j.forward,-sinf(angle)));
  j.forward=add(mul(j.forward,cosf(angle)),mul(r,sinf(angle)));
  return j;
}
static void specimen(Lens l,Joint j,int kind,float t,float size,bool close) {
  Fish f=shoal[kind];
  j.forward=mul(j.forward,size);
  j.up=mul(j.up,size);
  j.right=mul(j.right,size);
  D cream=0xfff2d6, shade=lit(f.scales,168);
  float beat=sinf(t),follow=sinf(t-.92f);
  if (f.shape==RAY_FISH) {
    cube(l,j,0,0,.04f,.36f,.142f,.51f,f.scales);
    cube(l,j,0,-.055f,.075f,.36f,.062f,.437f,cream);
    cube(l,j,0,.01f,.301f,.223f,.079f,.081f,f.fin);
    for (int s=-1;s<=1;s+=2) {
      cube(l,j,s*.108f,.084f,.197f,.068f,.055f,.076f,INK);
      if (close) cube(l,j,s*.108f,.106f,.223f,.028f,.024f,.03f,WHITE);
      Joint wing=bank(pivot(j,s*.157f,0,0,0),s*.34f*beat);
      cube(l,wing,s*.092f,0,.028f,.205f,.095f,.412f,f.scales);
      cube(l,wing,s*.11f,.042f,.033f,.077f,.026f,.094f,f.mark);
      Joint tip=bank(pivot(wing,.18f*s,0,0,0),s*(.1f+.46f*follow));
      cube(l,tip,s*.071f,0,-.014f,.158f,.068f,.302f,f.fin);
      cube(l,tip,s*.183f,0,-.078f,.081f,.044f,.157f,f.mark);
      if (close) {
        cube(l,wing,s*.049f,.049f,.159f,.056f,.019f,.046f,cream);
        cube(l,j,s*.091f,.073f,-.082f,.066f,.021f,.07f,f.fin);
      }
    }
    Joint tail=tail_turn(j,.188f,.14f*beat);
    cube(l,tail,0,0,-.119f,.089f,.081f,.257f,f.fin);
    tail=tail_turn(tail,.218f,.34f*follow);
    cube(l,tail,0,0,-.083f,.044f,.044f,.195f,f.mark);
    return;
  }
  if (f.shape==EEL_FISH) {
    cube(l,j,0,0,.252f,.179f,.173f,.211f,f.scales);
    cube(l,j,0,-.066f,.293f,.162f,.061f,.17f,cream);
    for(int s=-1;s<=1;s+=2) {
      cube(l,j,s*.086f,.035f,.314f,.033f,.051f,.057f,INK);
      cube(l,j,s*.087f,.042f,.209f,.028f,.084f,.046f,f.mark);
      if (close) cube(l,j,s*.095f,.05f,.328f,.018f,.016f,.016f,WHITE);
    }
    Joint link=tail_turn(j,-.172f,.26f*beat);
    for (int n=0;n<6;n++) {
      float w=.16f-.018f*n;
      cube(l,link,0,0,-.065f,w,w,.155f,n==5 ? f.mark : f.scales);
      cube(l,link,0,.5f*w,-.074f,w*.46f,.051f,.128f,n&1 ? f.mark : f.fin);
      if (close && n<5) cube(l,link,0,0,-.05f,w+.004f,.62f*w,.042f,f.fin);
      link=tail_turn(link,.126f,.43f*sinf(t-(n+1)*1.04f));
    }
    cube(l,link,0,0,-.036f,.036f,.127f,.106f,f.mark);
    return;
  }
  bool sail=f.shape==SAIL_FISH;
  D belly=mix(cream,f.scales,48);
  cube(l,j,0,0,.048f,.21f,.263f,.453f,f.scales);
  cube(l,j,0,-.032f,.286f,.173f,.16f,.09f,f.scales);
  cube(l,j,0,-.102f,.053f,.217f,.08f,.388f,belly);
  cube(l,j,0,.15f,.009f,.054f,.103f,.232f,f.fin);
  if (sail) {
    Joint flag=pivot(j,0,.132f,.012f,.057f*beat);
    cube(l,flag,0,.069f,-.063f,.049f,.162f,.22f,f.fin);
    cube(l,flag,0,.146f,-.091f,.06f,.075f,.16f,f.mark);
    cube(l,flag,0,.197f,-.137f,.052f,.059f,.069f,f.mark);
    cube(l,j,0,-.178f,-.092f,.041f,.119f,.103f,f.fin);
  }
  for (int s=-1;s<=1;s+=2) {
    cube(l,j,.105f*s,.033f,.211f,.032f,.071f,.067f,INK);
    cube(l,j,.105f*s,.028f,-.105f,.021f,.201f,.057f,f.mark);
    if (close) {
      cube(l,j,.123f*s,.05f,.222f,.009f,.025f,.022f,WHITE);
      cube(l,j,.109f*s,.086f,.092f,.014f,.051f,.06f,f.mark);
      Joint fin=bank(pivot(j,.096f*s,-.021f,.054f,.27f),s*(-.37f+.19f*beat));
      cube(l,fin,.041f*s,0,-.028f,.087f,.035f,.14f,f.fin);
    }
  }
  Joint tail=tail_turn(j,.15f,.38f*beat);
  cube(l,tail,0,0,-.08f,.107f,.156f,.196f,shade);
  tail=tail_turn(tail,.149f,.45f*follow);
  cube(l,tail,0,0,-.062f,.049f,.241f,.133f,f.fin);
  for (int d=-1;d<=1;d+=2)
    cube(l,tail,0,.128f*d,-.129f,.049f,.074f,.107f,f.mark);
}
static bool fish_visible(Lens l,V q,float far) {
  V d=add(q,mul(l.eye,-1));
  float z=dot(l.forward,d);
  if (z<-.65f || z>far || dot(d,d)>far*far) return false;
  float w=(z+.8f)/focal;
  return fabsf(dot(l.right,d))<160*w+.75f && fabsf(dot(l.up,d))<120*w+.75f;
}
static void wild_fish(Lens l,V q,float yaw,int kind,float beat,float size) {
  float d=dist(l.eye,q);
  if (d<.38f) return;
  if (kind==SUNFIN) subject_tag(STUDY_SUNFIN);
  Joint fish=bank(upright(q,yaw),.067f*sinf(beat));
  actorStep=!hd && d<4 ? 2 : 0;
  specimen(l,fish,kind,beat,size,d<4.5f);
  actorStep=0;
  if (kind==SUNFIN) subject_tag(-1);
}
// Only start a shoal in a fully flooded volume. An arch, tree root or
// player wall inside its orbit disqualifies the whole orbit, including
// the tail sweep. Anchors stay in world coordinates as the camera moves.
static bool shoal_space(int x,int y,int z,int rx,int rz) {
  if (!inside(x-rx,y,z-rz) || !inside(x+rx,y,z+rz)) return false;
  for (int b=z-rz;b<=z+rz;b++)
    for (int a=x-rx;a<=x+rx;a++) if (world[idx(a,y,b)]!=SEA) return false;
  return true;
}
static void reef_fish(Lens l,float t) {
  bool night=sun()<.36f;
  if (s.lagoon && fabsf(l.eye.x-64)<15 && fabsf(l.eye.z-89)<14 &&
      shoal_space(64,14,88,3,2)) {
    for (int j=0;j<10;j++) {
      float a=t*(2*PI/311)+j*(2*PI/10);
      V q=v(64.5f+2.61f*cosf(a),14.5f+.137f*sinf(3*a+j),88.5f+1.52f*sinf(a));
      if (fish_visible(l,q,10))
        wild_fish(l,q,atan2f(-2.61f*sinf(a),-1.52f*cosf(a)),
                  night && j%2 ? MOON_EEL : SUNFIN,.39f*t+j,.89f);
    }
  }
  int cx=fl(l.eye.x/6)*6,cz=fl(l.eye.z/6)*6;
  for (int x=cx-12;x<=cx+12;x+=6) for (int z=cz-12;z<=cz+12;z+=6) {
    int a=x+3,b=z+3;
    int y=l.eye.y>28 ? 37 : s.lagoon && abs(a-64)<19 && abs(b-89)<14 ? 16 : SEA_LINE-2;
    V center=v(a+.5f,y+.5f,b+.5f);
    if (dist(center,l.eye)>10.5f || !shoal_space(a,y,b,2,2)) continue;
    D key=noise(a,b,s.seed);
    int kind=water_kind(a,b,night);
    int count=2+(key&1);
    float offset=(key%123)*.05f;
    for(int j=0;j<count;j++) {
      float angle=t*(2*PI/(167+(int)(key%80)))+offset+(2*PI/count)*j;
      float dx=1.69f*cosf(angle),dz=1.1f*sinf(angle);
      V q=add(center,v(dx,.106f*sinf(2*angle+j),dz));
      if (fish_visible(l,q,8.3f))
        wild_fish(l,q,atan2f(-1.69f*sinf(angle),-1.1f*cosf(angle)),kind,
                  offset+.34f*t+j,j ? .69f : .84f);
    }
    // Small air trails stay inside the same clear column.
    if (!fish_visible(l,center,6.4f)) continue;
    for(int j=0;j<4;j++) {
      float phase=fmodf(t+10*j+(key%42),42)/42.f;
      V q=add(center,v(.32f+.08f*sinf(phase*9+j),phase*2-.45f,.11f*cosf(phase*5)));
      float w=.025f+phase*.043f;
      if (get(q)==SEA && get(add(q,v(0,.04f,0)))==SEA)
        cube(l,upright(q,phase*4),0,0,0,w,w,w,j%2 ? TEAL : 0xabdef9);
    }
  }
}
// Divide a wall of tanks on an even scanline. Both passes see the
// original order and use their own sample size. Nothing in the upper
// pass, including a 2x2 terrain sample, ever touches the lower rows.
static void glass_rows(Lens l,float t,int first,int end) {
  Slice slice={.first=first,.end=end};
  l.slice=&slice;
  for(int i=0;i<TANK_LIMIT;i++) if (s.tides.tank[i]) {
    D slot=s.tides.tank[i];
    int k=slot&TANK_CELL,kind=(int)(slot>>TANK_SHIFT)-1;
    V center=v(k%W+.5f,k/(W*W)+.5f,k/W%W+.5f);
    if (!fish_visible(l,center,12)) continue;
    if (first || end!=SH) {
      float y=dot(add(center,mul(l.eye,-1)),l.up);
      // Project the half-extents of the cell onto camera up. Include
      // a small margin at the farthest face and split on an even row.
      float bound=.506f*(fabsf(l.up.x)+fabsf(l.up.y)+fabsf(l.up.z));
      if (first ? y>bound : y< -bound) continue;
    }
    float phase=t*(2*PI/217)+(k%239)*.055f;
    V q=add(center,v(.098f*cosf(phase),.037f+.055f*sinf(2*phase),.094f*sinf(phase)));
    bool ray=shoal[kind].shape==RAY_FISH;
    Joint j=bank(upright(q,-phase-PI),(ray ? .42f : .1f)*cosf(phase*3));
    if (ray) j=pivot(j,0,0,0,-.46f+.14f*sinf(phase*4));
    bool near=dist(center,l.eye)<5;
    slice.step=!hd && near ? 2 : 0;
    specimen(l,j,kind,.3f*t+i,ray ? .54f : .49f,near);
    Joint pot=upright(center,0);
    // Water at the back faces gives the animal contrast even when
    // another player, a villager or bright terrain is behind the tank.
    float x=l.eye.x>=center.x ? -.463f : .463f;
    float z=l.eye.z>=center.z ? .463f : -.463f;
    int bands=near ? 5 : 1;
    for(int j=0;j<bands;j++) {
      float y=-.44f+(j+.5f)*.88f/bands;
      D water=mix(0x0e4265,0x2199a3,near ? 44*j : 95);
      cube(l,pot,x,y,0,.028f,.885f/bands,.936f,water);
      cube(l,pot,0,y,z,.936f,.885f/bands,.028f,water);
    }
    // The water meets the glass rim, so no ground shows between them.
    cube(l,pot,0,.446f,0,.86f,.025f,.86f,0x7de9eb);
    cube(l,pot,0,-.404f,0,.913f,.059f,.913f,0x297895);
    if (near) {
      for(int d=-1;d<=1;d+=2) {
        cube(l,pot,d*.259f,-.316f,.241f*d,.104f,.14f,.098f,0x2db786);
        cube(l,pot,d*.226f,-.235f,.212f*d,.083f,.092f,.069f,0x95df89);
        cube(l,pot,d*.228f,-.335f,-.19f*d,.163f,.068f,.104f,0xffaf79);
      }
      for(int n=0;n<4;n++) {
        float u=fmodf(t+13*n+(k%52),52)/52.f;
        float w=.024f+u*.023f;
        cube(l,pot,.266f+.048f*sinf(n+u*9),u*.69f-.301f,.16f,w,w,w,n&1 ? WHITE : TEAL);
      }
    }
  }
}
static struct { Lens l; float t; } glassJob;
static void glass_bottom(void) {
  glass_rows(glassJob.l,glassJob.t,SH/2,SH);
}
static void aquariums(Lens l,float t) {
  int n=0;
  for (int i=0;i<TANK_LIMIT;i++) if (s.tides.tank[i]) {
    int k=s.tides.tank[i]&TANK_CELL;
    V q=v(k%W+.5f,k/(W*W)+.5f,k/W%W+.5f);
    n+=fish_visible(l,q,12);
  }
  if (worker && n>=4) {
    glassJob.l=l; glassJob.t=t;
    rowJob=glass_bottom;
    SDL_SemPost(begin_rows);
    glass_rows(l,t,0,SH/2);
    SDL_SemWait(rows_done);
    rowJob=NULL;
  } else if (n) glass_rows(l,t,0,SH);
}
static void waterside(Player *cam) {
  Lens l=lens(cam);
  bool wet=get(l.eye)==SEA;
  float t=angling_time();
  aquariums(l,t);
  for (int i=0;i<N;i++) {
    Angler a=s.anglers[i];
    if (!s.p[i].active || !a.timer) continue;
    V q=cork_center(a);
    if (!fish_visible(l,q,18)) continue;
    bool bite=a.timer<=REEL_TICKS, gold=bite && great_catch(a.timer);
    Joint cork=upright(q,0);
    cube(l,cork,0,.043f,0,.17f,.113f,.17f,tide_count(&s)>=2 ? GOLD : WHITE);
    cube(l,cork,0,.155f,0,.124f,.102f,.124f,gold ? WHITE : bite ? TEAL : PINK);
    float r=.13f+fmodf(t,bite ? 12 : 32)*(bite ? .028f : .0105f);
    for (int j=0;j<12;j++) {
      float angle=j*PI/6;
      cube(l,cork,r*cosf(angle),0,r*sinf(angle),.065f,.023f,.065f,gold ? GOLD : WHITE);
    }
    int kind=s.tides.bag[i].line;
    if (bite && !wet) {
      // Keep a breaching fish within the empty cell above its float.
      float u=(REEL_TICKS-a.timer+poseFraction)/REEL_TICKS;
      V leap=add(q,v((u-.5f)*.318f,.24f+.342f*sinf(u*PI),-.06f));
      wild_fish(l,leap,1.23f-.45f*cosf(u*PI),kind,t*.49f+i,.454f);
    } else if (wet && fishing_water(a.cell) && a.timer<=REEL_TICKS+28) {
      float u=limit((a.timer-REEL_TICKS)/28.f,0,1);
      wild_fish(l,add(q,v(.112f*sinf(.29f*t),-.44f-u,-.03f)),1.57f,kind,t*.36f+i,.49f);
    }
  }
  if (wet) reef_fish(l,t);
}
