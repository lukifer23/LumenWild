#pragma once
// Edit a draft. Cancel leaves both the source slot and the original menu
// selection alone. An expanded copy keeps the old world's rules and gear.
static int draftLayout,draftRules,setupFrom,setupRow;
static void start_setup(void) {
  setupFrom=page;
  setupRow=cur;
  draftLayout=page==COPY_SLOT ? copyLayout : newLayout;
  draftRules=page==COPY_SLOT ? 0 : newRules;
  if (!draftLayout) draftLayout=1+(page==COPY_SLOT ? info.seed : seed)%GEOLOGIES;
  openpage(MAP_SETUP);
}
static int world_rules(int choice,int flags) {
  if (choice==1 || choice==2) flags&=~TOUGH_NIGHTS;
  if (choice==2) flags&=~SUPPLIES;
  return flags;
}
static bool editable_rule(int row) {
  return !row || row==5 || (setupFrom!=COPY_SLOT && draftLayout &&
                            world_rules(mode,1<<(row-1)));
}
static void setup_button(int b) {
  if (b==1 || b==6 || b==2 || (!b && cur==5)) {
    if (b==2 || !b) {
      if (setupFrom==COPY_SLOT) copyLayout=draftLayout;
      else {
        newLayout=draftLayout;
        newRules=draftLayout ? world_rules(mode,draftRules) : 0;
      }
    }
    // Keep the checksum we actually showed, including when another
    // instance is writing to this slot during setup.
    page=setupFrom;
    cur=setupRow;
    return;
  }
  if (b==11 || b==12) {
    do cur=(cur+(b==12 ? 1 : 5))%6; while(!editable_rule(cur));
  } else if (!b || b==13 || b==14 || b==9 || b==10) {
    if (!cur || b==9 || b==10) {
      int count=GEOLOGIES+1;
      draftLayout=(draftLayout+(b==13 || b==9 ? count-1 : 1))%count;
      if (!editable_rule(cur)) cur=0;
    } else if (cur<5) draftRules^=1<<(cur-1);
  }
}
static void shoreline_preview(int left,int top,D key,int layout) {
  enum { EDGE=104 };
  static D colors[EDGE][EDGE], lastKey;
  static int lastLayout=-1,lastStyle=-1;
  int style=page==MAP_SETUP && setupFrom==COPY_SLOT ? terrain_style(&info) : newLand ? newLand : landform(key);
  if (key!=lastKey || layout!=lastLayout || style!=lastStyle) {
    lastStyle=style;
    lastKey=key;
    lastLayout=layout;
    int w=layout ? WIDE_SIDE : HOME_SIDE;
    for(int j=0;j<EDGE;j++) for(int i=0;i<EDGE;i++) {
      int x=i*w/EDGE,z=j*w/EDGE, n=shore_id(x,z);
      int h;
      D color;
      if (n<0) {
        int edge=min(min(x,z),min(127-x,127-z));
        h=elevation(style,x,z,edge,field(x,z,18,key),field(x,z,7,key+52));
        if (max(abs(x-64),abs(z-64))<8) h=18;
        color=h>25 ? 0xa8ce9c : 0x8cbe6a;
        if (style>=EMBERFALL) {
          int top=land_surface(style,x,z,h,key);
          color=top==GRASS ? terrain_tint(style,GRASS) : tint[top];
        }
      } else {
        int theme=coast_kind(layout,n);
        h=coast_height(theme,hash(key+157*n+319*layout),shore_u(n,x,z),shore_d(n,x,z));
        color=coasts[theme].color;
      }
      if (h<=(n<0 ? 15 : 14)) colors[j][i]=h==15 ? 0x35879c : h>11 ? 0x195576 : 0x123754;
      else colors[j][i]=lit(color,min(255,168+(h-16)*8));
    }
  }
  panel(left-4,top-4,EDGE+8,EDGE+8);
  for(int j=0;j<EDGE;j++) memcpy(&pixels[top+j][left],colors[j],sizeof colors[j]);
  for(int i=-1;i<(layout ? 3 : 0);i++) {
    int x=left+(layout ? (i==0 || i==1 ? 78 : 26) : 52);
    int y=top+(layout ? (i>0 ? 78 : 26) : 52);
    box(x-5,y-6,11,13,INK);
    if (i<0) {
      box(x-2,y,5,4,PINK);
      for(int j=0;j<4;j++) box(x-j,y+j-4,2*j+1,1,GOLD);
    } else text(x-2,y-3,coasts[coast_kind(layout,i)].color,1,"%d",i+1);
  }
}
static void setup_panel(void) {
  const bool copy=setupFrom==COPY_SLOT;
  D key=copy ? info.seed : seed;
  static const char *title[]={"ISLES","WEATHER","DAYS","KIT","WISPS","APPLY"};
  static const char *normal[]={"COMPACT","NATURAL","6 MIN","STANDARD","NORMAL","A"};
  static const char *option[]={"","CLEAR","12 MIN","BUILDER","FIERCE","A"};
  static const char *tip[]={
    "THREE ISLANDS   NINE TRIALS   NINE PUZZLES",
    "CLEAR SKIES DISABLE STORMS AND FOG",
    "SLOW THE SUN AND MARKET CLOCK",
    "START WITH A DRILL, PIE, PLANKS AND LAMPS",
    "FIERCE WISPS DEAL ONE EXTRA DAMAGE",
    "RETURN TO WORLD SELECT TO START"
  };
  box(0,0,SW,SH,0x0b1525);
  text(12,10,GOLD,2,"%s",copy ? "COPY WORLD" : "WORLD SIZE");
  text(196,14,TEAL,1,"SLOT %02d   %06u",copy ? destination : slot,key);
  box(10,32,300,1,0x2b465d);
  shoreline_preview(17,46,key,draftLayout);
  text(17,161,GOLD,1,"%s",copy ? home_name(&info) : land_title(key));
  if (draftLayout) {
    for (int i=0;i<3;i++) {
      Coast t=coasts[coast_kind(draftLayout,i)];
      text(17,173+11*i,t.color,1,"%d %s",i+1,t.name);
    }
  } else text(17,175,DIM,1,"ONE ISLAND");
  for(int i=0;i<6;i++) {
    int y=41+i*22;
    bool enabled=editable_rule(i);
    if (cur==i) {
      box(136,y,171,19,0x23435c);
      box(136,y,3,19,GOLD);
    }
    const char *value=i==0 && draftLayout ? isles[draftLayout-1] :
      i && i!=5 && !enabled ? "-" :
      i && (draftRules&(1<<(i-1))) ? option[i] : normal[i];
    text(144,y+6,enabled ? cur==i ? GOLD : WHITE : 0x637689,1,"%s",title[i]);
    text(299-strlen(value)*6,y+6,enabled ? TEAL : DIM,1,"%s",value);
  }
  text(144,179,WHITE,1,"%s",draftLayout ? "256 X 256   FOUR ISLES" : "128 X 128   ONE ISLE");
  text(144,194,DIM,1,"L1 R1  CHANGE SIZE / SET");
  box(0,208,320,32,0x172b42);
  text(-1,212,TEAL,1,"%s",copy ? "ORIGINAL STAYS IN PLACE   PACKS CARRY OVER" :
    !draftLayout && !cur ? "CLASSIC MAP   STANDARD WORLD RULES" : tip[cur]);
  text(-1,226,WHITE,1,"LEFT RIGHT CHANGE   X APPLY   B CANCEL");
}
