#pragma once
// What lives in the dark, how to beat it, and what its parts are for.
static const struct { const char *name,*sign,*counter,*perk; D hue; } darkPages[]={
  {"BURROWER","MINES BELOW Y14   CLAWS RISE IN THE DIRT","SIDESTEP ITS JUMP THEN STRIKE   PLANKS STOP IT","5 CLAWS    STONE BREAKS FASTER",0xe0a060},
  {"SPITTER","AFTER DARK   ITS THROAT FILLS WITH LIGHT","TAKE COVER OR TAP B TO SEND IT BACK","5 GLANDS   SPIT HURTS LESS",0x9fe052},
  {"BRUTE","AFTER DARK   RAISES A STONE FIST","HIT ITS GLOWING BACK OR WAIT FOR THE SWING","5 PLATES   HEAVY BLOWS HURT LESS",0xff8295},
  {"RAMMER","COMES WITH NIGHT RAIDS   LOWERS ITS HORNS","STEP ASIDE   STRIKE WHILE IT IS STUNNED","",0xffb04a}
};
enum { BOOK_PAGES=4 };
static bool dark_owner(void) { return !client && (s.mode==0 || s.mode==3); }
static void night_panel(D now) {
  float time=(now%60000)*.03f;
  box(0,0,SW,SH,0x091423);
  text(12,9,GOLD,2,"NIGHT BOOK");
  text(267,13,DIM,1,"B BACK");
  for(int i=0;i<BOOK_PAGES;i++) {
    int left=8+i*77;
    bool pick=i==cur;
    D hue=darkPages[i].hue;
    panel(left,32,73,104);
    for(int y=34;y<118;y++) for(int x=left+2;x<left+71;x++) {
      int a=x-left-36,b=y-78;
      pixels[y][x]=mix(0x0a1429,hue,max(4,(pick ? 70 : 34)-(a*a+b*b)/40));
      depth[y][x]=100;
    }
    float range=i==2 ? 4.8f : i==3 ? 7.3f : 3.7f,side=(left+36-160)/(float)focal*range;
    Lens l={v(0,0,0),v(1,0,0),v(0,1,0),v(0,0,-1),NULL};
    // The guardian's own slot never holds a breed, so its phase is at rest.
    Mob m={.pos=v(side,(i==2 ? -.42f : .02f),-range),.a=PI-.4f+(pick ? .6f*sinf(time*.03f) : 0),.kind=2,.hp=3};
    if(i==0) burrower(l,m,GUARDIAN,0);
    else if(i==1) { m.pos.y=-.12f;spitter(l,m,GUARDIAN,0); }
    else if(i==2) brute(l,m,GUARDIAN,0);
    else { m.pos.y=-.5f;m.a=PI-.2f+(pick ? .35f*sinf(time*.03f) : 0);rammer(l,m,GUARDIAN,0); }
    int n=i<3 ? s.wild.trophy[me][i] : 0;
    text(left+37-3*(int)strlen(darkPages[i].name),122,pick ? GOLD : WHITE,1,"%s",darkPages[i].name);
    if(i<3) for(int j=0;j<TROPHIES;j++) box(left+13+j*10,116,7,3,j<n ? hue : 0x25384d);
    if(pick) box(left,134,73,2,hue);
  }
  text(-1,144,WHITE,1,"%s",darkPages[cur].sign);
  text(-1,157,TEAL,1,"%s",darkPages[cur].counter);
  if(cur==3) text(-1,170,s.raid.held ? GOLD : DIM,1,"RAIDS HELD   %d",s.raid.held);
  else text(-1,170,s.wild.trophy[me][cur]>=TROPHIES ? GOLD : DIM,1,"%s   %d/%d",darkPages[cur].perk,min(TROPHIES,s.wild.trophy[me][cur]),TROPHIES);
  box(0,184,SW,56,0x112941);
  if(s.mode==1 || s.mode==2) text(-1,198,DIM,1,"THESE CREATURES STAY OUT OF PEACEFUL WORLDS");
  else if(cur==3) {
    static const struct { int at;const char *gain; } steps[]={{HELD_GATE,"THE CRUSHER GATE PLAN"},{HELD_TEMPER,"TRAPS THAT HIT HARDER"},{HELD_EMBERS,"FIRES THAT BURN STRONGER"},{HELD_GOLD,"A GOLDEN FLAME"}};
    int j=0;
    while(j<4 && s.raid.held>=steps[j].at) j++;
    text(-1,191,GOLD,1,"%s",s.raid.ready ? "BUILD A WATCHFIRE   START THEN L2   DEFENSE" : "THIS ISLAND HAS NO RAIDS YET");
    if(!s.raid.ready) text(-1,206,WHITE,1,"COPY IT FROM WORLD SELECT TO ADD THEM");
    else if(j<4) text(-1,206,WHITE,1,"HOLD %d TO EARN %s",steps[j].at,steps[j].gain);
    else text(-1,206,WHITE,1,"BROKEN WALLS ALWAYS MEND AFTER A RAID");
  } else if(!s.wild.rules) {
    text(-1,191,GOLD,1,"THIS ISLAND KEEPS ITS ORIGINAL NIGHTS");
    text(-1,206,WHITE,1,"COPY IT FROM WORLD SELECT TO ADD THEM");
  } else {
    bool on=s.wild.rules&DARK_WILDS,nights=s.wild.rules&DARK_NIGHTS;
    harbor_button(14,190,"X",on ? "DARK CREATURES  ON" : "DARK CREATURES  OFF",on ? TEAL : GOLD);
    if(s.won) harbor_button(166,190,"Y",nights ? "DANGER NIGHTS  ON" : "DANGER NIGHTS  OFF",nights ? PINK : TEAL);
    else text(170,192,DIM,1,"RESTORE DAWN FOR MORE");
    text(-1,207,WHITE,1,"%s",client ? "THE HOST CHOOSES" : s.won ? nights ? "SPIRITS HUNT AGAIN AFTER DARK" : "NIGHTS ARE SAFE SINCE DAWN WAS RESTORED" : "NEW KINDS ARRIVE OVER THE FIRST WEEK");
  }
  text(-1,224,TEAL,1,"LEFT RIGHT CHOOSE    B BACK");
}
static void night_button(int b) {
  if(b==1 || b==6 || b==4) { openpage(PAUSED);cur=min(campRow,entries()-1);freeze=1;return; }
  if(b==13 || b==14 || b==9 || b==10) { cur=(cur+(b==13 || b==9 ? BOOK_PAGES-1 : 1))%BOOK_PAGES;cue(FXClick,.38f,1,0);return; }
  if(!dark_owner() || !s.wild.rules) return;
  if(b==2) s.wild.rules^=DARK_WILDS;
  else if(b==3 && s.won) s.wild.rules^=DARK_NIGHTS;
  else return;
  dirty=true;
  cue(FXPack,.42f,1,0);
}
