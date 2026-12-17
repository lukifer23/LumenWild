#pragma once
// Log pages are local. Only equipping bait and moving a fish need a
// command. Remember the original glass and occupant while a guest reads.
typedef struct {
  int from,row,target,tank,old;
  bool zoom,tips;
} TidePage;
static TidePage tide;
static int log_length(void) { return LOCAL_FISH+(s.far.layout ? SHORES : 0); }
static int log_kind(int row) {
  return row<LOCAL_FISH ? row : LOCAL_FISH+coast_kind(s.far.layout,row-LOCAL_FISH);
}
static void tide_open(int kind,int k) {
  int old=k<0 ? -1 : tank_fish(k);
  tide=(TidePage){page,cur,selectedPlace,k,old,chartZoom,false};
  if (k>=0) {
    kind=old;
    for(int i=0;i<log_length();i++) {
      int n=log_kind(i);
      if (n!=old && basket(&s,me,n)) { kind=n; break; }
    }
  }
  openpage(TIDE_LOG);
  for(int i=0;i<log_length();i++) if (log_kind(i)==kind) cur=i;
  cue(FXWater,.4f,1.19f,0);
  cue(k<0 ? FXTurn : FXSetGlass,.48f,1.3f,71);
  freeze=1;
}
static void tide_close(bool resume) {
  int dest=resume ? PLAY : tide.from;
  openpage(dest);
  if (dest==MAP) { selectedPlace=tide.target; chartZoom=tide.zoom; }
  if (dest!=PLAY) cur=tide.row;
  freeze=1;
}
static void tide_equip(void) {
  if (s.anglers[me].timer) { warn("REEL IN FIRST"); return; }
  if (!stocked(BEAN) && s.mode!=2) { warn("CRAFT FOUR SEEDS FROM A BERRY"); return; }
  Player *p=self();
  int seat=-1;
  for (int j=0;j<8;j++) {
    int n=(j+p->slot)%8;
    if (p->belt[n]==BEAN) { seat=n; break; }
  }
  tide_close(true);
  if (seat<0) sendop(EQUIP,BEAN);
  else if (client || listenfd>=0) next.slot=seat;
  else { p->slot=seat; dirty=true; }
  cue(FXPack,.47f,1.19f,0);
}
static bool stale_tank(void) {
  int k=tide.tank;
  Hit h=aim(self());
  return h.k!=k || !can_tend(self(),h) || tank_fish(k)!=tide.old;
}
static void tank_transfer(int kind) {
  if (stale_tank()) { warn("TANK CHANGED   B BACK AND AIM AGAIN"); return; }
  if (kind==tide.old) { warn(kind<0 ? "TANK IS EMPTY" : "ALREADY ON DISPLAY"); return; }
  if (kind>=0 && !basket(&s,me,kind)) { warn("NONE IN BASKET   PICK A FISH YOU HAVE"); return; }
  if (kind<0 && s.anglers[me].fish>=99) { warn("BASKET FULL   A TO SWAP"); return; }
  int request=tank_request(tide.tank,tide.old,kind);
  tide_close(true);
  sendop(TEND_TANK,request);
  cue(FXWater,.53f,kind<0 ? .89f : 1.27f,0);
  cue(FXSetGlass,.47f,1.24f,104);
}
static bool tide_button(int b) {
  if (page==TIDE_LOG) {
    if (s.loss || down(me)) { tide_close(true); return true; }
    if (b==6 || b==4 || (b==1 && !tide.tips)) { tide_close(b==6); return true; }
    notice[0]=0;
    if(b==8 && !tide.tips && tide.tank<0 && (s.lagoon || s.far.layout)) {
      int key=s.reef.lead[me].child;
      if(key) open_covelog(family_of(key),child_no(key));
      else if(shell_route(tracking)) open_covelog(family_route(tracking),tracked_shell(tracking));
      else open_covelog(cove_number(self()->pos),-1);
    } else if (b==3 || b==1) {
      tide.tips=!tide.tips;
      cue(FXTurn,.47f,.99f,0);
    } else if (tide.tips) return true;
    else if (b==9 || b==10 || (b>=11 && b<=14)) {
      int delta=b==9 || b==11 || b==13 ? -1 : 1;
      cur=(cur+delta+log_length())%log_length();
      cue(FXClick,.48f,1+.04f*cur,0);
    } else if (tide.tank>=0 && (b==0 || b==2)) tank_transfer(b ? -1 : log_kind(cur));
    else if (b==0) tide_equip();
    else if (b==2) {
      int kind=log_kind(cur);
      if (!fishing_spot(kind).name) warn("NO OPEN WATER FOR THIS SPECIES");
      else {
        int route=TRACK_PLACE+FISH_ROUTE+kind;
        tracking=tracking==route ? 0 : route;
        tide_close(true);
        cue(FXChink,.45f,tracking ? 1.26f : .89f,0);
      }
    }
    return true;
  }
  if (training || sky.active || s.loss || down(me) || aloft(me)) return false;
  if (page==PAUSED && b==4) {
    int kind=tracking-TRACK_PLACE-FISH_ROUTE;
    if (!fish_on_chart(&s,kind)) kind=water_kind(fl(self()->pos.x),fl(self()->pos.z),sun()<.36f);
    tide_open(kind,-1);
    return true;
  }
  if (page==MAP && cur==0 && b==3 && !marking && !mineMap &&
      (selectedPlace==PIER || (selectedPlace>=FISH_ROUTE && selectedPlace<HERD_ROUTE))) {
    tide_open(selectedPlace==PIER ? SUNFIN : selectedPlace-FISH_ROUTE,-1);
    return true;
  }
  return false;
}
// The portrait moves against an underwater window. Clip model depth to
// the inside of the frame, so a long eel cannot draw over the field notes.
static void tide_window(int kind,float beat) {
  Fish f=shoal[kind];
  D surface=kind==MOON_EEL ? 0x584699 : mix(0x18959f,f.mark,43);
  plate(10,35,164,110,0x568599);
  memset(depth,0,sizeof depth);
  for (int y=38;y<=141;y++) {
    int light=(142-y)*2;
    D water=mix(0x08284a,surface,light);
    for(int x=13;x<171;x++) {
      int stripe=(x+(y-38)/3)%55;
      pixels[y][x]=stripe<11 || stripe==16 ? mix(water,WHITE,light/10) : water;
      depth[y][x]=20;
    }
  }
  for (int i=0;i<21;i++) {
    D o=hash(i+34+kind);
    int x=13+i*7,y=127+o%11;
    box(x,y,9,142-y,i&1 ? 0x12455a : 0x145364);
    box(x,y,9,2,i&1 ? 0x1e6273 : 0x1d7881);
    if(i<3 || i>17) for(int j=0;j<4;j++) {
      int u=x+3+2*sinf(.063f*beat+i+.6f*j);
      box(u,y-6*(j+1),3,7,0x13938a);
      box(u+(j%2 ? 1 : -1),y-6*(j+1),4,3,0x4ec198);
    }
  }
  for(int n=1;n<=13;n++) {
    int x=20+hash(n)%141+2*sinf(beat*.057f+n);
    int y=40+(int)fmodf(93*(n+1)-fmodf(beat*(.37f+.04f*(n%4)),93),93);
    box(x,y,2,2,0x8acfd7);
    if(n&1) box(x+1,y+1,1,1,0x236a89);
  }
  Lens l={.right={1,0,0},.up={0,1,0},.forward={0,0,-1}};
  float z=2.18f,scale=z/195;
  bool ray=f.shape==RAY_FISH;
  V q=v((-68+4*sinf(beat*.041f))*scale,(30+3*sinf(beat*.087f))*scale,-z);
  Joint fish=upright(q,(ray ? PI+.25f : 2.11f)+.18f*sinf(beat*.035f));
  fish=pivot(fish,0,0,0,(ray ? -.85f : -.09f)+.08f*sinf(beat*.061f));
  float save=focal;
  set_projection(195);
  specimen(l,fish,kind,.223f*beat,ray ? 1.08f : 1.43f,true);
  set_projection(save);
}
static void tide_index(void) {
  int n=log_length();
  for(int i=0;i<n;i++) {
    int kind=log_kind(i),x=92+(i-n/2)*22+(n%2 ? 0 : 11);
    bool kept=basket(&s,me,kind)>0;
    D tone=s.tides.best[kind] || kept ? shoal[kind].scales : 0x476888;
    if (cur==i) {
      box(x-10,149,21,18,0x2c485f);
      box(x-9,166,19,2,GOLD);
    }
    box(x-6,155,13,6,tone);
    box(x-3,154,6,8,tone);
    box(x-7,156,15,4,tone);
    box(x-8,154,2,8,tone);
    box(x+4,156,2,2,INK);
    if (kept) box(x-1,162,3,2,TEAL);
    if (s.tides.gold&(1<<kind)) box(x,151,3,2,GOLD);
  }
}
static void tide_tips(void) {
  int kinds=tide_count(&s);
  text(12,10,GOLD,2,"FISHING");
  text(192,14,TEAL,1,"TIDE LOG   %d / %d",kinds,log_length());
  box(10,30,300,1,0x365872);
  text(15,40,WHITE,1,"EQUIP SEEDS   L2 ON WATER TWO BLOCKS DEEP");
  text(15,53,WHITE,1,"WAIT FOR A BITE   TAP L2 WHILE THE BAR MOVES");
  text(15,66,GOLD,1,"GOLD   BIGGER FISH AND DOUBLE POINTS");
  plate(10,79,300,69,0x53738d);
  static const char *perks[]={"GOLD CORK   WIDER BONUS","REUSABLE LURE   KEEP YOUR SEEDS",
      "MARINER COAT   X PACK   X GEAR   Y","BRASS SUN ON YOUR MARINER HAT"};
  for(int i=0;i<4;i++) {
    int need=i==3 ? 7 : i+2;
    int y=87+i*15;
    text(19,y,kinds>=need ? GOLD : DIM,1,"%d",need);
    text(34,y,kinds>=need ? TEAL : WHITE,1,"%s",need>log_length() ? "EXPAND A COPY TO FIND 3 MORE KINDS" : perks[i]);
    if (kinds>=need) text(282,y,GOLD,1,"ON");
  }
  text(15,158,TEAL,1,"AQUARIUM   PUT GLASS ON A LANTERN");
  text(15,171,WHITE,1,"Y AT GLASS   A DISPLAY OR SWAP   X TAKE");
  text(15,184,WHITE,1,"HOLD UP TO 16 FISH IN SEPARATE TANKS");
  text(15,199,DIM,1,"SEEDS AT OVEN   L2 FISH AND PLANK FOR PIES");
  text(-1,222,GOLD,1,"B OR Y   BACK TO YOUR CATCHES");
}
static void tide_panel(float beat) {
  box(0,0,SW,SH,0x091528);
  if (tide.tips) { tide_tips(); return; }
  int kind=log_kind(cur);
  Fish f=shoal[kind];
  bool tank=tide.tank>=0,gold=(s.tides.gold&(1<<kind))!=0;
  text(12,10,GOLD,2,"%s",tank ? "AQUARIUM" : "TIDE LOG");
  text(132,14,TEAL,1,"LOGGED %d/%d",tide_count(&s),log_length());
  text(222,14,WHITE,1,"BASKET %d/99",s.anglers[me].fish);
  box(10,30,300,1,0x365872);
  tide_window(kind,beat);
  tide_index();
  text(184,41,f.scales,2,"%s",f.name);
  text(184,65,DIM,1,"LENGTH   %d-%d CM",f.small,f.large);
  if (s.tides.best[kind]) text(184,83,WHITE,1,"BEST     %d CM",s.tides.best[kind]);
  else text(184,83,DIM,1,"NO RECORD YET");
  text(184,97,WHITE,1,"LANDED   %d",s.tides.landed[kind]);
  text(184,111,TEAL,1,"IN BAG   %d",basket(&s,me,kind));
  text(184,125,gold ? GOLD : DIM,1,"GOLD     %s",gold ? "EARNED" : "-");
  Creel *bag=&s.tides.bag[me];
  if ((bag->recent&~LAND_GOLD)==kind+1)
    text(184,139,(bag->recent&LAND_GOLD) ? GOLD : TEAL,1,"MY LAST  %d CM",bag->length);
  text(185,156,DIM,1,"<  PICK   %d / %d  >",cur+1,log_length());
  plate(10,173,300,33,0x365972);
  if (tank) {
    text(-1,179,TEAL,1,"ON DISPLAY   %s",tide.old<0 ? "EMPTY" : shoal[tide.old].name);
    if (stale_tank()) text(-1,192,PINK,1,"TANK CHANGED   B BACK AND AIM AGAIN");
    else if (notice[0]) text(-1,192,PINK,1,"%s",notice);
    else text(-1,192,WHITE,1,"COPYING THE TANK LEAVES THE FISH HERE");
  } else {
    const char *home[]={"MIDDLE   X59 TO 69","WEST   X58 OR LESS","EAST   X70 OR MORE","ANY HOME WATER"};
    text(-1,179,in_season(kind) ? TEAL : GOLD,1,"%s   %s",
         kind<LOCAL_FISH ? home[kind] : coasts[kind-LOCAL_FISH].name,
         kind>=LOCAL_FISH ? "DAY OR NIGHT" : kind==MOON_EEL ? "NIGHT" : "DAYLIGHT");
    Place pt=fishing_spot(kind);
    if (notice[0]) text(-1,192,PINK,1,"%s",notice);
    else if (!pt.name) text(-1,192,PINK,1,"NO DEEP OPEN WATER");
    else text(-1,192,WHITE,1,"%s   X%d Z%d",
         kind>=LOCAL_FISH ? "TAKE THE FERRY   CAST OFF THE PIER" :
         s.lagoon ? "CAST FROM SUNFIN PIER" : "HOME ISLAND",pt.x,pt.z);
  }
  if (tank) text(-1,220,WHITE,1,"A %s    X TAKE    Y TIPS    B BACK",tide.old<0 ? "DISPLAY" : "SWAP");
  else if(s.lagoon || s.far.layout) text(-1,220,WHITE,1,"A BAIT  X %s  Y TIPS  SEL+R1 COVE LOG  B BACK",
            tracking==TRACK_PLACE+FISH_ROUTE+kind ? "UNTRACK" : "TRACK");
  else text(-1,220,WHITE,1,"A EQUIP SEEDS   X %s   Y TIPS   B BACK",
            tracking==TRACK_PLACE+FISH_ROUTE+kind ? "UNTRACK" : "TRACK");
}
