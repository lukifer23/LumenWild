#pragma once
// The inlet at dusk. Draw directly at panel resolution, keeping the title
// independent of the current save, world RNG, camera and terrain workers.
static void glimmer(int x,int y,int r,D c) {
  box(x-r,y,2*r+1,1,c);
  box(x,y-r,1,2*r+1,c);
  box(x,y,1,1,0xfffee6);
}
static void harbor_sky(int t) {
  const D sky[]={0x172657,0x315494,0x7185c2,0xde88a4,0xffaa78,0xffda85};
  for(int y=0;y<125;y++) {
    int b=y/25;
    D shade=mix(sky[b],sky[b+1],(y%25)*10);
    box(0,y,SW,1,shade);
    if (y<45) continue;
    for (int x=144;x<=254;x++) {
      int r=(x-199)*(x-199)+(y-100)*(y-100);
      if (r<2900) pixels[y][x]=mix(shade,0xffd17d,(2900-r)/24);
      if (r<472) pixels[y][x]=y<95 ? 0xffffcc : y<103 ? 0xfff2a0 : 0xffdd82;
    }
  }
  for (int j=0;j<86;j++) {
    D h=hash(j+130);
    int x=h%320,y=h/1024%55;
    if (j%9==0 && (t/6+j)%22<6) glimmer(x,y,1,0xffd5ab);
    else box(x,y,1,1,mix(pixels[y][x],0xf2eaff,70+(h>>25)));
  }
  for(int i=0;i<31;i++) {
    D k=hash(i*7+729);
    int y=22+k%80,x=(int)((k/19+t/(6+i%3))%432)-80;
    D c=mix(pixels[y][0],y<60 ? 0xcb92d4 : 0xffb79b,104);
    int w=17+(k>>19)%47;
    box(x,y,w,2,c);
    box(x+w/3,y-3,w/2,4,c);
    box(x+w/2,y-4-(i%5),w/4,5+(i%5),c);
    box(x-5,y+2,w*3/4,1,mix(c,0xffdf9f,y>60 ? 175 : 52));
    box(x+w,y,5,1,c);
  }
  for (int j=0;j<2;j++) for(int x=0;x<320;x+=2) {
    int peak=abs(x-201);
    int h=min(46,peak/3);
    int y=114+j*7-fl(h*field(x,0,41-13*j,214+j)+12*field(x,1,8,2+j));
    box(x,y,2,125-y,j ? 0x655780 : 0xb56c8c);
    if (j && hash(x)%3==0) box(x,y-3,1,4,0x655780);
  }
  // Swallows bank across the sun. Keep the title legible at the left.
  for (int i=0;i<5;i++) {
    int x=337-((t/3+i*13)%240),h=((t/3+i*2)%6);
    int y=60+i*4-abs(h-3);
    int flap=h>3 ? 1 : h>1 ? 0 : -1;
    box(x-1,y,3,1,0x423966);
    for(int a=-1;a<=1;a+=2) {
      box(x+2*a,y+flap,1,1,0x423966);
      box(x+3*a,y+2*flap,1,1,0x423966);
    }
  }
}
static void harbor_pine(int x,int y,int size,D c) {
  box(x-1,y-size,2,size,0x312945);
  for(int j=1;j<=5;j++) {
    int h=max(2,size/6),r=1+size*j/23;
    box(x-r,y-size+h*(j-1),r*2+1,h,c);
    box(x-r,y-size+h*(j-1),r,1,lit(c,340));
    box(x-r-1,y-size+h*j-1,r+1,1,c);
    box(x-r+1,y-size+h*j,2,2,c);
  }
}
static void harbor_house(int x,int y,int w,D roof) {
  int h=w*2/3;
  box(x,y-h,w,h,0x553357);
  box(x,y-h,w/2,h,0xc06455);
  for (int j=0;j<w/2;j+=2) {
    box(x-2+j/2,y-h-j,w+4-j,2,roof);
    box(x-2+j/2,y-h-j,3,1,0xff9961);
  }
  box(x+w-4,y-h-w/2,2,5,0x402440);
  box(x+1,y-h+1,w/2-1,1,0x8a4853);
  for(int j=3;j<w-1;j+=5) {
    box(x+j-1,y-5,4,5,0x452c4a);
    box(x+j,y-4,2,3,j==3 ? TEAL : 0xffc165);
  }
}
static void harbor_light(int x,int y,int t) {
  const D night=0x2a284a, brick=0xe55b4b, cream=0xffca87;
  // Timber deck, tapered masonry and a balcony below a rotating lens.
  for(int j=0;j<4;j++) {
    int half=12-j;
    int top=y-12*(j+1);
    box(x-half-1,top,2*half+3,13,night);
    box(x-half,top,2*half+1,11,j%2 ? 0x9b455d : 0x876084);
    box(x-half,top,half+3,11,j%2 ? brick : cream);
    box(x-half,top,3,11,j%2 ? 0xff9461 : WHITE);
    box(x-half,top,2*half+1,2,j%2 ? 0xb94855 : 0xbe7674);
    box(x-1,top+3,4,7,night);
    box(x,top+4,2,4,j%2 ? GOLD : 0x4d5a86);
    if (!j) box(x-3,top+4,7,9,night);
  }
  int a=y-68;
  box(x-14,a+17,29,4,night); box(x-13,a+21,26,2,0x603c63);
  for (int k=-13;k<=13;k+=2) box(x+k,a+12,1,6,night);
  box(x-14,a+12,29,1,night);
  box(x-10,a+3,21,14,night); box(x-8,a+3,17,12,0xf17944);
  box(x-13,a,27,4,night);
  for(int j=0;j<5;j++) {
    int sz=11-j*2;
    box(x-sz,a-2*j-1,2*sz+1,2,j%2 ? 0x663454 : 0x442b4d);
    box(x-sz,a-2*j-1,sz,1,0xff8f51);
  }
  box(x,a-23,1,15,night);
  for(int i=0;i<8;i++) {
    int f=(t/3+8-i)%8;
    box(x+1+i,a-23+(f<4),1,5-i/3,i<4 ? 0xff8555 : 0xf95150);
  }
  int sweep=t%112;
  int light=abs(sweep-56)*10;
  int flare=limit(230-light,0,230);
  for(int j=-18;j<=18;j++) for(int i=-18;i<=18;i++) {
    int strength=335-i*i-j*j;
    if (strength>0) {
      D *q=&pixels[a+9+j][x+i];
      *q=mix(*q,0xffc446,(55+flare/2)*strength/335);
    }
  }
  for(int j=-6;j<=6;j+=6) {
    box(x+j-1,a+5,4,9,0xffcb54);
    box(x+j-1,a+6,3,7,0xfff6b6);
  }
  glimmer(x,a+9,4+flare/26,0xffffde);
}
static void harbor_water(int t) {
  for(int y=125;y<211;y++) {
    D shade=mix(0xf08b7d,0x255092,min(256,8*(y-125)));
    box(0,y,320,1,mix(shade,0x072246,max(0,(y-155)*4)));
  }
  for(int j=0;j<545;j++) {
    D k=hash(j+811);
    int y=k%77+125;
    int x=(k/83+t/(4+j%8))%330-8;
    int z=x-199;
    int r=18+(k/73%10)+(y-125)/5;
    D c=abs(z)<r ? (j%4 ? 0xffb769 : 0xffe384) : y<140 ? 0x8f6988 : 0x4086b2;
    box(x,y,1+k%16,1,mix(c,0x162849,min(210,(y-125)*2+(int)(k>>26))));
  }
  for(int j=0;j<72;j++) {
    D k=hash(j+120);
    int phase=(t/2+j*13)%38;
    int x=181+k%36,y=126+k/46%35;
    if(phase<19) box(x,y,1+phase/3,1,phase<10 ? 0xffeba2 : 0xffb070);
  }
  for (int i=0;i<3;i++) {
    int x=277-((i*41+t/(16-i*3))%173), y=140+i*7+((t/13+i)%2);
    box(x-9,y+3,20,1,0xffad8b);
    box(x-6,y,15,2,0x372844); box(x-4,y+2,10,1,0x302b50);
    box(x,y-11,1,12,INK);
    for (int j=0;j<9;j++) box(x+1,y-10+j,1+j/2,1,i==2 ? 0xff9663 : 0xffdda1);
  }
}
static void harbor_island(int t) {
  for (int x=208;x<320;x+=2) {
    int h=128-min(45,(x-208)/2)*(35+field(x,1,6,12)*21)/100;
    box(x,h,2,131-h,0x272952);
    box(x,h,2,3,0x2b564e);
    box(x,h+3+(hash(x)&3),1,2,0x6a4665);
    if (hash(x)%2) box(x,131,4,2,0x332c50);
  }
  for(int j=0;j<15;j++) {
    int x=224+j*7;
    harbor_pine(x,123-max(0,x-237)/6,9+hash(j)%18+j,0x273756);
  }
  harbor_house(266,113,18,0xb54152);
  harbor_house(284,113,24,0x305471);
  for(int j=0;j<3;j++) {
    int x=233+j*10;
    box(x,119-j*2,15,9,0x62435f);
    box(x,117-j*2,15,3,0x755959);
    box(x,117-j*2,15,1,0xffab5d);
  }
  harbor_light(257,115,t);
  harbor_house(224,122,16,0x4d4367);
  harbor_house(276,121,14,0x923347);
  for(int j=0;j<6;j++) {
    int x=205+j*6;
    box(x,125,2,9,0x322849);
    if (!(j%3)) {
      box(x,118,2,9,0x322849);
      glimmer(x+1,118,2,GOLD);
      for(int b=0;b<5;b++) box(x-1+((t/6+b)%2),133+2*b,3,1,j ? 0xe88d65 : 0xffdd84);
    }
  }
  box(203,125,45,3,0x392949);
  box(203,125,45,1,0xf98953);
  for(int j=0;j<5;j++) harbor_pine(305+j*5,130,31+12*j,0x102c3e);
}
static void harbor_trail(int t) {
  // The last bend in the cliff path.
  for (int x=0;x<320;x+=4) {
    int y=x<=160 ? 180-max(0,165-x)/3 :
          x<202 ? 180 : x<212 ? 183 : x<224 ? 188 : x<230 ? 197 : 220;
    if(x>=262) y=194-(x-262)/2+(hash(x)%5);
    box(x,y,4,220-y,0x142341);
    box(x,y,4,5,0x225659);
    box(x,y,4,1,0x63b986);
    if (hash(x+1)%4) box(x,y+5,3,4,0x1f3d53);
    if (hash(x+2)%3) box(x,y-1,2,2,0x87eba0);
    if (x>191 || x<172) {
      int h=1+hash(x+16)%6;
      box(x+2,y-h,1,h,0x214359);
      if (h>4) box(x+2,y-h,2,2,x%3 ? 0xff9b5f : 0xb3eb7d);
    }
  }
  harbor_pine(156,182,53,0x183454);
  harbor_pine(140,185,83,0x122947);
  harbor_pine(311,186,90,0x0c1d38);
  harbor_pine(281,191,34,0x142944);
  harbor_pine(296,186,53,0x102341);
  const char *walker[]={
    "    kkkkkk    ",
    "   kppppppk   ",
    "  kpppsssspk  ",
    "  kpssbbbbbsk ",
    "  kpsbbbbhhhk ",
    "  kpsbbbhkhhk ",
    "   kpsbbhhhk  ",
    "   krrrrrokk  ",
    "  kssrrrrpsk  ",
    " kkkkkkbksppk ",
    " koooorkksspkk",
    " kodddokkkkhhk",
    " kddldokkk kk ",
    " kdddookbbk   ",
    "  kkkkksppk   ",
    "  kpppkkskk   ",
    "   kbbk kbdk  ",
    "   kddk kddk  ",
    "  kkkkk kkkkk "
  };
  const char *key="kpsbhr odl";
  const D colors[]={0x13182c,0x147a79,0x58ceb0,0x352b44,0xffc37a,0xce4252,0,0xf69847,0x7f4444,0xffea89};
  int top=142, x=166;
  for(int j=0;j<LEN(walker);j++) for(int i=0;walker[j][i];i++) {
    char ch=walker[j][i];
    if(ch!=' ') {
      D c=colors[strchr(key,ch)-key];
      box(x+2*i,top+2*j,2,2,c);
    }
  }
  for (int i=0;i<12;i++) {
    int f=(i+t/3)%12, h=top+14+(abs(6-f)/3);
    box(x+6-i,h,1,3,i<10 ? 0xd54053 : GOLD);
    box(x+6-i,h,1,1,0xff865b);
  }
  int l=x+26+(t/22)%2;
  box(l-1,top+24,1,4,INK); box(l-5,top+27,9,8,INK);
  box(l-4,top+28,7,5,0xef7734); box(l-3,top+29,5,4,GOLD);
  for(int j=-10;j<=10;j++) for(int i=-10;i<=10;i++) {
    int f=100-i*i-j*j;
    D *q=&pixels[top+30+j][l+i];
    if(f>0) *q=mix(*q,0xff9136,f+(t%18<9 ? f/3 : 0));
  }
  glimmer(l-1,top+30,2,0xffef95);
  for (int i=0;i<21;i++) {
    D r=hash(i+81);
    int x=146+r%170,y=185-r/141%38;
    int p=(t/2+i*5)%38;
    if(p>15) continue;
    glimmer(x,y-p/3,p<5,0xf9b23e);
  }
}
// A bevel is painted once across the word rather than around each pixel.
static void island_logo(int x,int y) {
  const char *word="LUMENWILD";
  const D bands[]={0xfff8bf,0xffdb79,0xffcd5d,0xffb849,0xffa144,0xff8742,0xff743e};
  for (int pass=0;pass<3;pass++) for (int n=0;n<9;n++) {
    const U *glyph=letters[word[n]-'A'];
    for (int i=0;i<5;i++) for (int j=0;j<7;j++) if (glyph[i]&(1<<j)) {
      int a=x+18*n+i*3,b=y+j*3;
      if (!pass) box(a-2,b-2,8,11,0x10132b);
      else if (pass==1) box(a,b+1,5,6,0x9a3940);
      else {
        box(a,b,4,3,bands[j]);
        if (!j || !(glyph[i]&(1<<(j-1)))) box(a,b,4,1,0xffffbf);
        if (!i || !(glyph[i-1]&(1<<j))) box(a,b,1,3,0xffe48e);
      }
    }
  }
  box(x+11,y+31,140,12,0x15244b);
  text(x+30,y+34,0xb9ffe6,1,"THE LANTERN ISLES");
  glimmer(x+20,y+37,3,GOLD); glimmer(x+142,y+37,3,GOLD);
}
static void harbor_button(int x,int y,const char *key,const char *name,D accent) {
  int w=6*strlen(key)+8;
  box(x,y+1,w,9,lit(accent,138)); box(x+1,y,w-2,11,accent);
  text(x+4,y+2,INK,1,"%s",key);
  text(x+w+5,y+2,WHITE,1,"%s",name);
}
static void harbor_menu(D ms) {
  int t=(ms/50)%1000000;
  harbor_sky(t);
  harbor_water(t);
  harbor_island(t);
  harbor_trail(t);
  island_logo(14,15);
  plate(266,9,45,15,0x445a70);
  text(278,13,DIM,1,LUMENWILD_VERSION);
  plate(13,68,131,123,0x7197a3);
  static const uint16_t symbols[][9]={
    {16,56,124,254,511,238,238,238,238},         // Cabin
    {40,56,16,124,108,108,124,16,56},            // Lantern
    {16,8,508,8,16,32,254,32,16},                // Crossing
    {198,511,273,273,273,273,273,495,16},        // Field guide
    {56,186,511,455,455,455,511,186,56},         // Settings
    {248,136,132,130,159,130,132,136,248}        // Exit
  };
  static const D colors[]={0x9cd377,0xffb35c,TEAL,0xff9e98,0x8dbdf7,0xcf9bdb};
  for(int i=0;i<LEN(title);i++) {
    int y=73+i*19;
    if (cur==i) {
      box(17,y,123,18,0x275062);
      box(17,y,3,18,TEAL); box(20,y,120,1,0x447485);
      text(127,y+6,GOLD,1,">");
    }
    for(int j=0;j<9;j++) for(int k=0;k<9;k++)
      if (symbols[i][j]&(256>>k)) box(25+k,y+4+j,1,1,colors[i]);
    text(41,y+6,i==cur ? GOLD : WHITE,1,"%s",title[i]);
  }
  box(0,203,SW,37,0x0a1428); box(0,203,SW,1,0x3f6072);
  char recent[26];
  if (lastIsland) snprintf(recent,sizeof recent,"RESUME %02d",lastIsland);
  if (notice[0]) text(-1,210,PINK,1,"%s",notice);
  else {
    harbor_button(12,208,"A","SELECT",TEAL);
    harbor_button(114,208,"R1","NEW ISLAND",TEAL);
    if (lastIsland) harbor_button(215,208,"START",recent,GOLD);
    else harbor_button(215,208,"B","GO TO EXIT",DIM);
  }
  harbor_button(12,224,"X","RING + WATCH",0x86c6ff);
  harbor_button(120,224,"Y","SKY TRAILS",GOLD);
  harbor_button(207,224,"L1","LEARN TO PLAY",TEAL);
}
