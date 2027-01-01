#pragma once
// A visit to the keeper. It lists the three beacons, what each asks
// for, and the gift waiting once all of them burn.
static void warden_open(void) { openpage(KEEPER_PAGE);cur=0;freeze=1;cue(FXPack,.5f,1,0); }
static void warden_panel(D beat) {
  int land=s.land.style-EMBERFALL,n=wicks_lit();
  if (land<0) { openpage(PLAY);return; }
  D hue=wardens[land].hue;
  bool mine=s.land.gift[me];
  box(0,0,SW,SH,0x091423);
  text(12,10,GOLD,2,"%s",landNames[s.land.style]);
  text(306-6*(int)strlen(wardens[land].landmark),14,hue,1,"%s",wardens[land].landmark);
  box(9,30,302,1,0x36536b);
  plate(9,37,302,73,0x54758a);
  memset(depth,0,sizeof depth);
  for (int y=40;y<106;y++) for (int x=13;x<86;x++) {
    pixels[y][x]=mix(0x14202f,wardens[land].cloth,60+2*(y-40));
    depth[y][x]=12;
  }
  Mob m=*warden_mob();
  Player c={.pos={64,18,64}};
  m.pos=v(61.92f,19.07f,60.36f);
  m.a=PI-.54f+.11f*sinf(beat*.067f);
  warden_model(lens(&c),m,land,beat,true);
  text(94,46,hue,2,"%s",wardens[land].name);
  text(180,50,DIM,1,"%s",wardens[land].role);
  static const char *const words[2][3]={
    {"THE MOUNTAIN IS COLD AT ITS HEART.","ANOTHER FIRE. I CAN FEEL THE HEAT.","HEAR THAT ANVIL? WE WORK AGAIN."},
    {"SOMETHING HUNTS WHERE LIGHT FAILS.","THE WATER REMEMBERS THE LIGHTS.","THE FEN CAN SEE ITS WAY HOME."}};
  text(94,71,WHITE,1,"%s",words[land][n==WICKS ? 2 : n>0]);
  text(94,91,n==WICKS ? TEAL : GOLD,1,"BEACONS %d/3",n);
  static const char *const where[2][WICKS]={
    {"ON THE RIM   CLIMB OR RIDE THE STEAM","DOWN THE WEST TUBE   DO NOT STAND STILL","IN THE LAKE OF FIRE   LADDER THEN JUMP"},
    {"IN THE CROWN   CLIMB THE HOLLOW","UNDER THE EAST WATER   HOLD B TO DIVE","WEST ACROSS THE STUMPS"}};
  for (int i=0;i<WICKS;i++) {
    int y=118+i*23;
    const Offering *o=wick_fee(i);
    bool lit=wick_lit(i);
    int have=self()->inv[o->item];
    box(9,y,302,20,0x12253c);
    box(9,y,3,20,lit ? hue : 0x3b4c61);
    icon(18,y+6,o->item,1);
    text(33,y+2,lit ? hue : WHITE,1,"%s",o->title);
    if (lit) text(282,y+2,hue,1,"LIT");
    else {
      char line[32];
      snprintf(line,sizeof line,"%d/%d %s",min(have,o->count),o->count,names[o->item]);
      text(304-6*(int)strlen(line),y+2,have>=o->count || s.mode==2 ? TEAL : GOLD,1,"%s",line);
    }
    text(33,y+11,DIM,1,"%s",where[land][i]);
  }
  text(-1,190,mine ? hue : n==WICKS ? GOLD : DIM,1,"%s   %s",wardens[land].gift,mine ? "YOURS" : n==WICKS ? "READY" : "LIGHT ALL THREE");
  text(-1,202,WHITE,1,"%s",self()->ttl ? self()->note : wardens[land].power);
  box(0,214,SW,26,0x18314a);
  text(-1,223,TEAL,1,"%s",n==WICKS && !mine ? "A TAKE THE GIFT    B BACK" : "B BACK");
}
static void warden_button(int b) {
  if (b==0 && wicks_lit()==WICKS && !s.land.gift[me]) { sendop(WARDEN_GIFT,0);return; }
  if (b<=6 && b!=2 && b!=3) { openpage(PLAY);freeze=1; }
}
