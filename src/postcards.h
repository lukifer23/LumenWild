#pragma once
// Illustrate the current island, using the animal, collar, moth colors
// and villagers the player will actually meet. All animation uses the
// menu clock. The simulation, world RNG and photo journal stay untouched.
enum { CARD_X=139, CARD_Y=34, CARD_W=170, CARD_H=82 };
static V postcard_point(int x,int y,float z) {
  return v((x-160)*z/195.f,(120-y)*z/195.f,-z);
}
static void postcard_mask(void) {
  memset(depth,0,sizeof depth);
  for(int y=CARD_Y;y<CARD_Y+CARD_H;y++)
    for(int x=CARD_X;x<CARD_X+CARD_W;x++) depth[y][x]=20;
}
static void card_sea(float time) {
  for(int y=34;y<116;y++) {
    D water=mix(0x103056,0x39b4b5,(116-y)*3);
    for(int x=139;x<309;x++) {
      int shine=(x+y/3+(int)(5*sinf(.031f*time)))%54;
      pixels[y][x]=shine<10 || shine==14 ? mix(water,0xa2fff5,(116-y)) : water;
    }
  }
  for (int i=0;i<17;i++) {
    int x=139+i*10,y=102+hash(i+99)%10;
    box(x,y,10,116-y,0x0e3855);
    box(x,y,10,3,0x23636c);
    if (i<3 || i>=14) for(int j=0;j<4;j++) {
      int u=x+4+3*sinf(.08f*time+.4f*j+i);
      box(u,y-j*6-5,3,6,0x1f9d8d);
      box(u-1,y-j*6-6,5,2,0x6cde9c);
    }
  }
  for (int i=1;i<=17;i++) {
    int x=142+hash(i*877u)%161+2*sinf(.053f*time+i);
    int y=35+(int)fmodf(74.f*(i+1)-fmodf(time*(.33f+.075f*(i%4)),74),74);
    box(x,y,2,2,0x88dedc);
    if (i%2) box(x,y,1,1,WHITE);
  }
  int kind=sun()<.36f ? MOON_EEL : SUNFIN;
  Lens l={.right={1,0,0},.up={0,1,0},.forward={0,0,-1}};
  Joint fish=upright(postcard_point(222+7*sinf(.04f*time),74+3*sinf(.09f*time),2.27f),
                     -2.11f+.21f*sinf(time*.05f));
  fish=pivot(fish,0,0,0,-.08f+.065f*sinf(.061f*time));
  specimen(l,fish,kind,time*.22f,kind==SUNFIN ? 1.31f : 1.04f,true);
}
static void card_cave(Player *cam,float time) {
  for(int y=34;y<116;y++) box(139,y,170,1,mix(0x171637,0x7d50a4,(y-34)*3));
  for(int i=0;i<34;i++) {
    int x=139+5*i,h=6+hash(i)%12;
    int edge=abs(i-17);
    box(x,34,5,h,0x332556);
    box(x,34,5,h-5,0x221e3c);
    box(x,100-edge/2,5,16+edge/2,0x352462);
    box(x,104-edge/2,5,12+edge/2,0x191d39);
    if (i%5==0 || edge>=15) {
      D crystal=i%2 ? 0x44b2db : 0xc071fa;
      int y=101-edge/2;
      box(x,y-h,4,h,crystal);
      box(x,y-h,2,h,0x9eeafa);
      box(x+1,y-h-2,2,2,WHITE);
    }
    if (edge<15 && i%3) {
      int y=94-(int)fmodf(i*51.f-fmodf((.12f+.035f*(i%5))*time,38.f),38.f);
      glimmer(x,y,1+(sinf(i+.08f*time)>.93f),i%2 ? 0xffacfa : 0x71e5ff);
    }
  }
  for(int i=WEST_MOTH;i<=EAST_MOTH;i++) {
    int dir=i==WEST_MOTH ? -1 : 1;
    Mob m=s.crit[i];
    m.a=PI+.45f*dir+.2f*sinf(.057f*time+i);
    m.pos=postcard_point(224+dir*32+5*sinf(i+time*.064f),72+7*sinf(i*3+time*.091f),5.2f);
    m.pos.y-=1;
    moth_pose(cam,m,i,time);
  }
}
static void card_country(int trip,float time) {
  static const D sky[TRIP_COUNT]={0x629cdd,0x3eb7bb,0x905491,0x56a9c2,0x6a9fee,0xb57086,0x5d78b7,0x453366};
  static const D horizon[TRIP_COUNT]={0xffce8f,0x9befcb,0xff9d60,0xffdd86,0xffca78,0xffc67c,0xffac81,0xff7b75};
  bool late=trip==TRIP_DAWN || trip==TRIP_HOME;
  for(int y=34;y<87;y++) box(139,y,170,1,mix(sky[trip],horizon[trip],(y-34)*4));
  int sunX=trip==TRIP_POST ? 172 : 269;
  for(int j=-10;j<=10;j+=2) {
    int w=11-max(0,abs(j)-5);
    box(sunX-w,54+j,2*w,2,j>5 ? 0xffcb7e : 0xfff2b0);
  }
  int drift=5*sinf(.014f*time);
  box(160+drift,48,33,3,0xffdbab);
  box(168+drift,45,15,4,0xffead2);
  box(242-drift,57,31,3,0xffbe98);
  box(259-drift,60,33,2,0xffcd8e);
  for(int n=0;n<34;n++) {
    int x=139+n*5;
    int h=59+min(abs(n-6),abs(n-23))*3+hash(n+13)%5;
    box(x,h,5,95-h,late ? 0x6c4977 : 0x797895);
    if (h<67 && !late) box(x,h,5,3,0xffdfc3);
    int y=77+5*sinf(n*.4f)-abs(n-16)/3;
    box(x,y,5,94-y,late ? 0x3c355b : 0x345c71);
    if (n>1 && n<32 && n%4==0)
      harbor_pine(x,92,13+hash(n*197u)%11,late ? 0x292b50 : 0x214958);
  }
  box(139,91,170,25,late ? 0x487466 : 0x8bb854);
  box(139,97,170,19,late ? 0x325566 : 0x548a4b);
  box(139,109,170,7,late ? 0x1c394e : 0x306b46);
  for(int i=0;i<34;i++) {
    int x=139+5*i,y=99+hash(i*227u)%16;
    box(x,y,4,1,mix(pixels[y][x],0xdef18e,84));
    if (i%5==2) {
      box(x+1,y-6,1,6,0x376047);
      box(x,y-8,4,3,i%2 ? GOLD : WHITE);
    }
  }
  harbor_pine(152,99,40,late ? 0x242940 : 0x20434c);
  harbor_pine(297,101,35,late ? 0x26294b : 0x22554b);
}
static void cabin_card(float time) {
  box(184,96,87,6,0x293251);
  box(235,60,8,21,0x6e3e4e);
  for(int i=0;i<4;i++) {
    int y=56-(int)fmodf(5*i+time*.19f,20);
    box(237+2*sinf(y*.28f),y,5,4,0xf5b0a7);
  }
  for (int j=0;j<6;j++) {
    box(190,68+j*5,67,5,0x603147);
    box(191,68+j*5,40,4,0xbe6341);
    box(193,68+j*5,4,4,0xf19950);
    box(231,68+j*5,24,4,0x914444);
  }
  for(int i=0;i<6;i++) {
    int w=5+i*4,y=49+i*4;
    box(211-w,y,2*w+27,5,0x252943);
    box(211-w,y,2*w,5,0xd0744f);
    box(211-w,y,5,5,0xffb364);
    box(211+w,y,27,3,0x325067);
  }
  for(int i=0;i<3;i++) {
    int x=198+i*22;
    box(x,76,11,11,0x54304a);box(x+1,77,9,8,0xffb23d);
    box(x+1,77,7,6,0xffe680);box(x+5,76,1,11,0x934345);
  }
  box(208,80,11,18,0x47334a);box(209,82,8,16,0x774043);box(214,88,2,2,GOLD);
  for (int i=0;i<4;i++) box(207-i*3,98+i*4,13+6*i,3,0xc19265);
  box(267,91,18,16,0x412a3a);
  icon(268,90,CHEST,2);
  glimmer(276,88,2+(sinf(time*.087f)>0),GOLD);
}
static void beacon_card(float time) {
  for(int y=34;y<89;y++) {
    int w=3+(88-y)/6;
    for(int i=-w;i<=w;i++) {
      D *p=&pixels[y][224+i];
      *p=mix(*p,WHITE,210-abs(i)*175/w);
    }
  }
  for(int i=0;i<4;i++) {
    int w=22-i*3;
    box(224-w,98-5*i,2*w,6,0x20304a);
    box(224-w,98-5*i,w,3,0x4c6ebe);
    box(224,98-5*i,w,3,0x405586);
  }
  for(int sgn=-1;sgn<=1;sgn+=2) {
    int x=224+sgn*25;
    box(x-4,66,8,32,0x3b3154); box(x-4,67,3,30,0x9379a8);
    box(x-6,65,12,6,GOLD); box(x-6,81,12,3,0xff8242);
    glimmer(x,63,4,WHITE);
  }
  int h=72+2*sinf(.085f*time);
  for(int i=-12;i<=12;i+=2) {
    int w=13-abs(i);
    box(224-w,h+i,2*w,2,0xffcf4f); box(224-w,h+i,w,2,WHITE);
    if (w>4) box(228-w,h+i,2*w-8,2,0x32cca8);
  }
  glimmer(224,h,5,WHITE);
  for(int n=0;n<10;n++) {
    int x=180+hash(n*23u)%88;
    int y=82-(int)fmodf(n*20.f+time*.26f,44);
    glimmer(x,y,1+(n%4==0),GOLD);
  }
}
static void postcard(int trip,float time) {
  float save=focal;
  set_projection(195);
  Player cam={.pos={0,-1.57f,0}};
  if (trip==TRIP_FISH || trip==TRIP_WINGS || trip==TRIP_FRIEND || trip==TRIP_VILLAGE || trip==TRIP_LENS)
    postcard_mask();
  if (trip==TRIP_WINGS && glowdeep()) card_cave(&cam,time);
  else if (trip==TRIP_FISH) card_sea(time);
  else {
    card_country(trip,time);
    if (trip==TRIP_HOME) cabin_card(time);
    else if (trip==TRIP_DAWN || (trip==TRIP_VILLAGE && s.crit[6].kind!=FARMER)) beacon_card(time);
    else if (trip==TRIP_VILLAGE) {
      harbor_house(165,91,23,0x343553);
      harbor_house(261,92,21,0x394152);
      box(139,102,170,14,0x238399);
      for(int n=0;n<8;n++) box(143+20*n+4*sinf(n+.07f*time),106+n%3*3,11,2,0x8ae8db);
      for(int i=-1;i<=1;i+=2) {
        int id=i==1 ? 8 : 6;
        Mob m=s.crit[id];
        m.pos=postcard_point(224+i*23,113,5.5f);
        m.a=PI+i*.53f+.12f*sinf(.06f*time+i);
        draw_resident(&cam,m,id,time,true);
      }
      for(int j=0;j<10;j++) box(182+9*j,106,8,10,j%2 ? 0x665f78 : 0x92819c);
      box(182,106,89,2,0xd0b9a5);
    } else if (trip==TRIP_FRIEND || trip==TRIP_LENS) {
      int i=trip==TRIP_LENS && fern(FERN) ? FERN : trip_grazer();
      if (i>=0) {
        box(191,104,66,6,0x2e5444);
        Joint root=upright(postcard_point(225,105,4.68f),2.53f+.24f*sinf(.044f*time));
        grazer_pose(lens(&cam),root,s.crit[i],i,time,s.herd[i].collar,true,0);
      }
      if (trip==TRIP_LENS) {
        for(int a=-1;a<=1;a+=2) for(int b=-1;b<=1;b+=2) {
          int x=224+55*a,y=75+32*b;
          box(x-(a>0 ? 11 : 0),y,13,2,WHITE);
          box(x,y-(b>0 ? 11 : 0),2,13,WHITE);
        }
        box(275,50,4,4,PINK);
      }
    } else if (trip==TRIP_POST) {
      if (!original_mail()) { icon(208,61,PICK,4); }
      else {
        harbor_house(162,92,22,0x463e70);
        box(190,97,73,6,0x4d4b43);
        box(202,58,44,41,0x572d47);
        icon(204,58,PARCEL,5);
        for(int j=0;j<4;j++) {
          int x=208+j*11;
          box(x,105,7,7,0x213048);
          box(x+1,106,5,5,world[s.parcel[j]]==PARCEL ? 0x677386 : GOLD);
        }
        glimmer(249,59,3+2*sinf(time*.115f),GOLD);
      }
    } else for(int i=0;i<4;i++) icon(177+i*25,75,i==0 ? SPROUT : i==1 ? BLOOM : FRUIT,3);
  }
  set_projection(save);
}
