#pragma once
// Pack gear reuses the ordinary recipes and vault counts. Fitted items
// stay with an explorer, so they cannot be duplicated through a vault.
enum { HEADLAMP=1, FINS=2, SUNBRACE=4 };
// Each explorer can choose a different outfit. Outfits 4 through 7 need
// the corresponding crew seal. Clothing never replaces functional gear.
typedef struct { const char *name; D coat,scarf; } Outfit;
enum { MARINER=8, CONDUCTOR, PASTRY_CHEF, LAMPLIGHTER, DAYBREAK, INNKEEPER, SKYRUNNER, SHELLBACK };
static const Outfit outfits[]={
  {"VOYAGER",0x27b6a8,0xf46240},{"SUNSET",0xdb5242,0xffbe4a},
  {"TIDELINE",0x3264bb,0x77eae3},{"MARIGOLD",0xf69d32,0x533188},
  {"FROST",0x62aeef,0xfff7d0},{"ECHO",0x8053bc,0xf7b15c},
  {"PEARL",0xef7195,0x94f8dc},{"CEDAR",0x46925e,0xe2b852},
  {"MARINER",0x275076,0x51e2db},{"CONDUCTOR",0x345274,0xe04739},
  {"PASTRY CHEF",0xb44549,0xffcc61},{"LAMPLIGHTER",0x1e5867,0xffb940},
  {"DAYBREAK",0x69377c,0x63f1e4},{"INNKEEPER",0x9f384b,0xffd970},{"SKYRUNNER",0x13628c,0xff6b41},
  {"SHELLBACK",0x125664,0xfdbf53}
};
static bool line_complete(const State *t) {
  for(int i=0;i<N;i++) if(t->railway.log[i].trips) return true;
  return false;
}
// The original islands without a railway have no conductor row.
static bool style_visible(int id) {
  if(id==SHELLBACK) return s.reef.visited!=0;
  if(id==SKYRUNNER) return s.runs.built;
  if(id==INNKEEPER) return lodge_started(&s);
  if(id==DAYBREAK) return has_brace(&s);
  if(id==CONDUCTOR) return has_line(&s);
  if(id==PASTRY_CHEF) return dishes_served(&s)>0;
  if(id==LAMPLIGHTER) return claimed_rooms(&s)>0;
  return true;
}
static int style_row(int id) {
  int row=id;
  for(int i=CONDUCTOR;i<id;i++) row-=!style_visible(i);
  return row;
}
static int style_count(void) { return style_row(LEN(outfits)); }
static int style_id(int row) {
  if(row<0) return -1;
  for(int i=0;i<LEN(outfits);i++) if(style_visible(i) && row--==0) return i;
  return -1;
}
static bool outfit_ready(int index) {
  if(index==SHELLBACK) return swimmer_count(&s)>0;
  if(index==SKYRUNNER) return s.runs.medals==RUN_RIBBONS;
  if (index==INNKEEPER) return friends_home(&s)==LODGERS;
  if (index==DAYBREAK) return sunrise_count(&s)>=SUN_GOAL;
  if (index==LAMPLIGHTER) return claimed_rooms(&s)==HALLS;
  if (index==PASTRY_CHEF) return dishes_served(&s)==DISHES;
  if (index==CONDUCTOR) return line_complete(&s);
  if (index==MARINER) return tide_count(&s)>=4;
  return (unsigned)index<LEN(outfits) && (index<4 || s.mode==2 || boon(index-4));
}
static D jacket(int index,int id) {
  if (!index && id) return (D[]){0,0x57a7ff,0xef736e,0xb093ef}[id];
  return outfits[index].coat;
}
typedef struct {
  const char *name,*effect;
  int icon,recipe,flag;
  Recipe fit;
} Equipment;
static const Equipment gear[]={
  {"DRILL","MINE SUNSTONE AND BREAK STONE FASTER",PICK,4,0,{0}},
  {"BOOTS","RUN FASTER AND LAND SAFELY",BOOTS,10,0,{0}},
  {"CLOAK","RESIST DAMAGE AND STORM HUNGER",COAT,11,0,{0}},
  {"HEADLAMP","LIGHT YOUR PATH IN DARK PLACES",LAMP,0,HEADLAMP,{0,1,LAMP,2,GLASS,1}},
  {"REEF FINS","SWIM AND DIVE FASTER",ROSE,0,FINS,{0,1,WOOL,2,ROSE,2}},
  {"SUNBRACE","FACE THE WISP   TAP B WHEN IT FLASHES",GLASS,0,SUNBRACE,{0,1,COPPER,2,GLASS,1}}
};
static bool wearing(Player *p,int index) {
  Equipment e=gear[index];
  if(e.flag==SUNBRACE) return s.brace[p-s.p].worn;
  return e.flag ? (s.fitted[p-s.p]&e.flag)!=0 : p->inv[e.icon]>0;
}
static Recipe gear_cost(int n) {
  Equipment e=gear[n];
  return e.flag ? e.fit : recipes[e.recipe];
}
static void command(Player *p,int op,int a);
static void make_gear(Player *p,int n) {
  if ((unsigned)n>=LEN(gear)) return;
  if (wearing(p,n)) { msg(p,"ALREADY EQUIPPED"); return; }
  Equipment e=gear[n];
  if (!e.flag) command(p,CRAFT,e.recipe);
  else {
    Recipe r=e.fit;
    if (s.mode!=2) {
      if (p->inv[r.a]<r.na || p->inv[r.b]<r.nb) { msg(p,"NEED BOTH MATERIALS"); return; }
      p->inv[r.a]-=r.na;
      p->inv[r.b]-=r.nb;
    }
    if(e.flag==SUNBRACE) s.brace[p-s.p].worn=1;
    else s.fitted[p-s.p]|=e.flag;
    p->score+=10;
    msg(p,e.flag==SUNBRACE ? "SUNBRACE   TAP B ON A WISP FLASH" : e.flag==HEADLAMP ? "HEADLAMP FITTED" : "REEF FINS FITTED");
  }
  if (wearing(p,n)) milestone=true;
}

// Charms share a wrist mount. Once made they can be swapped at no
// additional cost. The ward's recharge belongs to its owner.
typedef struct {
  const char *name,*action,*detail;
  Recipe cost;
  D color;
} Focus;
static const Focus focusBook[]={
  {"PLAIN GLOVE","ONE HIT EVERY THIRD OF A SECOND","THE DRILL ALSO STRENGTHENS CONTACT",{0},0xf6bb70},
  {"GALE BELL","R2 SWEEPS A GROUP OF WISPS","2 DAMAGE   KNOCKS THEM BACK",{0,1,BOARD,3,WOOL,1},0x6df5cf},
  {"STAR ROD","R2 SENDS A SPARK UP TO 12 BLOCKS","2 DAMAGE   AIM AT A VISIBLE WISP",{0,1,GLASS,2,COPPER,1},0xffcf62},
  {"TIDE WARD","CANCEL ONE WISP HIT EVERY 7 SECONDS","FALLS AND HUNGER STILL HURT",{0,1,ROSE,2,WOOL,1},0x8fbeff}
};
_Static_assert(LEN(focusBook)==FOCUS_COUNT,"all charms have recipes");
static bool made_focus(const Charm *f,int choice) {
  return !choice || !!(f->known&(1<<(choice-1)));
}
static void tune_charm(Player *p,int choice) {
  if ((unsigned)choice>=FOCUS_COUNT) return;
  Charm *f=&s.journey.charm[p-s.p];
  if (choice==f->equipped) { msg(p,"ALREADY EQUIPPED"); return; }
  if (f->flight) { msg(p,"WAIT FOR YOUR SPARK"); return; }
  const Focus *item=focusBook+choice;
  if (!made_focus(f,choice)) {
    Recipe r=item->cost;
    if (s.mode!=2 && !training) {
      if (p->inv[r.a]<r.na || p->inv[r.b]<r.nb) { msg(p,"NEED BOTH MATERIALS"); return; }
      p->inv[r.a]-=r.na;
      p->inv[r.b]-=r.nb;
      p->score+=10;
    }
    f->known|=1<<(choice-1);
  }
  f->equipped=choice;
  f->flash=0;
  char note[44];
  snprintf(note,sizeof note,"%s EQUIPPED",item->name);
  msg(p,note);
  if (!training) milestone=true;
}
