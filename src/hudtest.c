#define main lumenwild_entry
#include "main.c"
#undef main

static void letter_edges(void) {
  static D expected[SH][SW];
  for(int pass=0;pass<4;pass++) {
    memset(expected,0x37,sizeof expected);
    memset(pixels,0x37,sizeof pixels);
    for(int j=0;j<LEN(letters);j++) {
      int size=pass==0 ? 1 : pass==1 ? 2 : pass==2 ? 3 : 1;
      int x=j%10*31-2,y=j/10*31+5;
      if(pass==3) {
        int edge=j%4;
        x=edge==0 ? -3 : edge==1 ? SW-3 : j/4*14;
        y=edge==2 ? -4 : edge==3 ? SH-4 : j/4*14;
      }
      D ink=hash(j)&0xffffff;
      text(x,y,ink,size,"%c",alphabet[j]);
      for(int r=0;r<7*size;r++) for(int c=0;c<5*size;c++)
        if((unsigned)(y+r)<SH && (unsigned)(x+c)<SW && (letters[j][c/size]>>(r/size)&1))
          expected[y+r][x+c]=ink;
    }
    assert(!memcmp(expected,pixels,sizeof pixels));
  }
  assert(strchr(alphabet,'*') && strchr(alphabet,','));
  static D centered[SH][SW];
  memset(pixels,0,sizeof pixels);
  text(-1,39,GOLD,1,"CUT STONE 15/24");
  memcpy(centered,pixels,sizeof pixels);
  memset(pixels,0,sizeof pixels);
  text(-1,39,GOLD,1,"%s %d/%d",names[BLOCK],15,24);
  assert(!memcmp(centered,pixels,sizeof pixels));
  printf("PASS all %d glyphs at three sizes, four screen edges and centered inventory totals\n",LEN(letters));
}
static void scene(const char *name) {
  paint();
  D sum=digest((U*)pixels,sizeof pixels);
  grab(basepath,name);
  paint();
  assert(!done && digest((U*)pixels,sizeof pixels)==sum);
}
static void preferences(void) {
  char path[650];
  optionspath(path);
  FILE *file=fopen(path,"w");
  assert(file && fputs("0 40 6 7 0 0 8 1 1 0 1 0 1\n",file)>0 && !fclose(file));
  hudStyle=HUD_QUIET;
  prefs(false);
  assert(hudStyle==HUD_FIELD && farclip==40 && sense==6 && sound==7 && music==8);
  assert(manualAim && !toggleSprint && keepRunning && invertLook && frameRate==FPS_HALF);
  returnto=TITLE;
  openpage(OPTIONS);
  cur=13;
  button(14); assert(hudStyle==HUD_QUIET);
  scene("hud-prefs");
  button(1); assert(page==TITLE);
  hudStyle=HUD_FIELD;
  prefs(false); assert(hudStyle==HUD_QUIET);
  openpage(OPTIONS); cur=13;
  button(0); assert(hudStyle==HUD_TEXT);
  button(14); assert(hudStyle==HUD_FIELD);
  button(13); assert(hudStyle==HUD_TEXT);
  button(1); assert(page==TITLE);
  assert(keepRunning && manualAim);
  file=fopen(path,"a");
  assert(file && fputs("123\n",file)>0 && !fclose(file));
  prefs(false); assert(hudStyle==HUD_TEXT);
  hudStyle=HUD_FIELD;
  puts("PASS pre-3.4 preferences, field, quiet and numeric HUD via settings and restart");
}
static void orientation(Player *p) {
  Player pose=*p;
  pose.pos=v(50.5f,17,50.5f);
  for(int i=0;i<4;i++) {
    Place pt={50+(int[]){0,11,0,-11}[i],50+(int[]){-11,0,11,0}[i],TEAL,"TARGET"};
    for(int j=-96;j<=96;j++) {
      pose.yaw=i*PI/2+j*PI/24;
      needle=(RouteArrow){0};
      bearing(&pose,pt);
      assert(needle.active && needle.color==TEAL);
      assert(fabsf(remainderf(needle.angle+j*PI/24,2*PI))<.00001f);
      int pos=dial_position(needle.angle);
      assert(pos>=112 && pos<=208);
      if (abs(j)<12) assert(pos==160-4*j);
      compass(&pose);
    }
  }
  s.tick=0; assert(dial_minutes()==360);
  s.tick=DAY/4; assert(dial_minutes()==720);
  s.far.rules=LONG_DAYS; assert(dial_minutes()==540);
  s.tick=DAY*3/2; assert(dial_minutes()==0);
  s.far.rules=0;
  puts("PASS 772 bearings across north, south and the yaw wrap, local midnight and long days");
}
static void layouts(void) {
  Player *p=self();
  p->pitch=.08f; p->yaw=.29f; p->ttl=0; p->hurt=0;
  orientation(p);
  s.tick=2100;
  tracking=TRACK_PLACE+WEST_TOWN;
  scene("hud-day");
  assert(needle.active && needle.line[0]);
  tracking=0;
  scene("hud-clear");
  assert(!needle.active && !*needle.line);
  hudStyle=HUD_QUIET;
  assert(hud_busy(p,-1));
  s.tick+=89; assert(hud_busy(p,-1));
  s.tick++; assert(!hud_busy(p,-1));
  scene("hud-quiet");
  p->slot=1;
  assert(hud_busy(p,-1));
  s.tick+=91;
  assert(!hud_busy(p,-1));
  p->hp=7;
  assert(hud_busy(p,-1));
  s.tick+=93;
  assert(hud_busy(p,1));
  s.tick+=93; assert(!hud_busy(p,-1));
  p->food=1;
  s.mode=0;
  assert(hud_busy(p,-1));
  s.tick+=95;
  assert(hud_busy(p,-1));
  p->slot=3;
  s.tick=rain_start()+390;
  s.impact[me]=(Impact){.cause=FALL,.pain=3,.hurtTick=s.tick-6};
  s.hunt.won=15;
  s.hunt.relic[me].briar=523;
  s.hunt.relic[me].off=1<<ECHO;
  s.journey.charm[me].equipped=STAR_ROD;
  scene("hud-hurt");
  hudStyle=HUD_TEXT; s.mode=3; s.tick=DAY*3-190;
  showfps=1; fps=55;
  p->slot=7;
  s.anglers[me].airUsed=150;
  sprintOn=true;
  scene("hud-night");
  p->food=7; p->hp=10;
  s.anglers[me].airUsed=0;
  tracking=TRACK_PLACE+CAVES;
  scene("hud-text");
  s.tick=rain_start()+500;
  hudStyle=HUD_FIELD; tracking=0;
  s.mode=2; p->pos.y=28; p->pitch=-.42f;
  p->slot=6;
  sprintOn=false; showfps=0; third=1;
  builder.on=true;
  scene("hud-build");
  builder.on=false;
  p->inv[BEAN]=999;
  p->belt[1]=BEAN; p->belt[2]=FRUIT; p->belt[3]=STEPS;
  p->belt[5]=BUSH; p->belt[6]=GLASS; p->belt[7]=FOOD; p->slot=1;
  s.tick=7600; s.mode=0;
  scene("hud-bait");
  for(int j=1;j<ITEMS;j++) {
    p->slot=j%8; p->belt[p->slot]=j;
    p->inv[j]=j%2 ? 999 : 0;
    draw_belt(p);
  }
  puts("PASS independent HUD, all item icons, damage, buckle, sprint, dive, bait, builder, 90-tick timeout and instant wake");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  strcpy(basepath,argv[1]); textures(); letter_edges(); front(); preferences(); new_mode(0);
  layouts();
  return 0;
}
