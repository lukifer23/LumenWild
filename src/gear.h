#pragma once
// Pack gear reuses the ordinary recipes and vault counts. Fitted items
// stay with an explorer, so they cannot be duplicated through a vault.
enum { HEADLAMP=1, FINS=2 };
// Each explorer can choose a different outfit. The last four come with
// the corresponding crew seal. Clothing never replaces functional gear.
typedef struct { const char *name; D coat,scarf; } Outfit;
static const Outfit outfits[]={
  {"VOYAGER",0x27b6a8,0xf46240},{"SUNSET",0xdb5242,0xffbe4a},
  {"TIDELINE",0x3264bb,0x77eae3},{"MARIGOLD",0xf69d32,0x533188},
  {"FROST",0x62aeef,0xfff7d0},{"ECHO",0x8053bc,0xf7b15c},
  {"PEARL",0xef7195,0x94f8dc},{"CEDAR",0x46925e,0xe2b852}
};
static bool outfit_ready(int index) {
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
  {"REEF FINS","SWIM AND DIVE FASTER",ROSE,0,FINS,{0,1,WOOL,2,ROSE,2}}
};
static bool wearing(Player *p,int index) {
  Equipment e=gear[index];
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
    s.fitted[p-s.p]|=e.flag;
    p->score+=10;
    msg(p,e.flag==HEADLAMP ? "HEADLAMP FITTED" : "REEF FINS FITTED");
  }
  if (wearing(p,n)) milestone=true;
}
