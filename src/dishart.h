#pragma once
// The cooker uses the same depth-tested models as the island. Local Y
// is up, Z points away from the table edge. A toss rotates the food
// about its center of mass while the pan rocks in the other direction.
static void serving_round(Lens l,Joint q,float y,float width,float height,D c) {
  cube(l,q,0,y,0,width,height,.64f*width,c);
  cube(l,q,0,y,0,.64f*width,height,width,c);
  cube(l,q,0,y,0,.84f*width,height,.84f*width,c);
}
static void berry_rolls(Lens l,Joint q,int stage) {
  for(int j=0;j<3;j++) {
    Joint bun=pivot(q,j==2 ? 0 : j ? .229f : -.229f,.016f,j==2 ? .20f : -.17f,0);
    D crust=stage==3 ? 0xd96a29 : 0xefba73;
    serving_round(l,bun,.069f,.407f,.145f,crust);
    serving_round(l,bun,.161f,.373f,.097f,stage<3 ? 0xffdf96 : 0xffaf42);
    serving_round(l,bun,.218f,.291f,.053f,0xffde8d);
    if (stage>0) {
      for(int n=-1;n<=1;n+=2)
        cube(l,bun,n*.068f,.262f,.01f,.089f,.062f,.233f,0xfff1ca);
    }
    if (stage>1) {
      serving_round(l,bun,.302f,.128f,.102f,0xd62052);
      cube(l,bun,.020f,.356f,-.014f,.048f,.022f,.045f,PINK);
      cube(l,bank(pivot(bun,.084f,.344f,.041f,0),.36f),0,0,0,.126f,.043f,.067f,0x76d64d);
    }
  }
}
static void toast_stack(Lens l,Joint q,int stage) {
  for(int i=0;i<2;i++) {
    Joint slice=pivot(q,i ? -.068f : .074f,.066f+.118f*i,0,0);
    cube(l,slice,0,0,0,.72f,.112f,.56f,stage<2 ? 0xeaa75f : 0xb0533b);
    cube(l,slice,0,.044f,0,.718f,.016f,.563f,0xffbb5e);
    cube(l,slice,0,.061f,0,.60f,.018f,.456f,stage<2 ? 0xffefbd : 0xffc16f);
  }
  if (stage<1) return;
  Joint top=pivot(q,-.034f,.264f,.03f,0);
  serving_round(l,top,0,.434f,.049f,0xff892f);
  serving_round(l,top,.044f,.34f,.075f,GOLD);
  serving_round(l,top,.094f,.215f,.046f,0xffeda8);
  if (stage<3) return;
  for(int i=-1;i<=1;i++) {
    cube(l,top,.033f+i*.182f,.06f,-.213f,.057f,.017f,.202f,GOLD);
    cube(l,top,.033f+i*.182f,-.018f,-.315f,.057f,.159f-i*.061f,.05f,0xf48a24);
  }
  for(int i=-1;i<=1;i+=2) {
    Joint wedge=bank(pivot(top,i*.237f,.107f,.128f,0),i*.78f);
    cube(l,wedge,0,0,0,.208f,.122f,.11f,0xf86323);
    cube(l,wedge,0,.035f,0,.141f,.094f,.136f,0xffde61);
  }
}
static void reef_stew(Lens l,Joint q,int stage,int kind,float beat) {
  serving_round(l,q,.069f,.604f,.138f,0x125775);
  serving_round(l,q,.198f,.772f,.205f,0x169094);
  serving_round(l,q,.308f,.85f,.075f,0xffc36c);
  serving_round(l,q,.353f,.74f,.044f,0x133858);
  for(int i=-1;i<2;i+=2) {
    cube(l,q,i*.488f,.219f,0,.164f,.083f,.261f,0xe58746);
    cube(l,q,i*.549f,.252f,0,.052f,.114f,.283f,GOLD);
  }
  if (!stage) return;
  serving_round(l,q,.383f,.663f,.051f,stage<3 ? 0xffd796 : 0xff8842);
  Joint fin=bank(pivot(q,.129f,.456f,.09f,0),-.62f);
  cube(l,fin,0,0,0,.115f,.224f,.12f,shoal[kind].scales);
  for(int i=-1;i<2;i+=2)
    cube(l,fin,.061f*i,.137f,0,.1f,.097f,.074f,shoal[kind].fin);
  if (stage<2) return;
  for(int i=0;i<9;i++) {
    float a=i*2.41f+.012f*beat;
    float r=i%3==1 ? .115f : .259f;
    cube(l,q,r*sinf(a),.42f+.021f*cosf(a+beat*.062f),r*cosf(a),.071f,.055f,.062f,
         (D[]){0x91d445,0xfff6c6,0xdc3c42}[i%3]);
  }
}
static void crescent_tart(Lens l,Joint q,int stage) {
  serving_round(l,q,.102f,.83f,.179f,stage<3 ? 0xffce77 : 0xd57639);
  serving_round(l,q,.195f,.91f,.093f,0xffb551);
  serving_round(l,q,.242f,.767f,.081f,stage ? 0x77246b : 0xffdd9d);
  if (!stage) return;
  serving_round(l,q,.293f,.685f,.041f,0xb84290);
  for(int i=0;i<15;i++) {
    float a=i*(2*PI/15);
    cube(l,q,.401f*sinf(a),.263f,.401f*cosf(a),.118f,.096f,.108f,i%2 ? 0xffde83 : 0xffc05f);
  }
  if (stage<2) return;
  // Golden crescent in a dark berry filling, sprinkled with sugar stars.
  for(int i=-3;i<=3;i++) {
    float z=i*.074f;
    float x=-.125f+.02f*i*i;
    cube(l,q,x,.351f,z,.209f-.038f*abs(i),.088f,.078f,GOLD);
  }
  if (stage==3) for(int i=-1;i<2;i++) {
    float x=i ? .139f : .206f,z=.13f*i;
    cube(l,q,x,.339f,z,.109f,.064f,.046f,WHITE);
    cube(l,q,x,.339f,z,.046f,.065f,.109f,WHITE);
  }
}
static void pan_scene(int x,int y,int width,D now) {
  const Serving *a=&kitchen.order;
  bool card=kitchen.screen==MENU_CARD;
  float beat=(now%120000)*.03f;
  float u=card || !kitchen.step ? 1 : limit((now-kitchen.start)/(float)TOSS_MS,0,1);
  bool pan=!card && (u<1 || kitchen.screen==AT_STOVE);
  int stage=card ? FLIPS : kitchen.step;
  float arc=4*u*(1-u);
  int left=x-width/2,top=36;
  for(int j=top;j<=139;j++) {
    D c=mix(0x202c4c,0x8e5048,(j-top)*2);
    if (j>91) c=(j-92)%12==0 ? 0x4d2c37 : (j-92)%12==1 ? 0xab6251 : 0x894845;
    box(left,j,width,1,c);
  }
  for(int i=0;i<width/10;i++) {
    int q=left+i*10;
    box(q,88,10,2,0xffb250);
    box(q,90,10,2,0x292038);
    for(int j=0;j<2;j++) box(q+5*j,top,5,4,((i+j)%2) ? 0x284b63 : 0x56849b);
    int r=(i*47)%92;
    box(q+2,93+r%44,6,1,0x713842);
  }
  for(int i=0;i<15;i++) {
    int q=left+4+hash(i*471)%(width-10);
    int h=45+hash(i*911+2)%41;
    box(q,h,2+(i%2),2,lit(0xffb557,173+71*sinf(beat*.061f+i)));
  }
  for(int j=-14;j<=14;j++) {
    int r=55-j*j/5;
    box(x-r,y+10+j,2*r,1,0x522836);
  }
  memset(depth,0,sizeof depth);
  for(int j=top;j<=139;j++) for(int i=left;i<left+width;i++) depth[j][i]=22;
  Lens l=lens(&(Player){.pitch=-.52f});
  // Card framing stays constant when opened from a wide field of view.
  l.right=mul(l.right,195/focal);l.up=mul(l.up,195/focal);
  float scale=card ? 65 : 59;
  if (!card) y+=3;
  V pt=add(l.eye,add(mul(l.forward,195/scale),
         add(mul(l.right,(x-160)/scale),mul(l.up,(120-y)/scale))));
  Joint q=upright(pt,(card ? -.27f : -.13f)+.09f*sinf(beat*.041f));
  float bump=pan ? .068f*sinf(2*PI*u) : 0;
  Joint tray=bank(q,bump);
  if (pan) {
    for(int i=-4;i<=4;i++) {
      float h=.085f+.073f*sinf(i+beat*.274f);
      cube(l,q,i*.109f,-.106f,0,.096f,.12f+h,.274f,i%2 ? 0xff6634 : GOLD);
    }
    cube(l,tray,.94f,0,0,.89f,.101f,.144f,0x1a2234);
    cube(l,tray,1.19f,.01f,0,.525f,.116f,.162f,0xd67441);
    cube(l,tray,1.403f,.013f,0,.061f,.132f,.183f,GOLD);
  }
  serving_round(l,tray,-.044f,1.28f,.096f,pan ? 0x192636 : 0x1d646b);
  serving_round(l,tray,.014f,1.34f,.076f,pan ? 0xc75e30 : 0x64e7d4);
  serving_round(l,tray,.052f,1.248f,.051f,pan ? 0x293a50 : 0xffedb6);
  serving_round(l,tray,.084f,1.084f,.032f,pan ? 0x132035 : 0x5daab0);
  bool pot=a->dish==REEF_POT;
  Joint food=pivot(q,0,.284f+arc*(pot ? .074f : .362f),0,0);
  if (pan) food=pot ? bank(food,bump) : pivot(food,0,0,0,2*PI*u);
  food=pivot(food,0,-.176f,0,0);
  switch(a->dish) {
    case BERRY_BUN:berry_rolls(l,food,stage);break;
    case SUN_TOAST:toast_stack(l,food,stage);break;
    case REEF_POT:reef_stew(l,food,stage,a->fish,beat);break;
    case MOON_TART:crescent_tart(l,food,stage);break;
  }
  if (!stage || arc>.18f) return;
  for(int i=0;i<5;i++) {
    float f=fmodf(beat+i*14,70)/70;
    float r=.092f*sinf(PI*f);
    Joint puff=bank(pivot(food,(i-2)*.124f+.065f*sinf(f*PI*2+i),
                    (pot ? .54f : .351f)+.47f*f,.12f,0),f*2.3f);
    D c=i%2 ? 0xffe4ad : 0xf4ffff;
    cube(l,puff,0,0,0,r,r,r,c);
    cube(l,puff,.48f*r,.39f*r,0,r*.77f,r*.77f,r*.77f,c);
  }
}
