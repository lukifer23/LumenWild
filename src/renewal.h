#pragma once
// Select opens this survey from Copy World. Browsing reads a disposable
// snapshot. A second survey under both file locks decides publication.
static struct {
  TrailSurvey survey;
  D shown,choices;
  D map[2][HOME_SIDE][HOME_SIDE];
} renewal;
static int trail_total(D projects) {
  int n=0;
  for(;projects;projects>>=1) n+=projects&1;
  return n;
}
static bool line_choice(void) {
  return !has_line(&info) && (info.crit[WEST_MOTH].kind==MOTH || (copyTrails&ADD_ROOSTS));
}
static bool hall_choice(void) {
  return !has_halls(&info) && (info.crit[WEST_MOTH].kind==MOTH || (copyTrails&ADD_ROOSTS));
}
static bool under_choice(void) {
  return !info.under.built && (info.crit[WEST_MOTH].kind==MOTH || (copyTrails&ADD_ROOSTS));
}
static void examine_island(void) {
  char path[680];
  State t;
  snprintf(path,sizeof path,"%s/isle%d.lw%s",basepath,slot,save_suffix(occupied));
  Head h;
  int ok=loadfile(path,&t);
  memcpy(&h,packet,sizeof h);
  if(ok!=1 || h.sum!=preview_sum) { warn("SOURCE CHANGED - SELECT AGAIN");return; }
  survey_map(&t,renewal.map[0],1);
  D possible=available_trails(&t);
  renewal.survey=(TrailSurvey){0};
  const char *err=restore_trails(&t,work,possible,&renewal.survey);
  if(err && !renewal.survey.blocked) { warn(err);return; }
  survey_map(&t,renewal.map[1],1);
  renewal.choices=possible&~renewal.survey.blocked;
  renewal.shown=copyTrails&renewal.choices;
  openpage(NEW_TRAILS);
  D first=renewal.choices ? renewal.choices : possible;
  while(cur<TRAIL_COUNT && !(first&(1u<<cur))) cur++;
}
static void trails_button(int b) {
  if(b==1 || b==4) { openpage(COPY_SLOT);return; }
  if(b==6 || (!b && cur==TRAIL_COUNT)) {
    copyTrails=renewal.shown;
    if(!line_choice()) copyLine=false;
    if(!hall_choice()) copyHalls=false;
    if(!under_choice()) copyUnder=false;
    openpage(COPY_SLOT);
    cue(FXPack,.45f,1.1f,0);
    return;
  }
  if(b==11 || b==12) cur=(cur+(b==11 ? TRAIL_COUNT : 1))%(TRAIL_COUNT+1);
  else if(b==2) renewal.shown=renewal.shown==renewal.choices ? 0 : renewal.choices;
  else if(b==0 || b==13 || b==14) {
    D bit=1u<<cur;
    if(!(bit&renewal.choices)) return;
    if(!b) renewal.shown^=bit;
    else if (b==13) renewal.shown&=~bit;
    else renewal.shown|=bit;
  } else return;
  cue(FXTurn,.36f,1.03f,0);
}
static void project_pin(int x,int z,D c) {
  x+=12;z+=48;
  box(x-4,z-4,9,8,INK);
  box(x-3,z-3,7,6,c);
  box(x-1,z-1,3,2,INK);
  box(x-1,z+4,3,2,INK);
  box(x,z+3,1,2,c);
}
static void trails_panel(void) {
  static const char *project[]={"VILLAGES","GLOWDEEP","LAGOON","GROVE","STAR COURTS"};
  static const char *about[]={
    "HELP FOUR NEIGHBORS AND LEARN TO COOK",
    "EXPLORE THE MINE AND BEFRIEND TWO MOTHS",
    "FISH OFF THE PIER AND DIVE FOR JADE",
    "FEED FERN AND FIND A HIDDEN COPPER CACHE",
    "FOUR GUARDIANS AND LOST PARCELS FOR PIP",
    "REVIEW YOUR CHOICES BEFORE COPYING"
  };
  static const int item[]={OVEN,STAR,SEA,RIPE,RELIC};
  D selected=1u<<cur;
  D errors=renewal.survey.blocked;
  box(0,0,SW,SH,0x0b1526);
  text(10,10,GOLD,2,"NEW TRAILS");
  text(173,14,TEAL,1,"FOR SLOT %02d   %d TO ADD",destination,trail_total(renewal.shown));
  box(10,30,300,1,0x3b5771);
  text(12,36,DIM,1,"HOME ISLAND");
  text(153,36,DIM,1,"KEEP YOUR BUILDS AND GEAR");
  panel(9,45,134,134);
  for(int z=0;z<HOME_SIDE;z++) for(int x=0;x<HOME_SIDE;x++) {
    bool use=renewal.survey.layer[x+z*HOME_SIDE]&renewal.shown;
    pixels[48+z][12+x]=renewal.map[use][z][x];
  }
  D pin=(selected&errors) ? PINK : (selected&renewal.shown) ? GOLD : WHITE;
  if(cur<TRAIL_COUNT && renewal.survey.issue[cur].reason && renewal.survey.issue[cur].cell>=0) {
    int k=renewal.survey.issue[cur].cell;
    project_pin(k%HOME_SIDE,k/HOME_SIDE%HOME_SIDE,pin);
  } else if(selected==ADD_TOWNS) { project_pin(43,64,pin);project_pin(85,64,pin); }
  else if(selected==ADD_ROOSTS) project_pin(MOUTH,59,pin);
  else if(selected==ADD_LAGOON) project_pin(64,82,pin);
  else if(selected==ADD_GROVE) project_pin(GROVE_X,TRAIL_HEAD,pin);
  else if(selected==ADD_COURTS) for(int i=0;i<4;i++) project_pin(px[i],pz[i],pin);
  for(int i=0;i<=TRAIL_COUNT;i++) {
    int y=45+i*23;
    D bit=1u<<i;
    bool chosen=cur==i,available=renewal.choices&bit,add=renewal.shown&bit;
    D color=i==TRAIL_COUNT || add ? TEAL : bit&errors ? PINK : available ? WHITE : DIM;
    box(150,y,160,20,chosen ? 0x25455a : 0x12253c);
    if(chosen) box(150,y,3,20,color);
    if(i==TRAIL_COUNT) {
      text(158,y+6,chosen ? GOLD : WHITE,1,"APPLY TO COPY");
      text(269,y+6,TEAL,1,"START");
    } else {
      icon(158,y+6,item[i],1);
      text(172,y+6,chosen ? GOLD : WHITE,1,"%s",project[i]);
      const char *label=bit&errors ? "BLOCKED" : add ? "ADD" : available ? "SKIP" : "HERE";
      text(303-6*strlen(label),y+6,color,1,"%s",label);
    }
  }
  if(cur<TRAIL_COUNT && (selected&errors)) {
    const char *why=renewal.survey.issue[cur].reason;
    int k=renewal.survey.issue[cur].cell;
    if(k>=0) text(-1,189,PINK,1,"%s AT X%d Y%d Z%d   AREA KEPT",why,k%128,k/HOME_AREA,k/128%128);
    else text(-1,189,PINK,1,"%s   AREA KEPT",why);
  } else text(-1,189,WHITE,1,"%s",about[cur]);
  box(0,205,SW,35,0x112941);
  text(-1,211,TEAL,1,"%s",!renewal.choices ? "NO SAFE ADDITIONS   ORIGINAL UNCHANGED" :
       renewal.shown==renewal.choices ? "X CLEAR ALL   START APPLY   B CANCEL" :
       "X ADD ALL CLEAR AREAS   START APPLY   B CANCEL");
  text(-1,225,WHITE,1,"UP DOWN REVIEW    A CHOOSE    SOURCE %02d KEPT",slot);
}
static bool dark_choice(void) { return !info.wild.rules && (info.mode==0 || info.mode==3); }
static bool raid_choice(void) { return !info.raid.ready; }
static bool extras_choice(void) { return dark_choice() || under_choice() || raid_choice(); }
static const char *extras_line(void) {
  static const char *const words[]={"ADD CREATURES, UNDERWAY OR RAIDS","ADDS DARK CREATURES","ADDS THE UNDERWAY","ADDS DARK CREATURES + UNDERWAY",
    "ADDS NIGHT RAIDS","ADDS DARK CREATURES + RAIDS","ADDS THE UNDERWAY + RAIDS","ADDS CREATURES + UNDERWAY + RAIDS"};
  return words[copyDark+2*copyUnder+4*copyRaids];
}
// Start steps through every mix this island can still take.
static void copy_extras(void) {
  static const U order[]={0,1,3,2,4,5,7,6};
  int can=dark_choice()+2*under_choice()+4*raid_choice(),i=0;
  while(order[i]!=copyDark+2*copyUnder+4*copyRaids) i++;
  do i=(i+1)%8; while(order[i]&~can);
  copyDark=order[i]&1;copyUnder=(order[i]&2)!=0;copyRaids=(order[i]&4)!=0;
}
static void copy_panel(void) {
  bool free=empty_slot(basepath,destination);
  D choices=available_trails(&info);
  bool extra=!info.far.layout || !info.cloud.site[0];
  box(0,0,SW,SH,0x0b1526);
  text(11,10,GOLD,2,"COPY WORLD");
  text(170,14,TEAL,1,"ORIGINAL STAYS IN %02d",slot);
  box(10,30,300,1,0x3b5771);
  text(12,37,WHITE,1,"%s",*info.name ? info.name : home_name(&info));
  text(154,37,occupied==PRIMARY ? DIM : PINK,1,"%02d %s    DAY %d",slot,slot_state(),min(info.days,99999)+1);
  panel(9,49,134,134);
  for(int y=0;y<128;y++) memcpy(&pixels[y+52][12],slotMap[y],sizeof slotMap[y]);
  if(info.far.layout && !info.hollow.built)
    harbor_button(10,189,"L2",copyHollows ? "ADD HOLLOWS   ON" : "ADD HOLLOWS  OFF",copyHollows ? TEAL : GOLD);
  else if(info.hollow.built || (copyLayout && !info.far.layout)) text(12,191,TEAL,1,"HOLLOWS INCLUDED");
  else text(12,190,DIM,1,"SOURCE   %s",modes[info.mode]);
  box(150,49,160,34,0x25455a);
  box(150,49,3,34,free ? TEAL : PINK);
  text(159,55,GOLD,1,"COPY TO SLOT");
  text(260,55,WHITE,1,"< %02d >",destination);
  text(159,69,free ? TEAL : PINK,1,"%s",free ? "EMPTY   L1 R1 SKIP 9" : "PROTECTED   CHOOSE EMPTY");
  if(extra) {
    harbor_button(153,91,"X",info.far.layout ? "SKY PORTS" : "WORLD SIZE",GOLD);
    text(156,108,copyLayout ? TEAL : DIM,1,"%s",copyLayout==COPY_PORTS ? "ADD THREE SKY PORTS" :
         copyLayout ? isles[copyLayout-1] : info.far.layout ? "KEEP CURRENT SHORES" : "KEEP 128 X 128");
  } else {
    text(156,93,WHITE,1,"256 X 256   SKY PORTS");
    text(156,108,DIM,1,"%s",isles[info.far.layout-1]);
  }
  if(choices) {
    harbor_button(153,125,"SELECT","NEW TRAILS",TEAL);
    if(copyTrails) text(156,142,TEAL,1,"ADD %d %s",trail_total(copyTrails),trail_total(copyTrails)==1 ? "AREA" : "AREAS");
    else text(156,142,DIM,1,"KEEP ORIGINAL LANDMARKS");
  } else {
    text(156,127,WHITE,1,"BRING THE WHOLE CREW");
    text(156,142,DIM,1,"PACKS AND VAULT INCLUDED");
  }
  if(line_choice()) {
    harbor_button(153,158,"Y","LANTERN LINE",GOLD);
    text(156,175,copyLine ? TEAL : DIM,1,"%s",copyLine ? "ADD MINE RAILWAY" : "LEAVE MINE AS IS");
  } else if(has_line(&info)) {
    text(156,160,WHITE,1,"LANTERN LINE");
    text(156,175,DIM,1,"RAILWAY INCLUDED");
  } else if(choices&ADD_ROOSTS) {
    text(156,160,WHITE,1,"LANTERN LINE");
    text(156,175,DIM,1,"ADD GLOWDEEP FIRST");
  }
  if(hall_choice()) {
    harbor_button(153,187,"R2",copyHalls ? "PRISM VAULTS  ON" : "PRISM VAULTS  OFF",copyHalls ? TEAL : GOLD);
  } else if(has_halls(&info)) text(156,191,TEAL,1,"PRISM VAULTS INCLUDED");
  box(0,205,SW,35,0x112941);
  if(notice[0]) text(-1,211,PINK,1,"%s",notice);
  else text(-1,211,free ? GOLD : PINK,1,"%s",free ?
            "LEFT RIGHT PICK AN EMPTY SLOT" : "PROTECTED   NO FILES WILL BE REPLACED");
  if(extras_choice() && free && !notice[0]) {
    const char *line=extras_line();
    box(0,207,SW,13,0x112941);
    harbor_button((SW-43-6*(int)strlen(line))/2,208,"START",line,copyDark || copyUnder || copyRaids ? TEAL : GOLD);
  }
  text(-1,225,WHITE,1,"A COPY TO %02d    B CANCEL",destination);
}
