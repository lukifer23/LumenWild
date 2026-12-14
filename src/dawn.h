#pragma once
// The camp vignette is drawn at menu cadence. No random draws from the
// island and no simulation ticks are needed to play the sunrise.
static void dawn_song(void) {
  cue(FXRustle,.53f,.66f,0);
  static const float phrase[]={.56f,.75f,.94f,1.12f,1.41f};
  for (int j=0;j<LEN(phrase);j++) {
    chime(j%2 ? CHIME_FIT : CHIME_READY,.40f,phrase[j],130+j*214);
    cue(FXSetGlass,.20f,phrase[j]*.81f,193+j*214);
  }
}
static void cedar_card(int x,int base,int h,D color) {
  box(x-2,base-h,4,h,color);
  for(int j=0;j<5;j++) {
    int w=(j+2)*h/25,y=base-h+(j*h/7);
    for(int a=0;a<4;a++) {
      int r=1+(w*a)/3;
      box(x-r,y+a*h/16,2*r+1,h/16+1,color);
    }
  }
}
static void window_glow(int x,int y,int scale,D c) {
  box(x-scale,y,scale*2+1,1,c);
  box(x,y-scale,1,scale*2+1,c);
  if (scale>2) box(x-1,y-1,3,3,c);
}
static void rest_view(D now,float dawn) {
  int t=(int)(now%90000)/42;
  int f=fl(dawn*256);
  // Deep blue overhead, violet to peach at the horizon. The crescent
  // slips below the mountains before the new sun breaks the ridge.
  D zen=mix(0x101733,0x5794c9,f),horizon=mix(0x97709b,0xffd991,f);
  for(int y=0;y<=116;y++) {
    D sky=mix(zen,horizon,y*y/54);
    for(int x=0;x<SW;x++) pixels[y][x]=sky;
  }
  for (D i=0;i<56;i++) {
    D r=hash(421+i);
    int x=r%SW,y=(r>>11)%84;
    if (f>190) break;
    window_glow(x,y,(r+t/4)%21==0 ? 2 : 0,mix(WHITE,pixels[y][x],min(256,f+(int)(r&95))));
  }
  int moonX=230+47*dawn,moonY=31+79*dawn;
  int sunY=112-64*dawn;
  for(int i=-15;i<=15;i+=2) for(int j=-15;j<=15;j+=2) {
    int d=i*i+j*j;
    if (d<177 && (i-5)*(i-5)+(j+4)*(j+4)>136)
      box(moonX+i,moonY+j,2,2,mix(0xfff4d3,horizon,f));
    if (d<250) box(104+i,sunY+j,2,2,d<166 ? 0xfff4cf : 0xffc374);
  }
  for(int j=0;j<3;j++) {
    D col=mix((D[]){0x51446c,0x303760,0x1c294c}[j],(D[]){0xb37676,0x687098,0x365776}[j],f);
    for(int x=0;x<SW;x+=4) {
      int y=74+j*13+fl(11*sinf(x*.038f+j)+5*cosf(x*.117f-j)+(int)(noise(x,9,3+j)%4));
      box(x,y,4,117-y,col);
      if (!j && y<64) box(x,y,4,65-y,mix(0x917998,0xffe2b7,f));
      if (j==2 && (x%8)==0) cedar_card(x,y+5,11+noise(x,5,j)%13,col);
    }
  }
  box(0,105,320,49,mix(0x2a3d61,0x5286a2,f));
  for(D j=0;j<99;j++) {
    D a=hash(j+113);
    int x=(a%320+t/(1+(int)(a%3)))%320,y=105+(a>>17)%45;
    box(x,y,3+(a%11),1,mix(0x465181,0x91b6be,f));
  }
  for(int j=0;j<18;j++) {
    int x=moonX+(104-moonX)*f/256;
    int w=2+hash(j+t/4)%16;
    box(x-w+fl(7*sinf(t*.26f+j)),106+j*2,w*2,1,mix(0xbaa1ab,0xffdda0,f));
  }
  D hill=mix(0x111c35,0x1b4c52,f);
  for(int x=0;x<SW;x+=4) {
    int y=124+fl(3*sinf(x*.057f)+5*sinf(x*.022f))-max(0,(x-216)/6);
    box(x,y,4,154-y,hill);
    box(x,y,4,3,mix(0x2c3a56,0x5a894e,f));
  }
  for(int i=0;i<3;i++) {
    cedar_card(22+i*20,131-i*3,114-i*28,hill);
    cedar_card(244+i*31,122-i*2,69+i*19,hill);
  }
  // A gabled cedar cabin on the bluff. The flue and front window
  // dim with the morning. Plume, fire and the visiting moth move apart.
  box(224,77,9,26,0x403244);
  for(int i=0;i<5;i++) {
    int n=(t+i*14)%66;
    box(228+n/5+fl(4*sinf(n*.17f)),72-n,4+n/11,3+n/18,mix(0x9991aa,zen,n*3));
  }
  for(int i=0;i<7;i++) box(183,95+i*5,61,5,lit(mix(0x75403b,0x95513e,f),i%2 ? 200 : 245));
  for(int i=0;i<=9;i++) {
    box(179+3*i,94-i*3,69-6*i,3,mix(0x342239,0x69403b,f));
    box(179+3*i,93-i*3,69-6*i,2,mix(0xa95047,0xe07042,f));
  }
  box(191,107,12,23,0x35243d); box(199,118,2,2,GOLD);
  box(211,102,23,17,INK);
  for (int i=0;i<4;i++) box(213+i%2*10,104+i/2*7,9,6,mix(GOLD,0x90c9c8,f));
  for(int i=0;i<4;i++) {
    int h=8+fl(4*sinf(t*.63f+i*2.65f));
    box(142+i*4,137-h,4,h,i%2 ? GOLD : 0xee7144);
  }
  box(140,136,21,4,0x944538); box(147,132,7,4,WHITE);
  for(int n=0;n<6;n++) {
    int j=(t+n*8)%40;
    box(146+n*2+j/5,129-j,2,2,n%2 ? GOLD : PINK);
  }
  // Folded blanket, scarf and resting head.
  box(55,143,74,7,0x71433a); box(56,140,72,5,0xc0794e);
  box(58,135,23,6,WHITE); box(64,123,18,15,0xdf905b);
  box(62,120,21,7,0x57283a); box(62,125,7,10,0x57283a);
  box(74,131,5,2,INK);
  box(81,128,43,12,0x284361);
  box(83,126+(t/21)%2,33,11,jacket(s.outfit[me],me));
  box(83,126,5,15,outfits[s.outfit[me]].scarf);
  box(112,129,5,8,TEAL);
  for(int j=0;j<11;j++) {
    int x=19+(hash(j+8)%278), y=90+(hash(j+47)%43);
    window_glow(x+fl(5*sinf(t*.03f+j)),y+fl(4*sinf(t*.07f+j)),(t/5+j)%9==1 ? 2 : 0,GOLD);
  }
  int x=119+fl(12*sinf(t*.077f)),y=107+fl(4*cosf(t*.12f));
  box(x-6,y-3-(t/2)%3,5,5,TEAL); box(x+1,y-3-(t/2)%3,5,5,TEAL);
  box(x-2,y-1,4,6,GOLD); box(x-1,y,2,3,WHITE);
}
static void rest_panel(D now) {
  float dawn=dozing ? smooth(limit((now-sleepStart)/1340.f,0,1)) : 0;
  rest_view(now,dawn);
  box(0,154,320,86,0x101b32);
  box(0,154,320,2,0x53627b);
  if (dozing) {
    text(-1,166,GOLD,2,"DAY %d",s.days+1);
    if (harvests || baked) text(-1,190,WHITE,1,"RIPE CROPS %d   FINISHED OVENS %d",harvests,baked);
    else text(-1,190,WHITE,1,"YOUR COT IS STILL SET");
    box(56,209,208,3,0x3c4d68);
    box(56,209,208*dawn,3,TEAL);
    text(-1,222,DIM,1,"A WAKE UP");
  } else {
    text(-1,166,GOLD,2,"REST UNTIL DAWN");
    if (notice[0]) text(-1,188,PINK,1,"%s",notice);
    else {
      const char *cost=s.mode==0 ? "COST 1 FOOD" : "NO FOOD COST";
      if (self()->hp==10) text(-1,188,WHITE,1,"06:30   FULL HEALTH   %s",cost);
      else text(-1,188,WHITE,1,"06:30   HP %d TO %d   %s",self()->hp,min(10,self()->hp+4),cost);
    }
    text(-1,201,DIM,1,"CROPS GROW AND OVENS KEEP BAKING");
    text(-1,222,TEAL,1,"A REST   B STAY AWAKE");
  }
}
