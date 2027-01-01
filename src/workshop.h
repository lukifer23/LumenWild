#pragma once
// Prefer an existing shortcut. When adding a material, fill a depleted
// belt slot before replacing the one the player is holding.
static bool use_material(int item) {
  Player *p=self();
  if (!can_pin(item) || !stocked(item)) return false;
  int slot=p->slot,empty=-1;
  for (int j=0;j<8;j++) {
    int i=(p->slot+j)%8;
    if (p->belt[i]==item) { slot=i; break; }
    if (empty<0 && !stocked(p->belt[i])) empty=i;
  }
  if (p->belt[slot]!=item && empty>=0) slot=empty;
  if (client || listenfd>=0) {
    next.slot=slot;
    if (p->belt[slot]!=item) sendop(EQUIP,item);
  } else {
    next.slot=-1;
    p->slot=slot;
    if (p->belt[slot]!=item) command(p,EQUIP,item);
    else msg(p,names[item]);
    dirty=true;
  }
  return true;
}
static int offered_item(int shape) {
  int required=required_material(shape);
  if (required) return required;
  if (planItem) return planItem;
  Player *p=self();
  int held=p->belt[p->slot];
  if (construction(held) || (shape==SINGLE && (held==BEAN || (placeable(held) && held!=BUSH)))) return held;
  for (int i=0;i<8;i++)
    if (construction(p->belt[i]) && stocked(p->belt[i])) return p->belt[i];
  return BOARD;
}
static void cycle_material(int direction) {
  if (required_material(cur)) { warn("THIS PLAN USES FIXED MATERIALS"); return; }
  int item=offered_item(cur);
  for (int i=0;i<ITEMS;i++) {
    item=(item+direction+ITEMS)%ITEMS;
    if (construction(item) && stocked(item)) { planItem=item; notice[0]=0; return; }
  }
  warn("NO BLOCKS IN PACK");
}
static int material_recipe(int item) {
  int first=-1;
  bool kiln=s.mode==2 || nearby(self(),OVEN);
  for (int i=0;i<LEN(recipes);i++) if (recipes[i].out==item && recipe_known(i)) {
    if (first<0) first=i;
    if (craft_batches(self(),i,kiln)) return i;
  }
  return first;
}
static void plan_lock(bool track) {
  if(lodge_plan(cur)) {
    snprintf(notice,sizeof notice,"Y AT A COT   3 WISHES FOR %s",lodgerName[cur-TIDE_WELL]);
    return;
  }
  if(raid_plan(cur)) { warn(s.raid.ready ? "HOLD ONE RAID AT A WATCHFIRE FIRST" : "COPY THIS ISLAND TO ADD NIGHT RAIDS");return; }
  if (!gift_plan(cur)) {
    warn(stamp_cost(cur) ? "START RIGHT   EARN OUTING STAMPS" :
         cur>=JAY_ROOST ? "PAUSE R2 A   PHOTOGRAPH NEW SUBJECTS" : "EARN TRUST IN ONE VILLAGE");
    return;
  }
  int d=cur-MOSS_MILL;
  if (track) { track_visit(d);return; }
  if (!neighbor_on(&s,d)) warn("NO VILLAGES   TRY A NEW ISLAND");
  else snprintf(notice,sizeof notice,"SHARE %s WITH %s   Y TRACK",dishes[d].name,resident(6+d));
}
// Opening a recipe never spends materials or changes a user's pinned goal.
static void plan_supplies(void) {
  if (!unlocked(cur)) { plan_lock(true);return; }
  Blueprint b=layout(cur,offered_item(cur));
  int material=0,recipe=-1;
  bool kiln=s.mode==2 || nearby(self(),OVEN);
  if (s.mode!=2) for (int i=1;i<ITEMS;i++) if (b.cost[i]>self()->inv[i]) {
    if (!material) material=i;
    int make=material_recipe(i);
    if (make<0) continue;
    if (recipe<0) recipe=make;
    if (craft_batches(self(),make,kiln)) { recipe=make; break; }
  }
  if (recipe>=0) {
    planReturn=cur;
    openpage(BOOK);
    cur=recipe;
  } else if (material) warn(supply_hint(material));
  else warn("ALL MATERIALS READY   A SELECT");
}
static void select_plan(void) {
  if (!unlocked(cur)) { plan_lock(false);return; }
  int shape=cur,item=offered_item(cur);
  bool change=shape!=SINGLE || planItem;
  if (change && !stocked(item)) {
    snprintf(notice,sizeof notice,"NEED %s   Y SUPPLIES",names[item]);
    return;
  }
  if ((client || listenfd>=0) && next.op) { warn("WAIT FOR CREW UPDATE"); return; }
  pattern=shape;
  buildTurns=pattern==SINGLE ? 0 : previewTurns;
  openpage(PLAY);
  if (change) use_material(item);
  freeze=1;
}
static bool match_block(void) {
  Player *p=self();
  if (page!=PLAY || training || sky.active || s.loss || down(me)) return false;
  Hit h=aim(p);
  if (s.anglers[me].timer) { msg(p,"REEL IN YOUR LINE FIRST"); return false; }
  if (h.k<0 || in_sight(p,h,6)>=0) { msg(p,"AIM AT A BUILDING BLOCK"); return false; }
  int block=world[h.k],shape=SINGLE,item=block;
  if(track_block(block)) shape=block==TIDAL_PLANK ? DECK_TILE : block==RUN_CLOCK ? CLOCK_TILE : block==RUN_BELL ? CHIME_TILE : JUMP_TILE;
  else if(raid_part(block)) shape=block<=WATCHFIRE_LIT ? FIRE_PLAN : block==SPIKES ? SPIKE_ROW : block==CRUSHER ? CRUSH_GATE : DART_PLAN;
  else if (light_part(block)) shape=projector(block) ? BEAM_LAMP : prism(block) ? TURN_GLASS : LIGHT_CATCH;
  else if (rail(block)) shape=block==BELL_STOP ? RAIL_HALT : block==SUN_RAIL ? RAIL_BOOST : RAIL_TIE;
  else if (door(block)) shape=ENTRY;
  else if (oven(block)) shape=KILN;
  else if (block==SHELF) shape=LIBRARY;
  else if (block==CLOCK_BLOCK) shape=CLOCKWORK;
  else if (block==MUSIC_BOX || block==MUSIC_ON) shape=CHIMES;
  else if (block==SPROUT || block==BLOOM || block==FRUIT) item=BEAN;
  else if (block==MOUND || (block==GRASS && !p->inv[GRASS])) item=DIRT;
  else if (block==TRELLIS) item=BOARD;
  if (shape!=SINGLE) item=required_material(shape);
  if (!can_pin(item) || item==BUSH) { msg(p,"CANNOT COPY THIS BLOCK"); return false; }
  if (!stocked(item)) {
    int make=material_recipe(item);
    if (make>=0) {
      openpage(BOOK);
      cur=make;
    } else {
      char note[44];
      snprintf(note,sizeof note,"NO %s IN PACK",names[item]);
      msg(p,note);
    }
    return false;
  }
  if (!use_material(item)) return false;
  pattern=shape;
  buildTurns=0;
  if (shape!=SINGLE) msg(p,shapes[shape]);
  return true;
}
#include "miniature.h"
static const struct { int start;const char *label; } planSets[]={
  {SINGLE,"BASICS"},{ENTRY,"FITTINGS"},{GARDEN,"VILLAGE"},{TRAIL_POST,"TRAVEL"},
  {NURSERY,"HOME"},{JAY_ROOST,"FIELD"},{RAIL_TIE,"RAIL"},{BEAM_LAMP,"LIGHTS"},{MOSS_MILL,"GIFTS"},{CLOCK_TILE,"BELL RUN"},{FIRE_PLAN,"DEFENSE"}
};
static int set_of_plan(int shape) {
  int n=LEN(planSets)-1;
  while(n && planSets[n].start>shape) n--;
  return n;
}
static void switch_plans(int step) {
  int id=(set_of_plan(cur)+LEN(planSets)+step)%LEN(planSets);
  cur=planSets[id].start;
  notice[0]=0;
}
#include "planindex.h"
static void plans_panel(void) {
  if(catalogOrigin>=0) {plan_index();return;}
  static const char *tips[]={
    "ONE BLOCK", "3 WIDE", "3 WIDE  2 HIGH", "3X3 FLOOR", "3 STEPS",
    "5X5 PITCHED ROOF", "L2 OPEN OR CLOSE", "L2 READ TIPS", "L2 BAKE PIES",
    "5 WIDE  4 HIGH", "5 LONG WITH RAILS", "L2 FORECAST", "L2 PLAY   Y EDIT A SONG",
    "3X3   DOUBLE GROWTH", "3X3   THREE PIE OVEN", "3X3 Y AT COT   GUESTS", "3X3 COVER",
    "3X3 GLASS GARDEN", "3X3 RENEWING BERRIES", "1X1 PATH LIGHT", "3X3 HOLD A TO CLIMB",
    "3X5 AIM AT WATER", "3 WIDE   L2 ON SUNSTONE",
    "3X3 FOUR WATERED CROPS", "3X3 OVEN VAULT AND CLOCK",
    "3X3 L2 PLAY   Y EDIT SONG", "3X3 DOOR AND LIT CANOPY", "3X3 EIGHT STEPS UP",
    "3X3 JAYS AND BERRIES", "3X3 BEES AT BLOOM", "3X3 BED AND OVEN ON WATER",
    "3X3 CLIMB ABOVE THE CHIMES", "3X3 STAND ON MAT   Y CARE",
    "3X4  L2 ON COT TO REST", "3X4  HOLD A TO CLIMB",
    "ON RAIL   Y RIDE", "5 AHEAD   JOIN AT ENDS", "RIDE OVER FOR A BOOST", "AUTO STOP   A DEPART",
    "L2 TURN   24 BLOCK LIGHT", "L2 TURN BEAM BY 90 DEG",
    "ATOP DOOR OR MUSIC BOX", "5X3 TURN THE LEFT PRISM",
    "3X3 L2 HARVEST AND SOW", "3X3 TWIN OVENS AND VAULT",
    "3X3 Y AT GLASS   5 TANKS", "3X3 L2 FESTIVAL MUSIC",
    "3X3 FISH AND 2 TANKS", "3X3 L2 TURN   Y WRITE",
    "3X3 Y AT COT FOR GUESTS", "3X3 WATERED   L2 BAKE",
    "L2 RUN   Y COURSE CARD", "RING BY STEPPING ON TOP",
    "A LEAP   B SOFT LANDING", "3X5 FIRST LAP   3 BELLS",
    "3X5 ONE LEAP   4 BELLS", "5X5 TWO LEAPS   5 BELLS", "INLAID MARINE PLANK",
    "L2 LIGHT TO CALL A RAID", "3 WIDE  RAIDERS STEP IN", "FIRES THE WAY YOU FACE", "FALLS ON RAIDERS BELOW"
  };
  _Static_assert(LEN(tips)==PLAN_COUNT,"plan hints");
  box(0,0,SW,SH,0x091423);
  text(12,10,GOLD,2,"BUILD PLANS");
  text(156,14,TEAL,1,"%s",planSets[set_of_plan(cur)].label);
  plate(216,9,94,17,TEAL);
  text(218,14,GOLD,1,"SEL+R1 MY PLANS");
  panel(9,34,111,168);
  int first=min(PLAN_COUNT-9,max(0,cur-4));
  for (int i=first;i<first+9;i++) {
    int y=44+(i-first)*18;
    if (i==cur) {
      box(14,y-4,98,15,0x334967);
      box(14,y-4,3,15,TEAL);
    }
    text(22,y,i==cur ? GOLD : unlocked(i) ? WHITE : DIM,1,"%s",shapes[i]);
    if (!unlocked(i) && lodge_plan(i)) text(100,y,lodgeHue[i-TIDE_WELL],1,"+");
    else if (!unlocked(i) && gift_plan(i)) text(100,y,dishes[i-MOSS_MILL].color,1,"+");
    else if (!unlocked(i) && raid_plan(i)) text(100,y,PINK,1,"+");
    else if (!unlocked(i)) text(100,y,PINK,1,"%d",stamp_cost(i) ? stamp_cost(i) : i>=JAY_ROOST ? research_cost(i) : i-GARDEN+1);
    else if (i==pattern) text(100,y,TEAL,1,"*");
  }
  box(114,40,2,156,0x273b56);
  box(114,40+first*156/PLAN_COUNT,2,9*156/PLAN_COUNT,TEAL);
  panel(126,34,184,168);
  text(135,42,GOLD,1,"%s",shapes[cur]);
  text(258,42,DIM,1,"%3d DEG",previewTurns*90);
  Blueprint b=layout(cur,offered_item(cur));
  plan_diorama(&b,previewTurns);
  box(135,134,166,1,0x334967);
  int n=0;
  for (int i=1;i<ITEMS;i++) if (b.cost[i]) {
    int have=self()->inv[i],y=139+12*n++;
    bool ready=s.mode==2 || have>=b.cost[i];
    icon(136,y,i,1);
    text(150,y,ready ? WHITE : PINK,1,"%s",names[i]);
    if (s.mode==2) text(238,y,TEAL,1,"FREE   %2d",b.cost[i]);
    else text(237,y,ready ? TEAL : PINK,1,"%3d / %2d",have,b.cost[i]);
  }
  if (!required_material(cur)) text(136,165,DIM,1,"L1 R1 MATERIAL");
  bool gift=gift_plan(cur) && !unlocked(cur);
  if (gift) {
    int d=cur-MOSS_MILL;
    if (neighbor_on(&s,d)) text(136,188,dishes[d].color,1,"%s LIKES %s",resident(6+d),dishes[d].name);
    else text(136,188,PINK,1,"NO VILLAGES ON ISLAND");
  } else if(!unlocked(cur) && lodge_plan(cur)) {
    int j=cur-TIDE_WELL;
    text(136,188,lodgeHue[j],1,"%s %d/3   Y ON A COT",lodgerName[j],(int)s.guests[j].orders);
  } else if(!unlocked(cur) && raid_plan(cur)) text(136,188,PINK,1,"%s",s.raid.ready ? "HOLD ONE RAID FIRST" : "COPY ISLAND TO ADD RAIDS");
  else if (!unlocked(cur) && stamp_cost(cur))
    text(136,188,PINK,1,"OUTINGS %d/%d   START RIGHT",stamp_count(),stamp_cost(cur));
  else if (!unlocked(cur) && cur>=JAY_ROOST)
    text(136,188,PINK,1,"PHOTO SUBJECTS %d/%d",studied(&s.book),research_cost(cur));
  else if (!unlocked(cur)) text(136,188,PINK,1,"NEEDS VILLAGE TRUST %d",cur-GARDEN+1);
  else text(136,188,TEAL,1,"%s",tips[cur]);
  if(notice[0]) text(-1,210,PINK,1,"%s",notice);
  else text(-1,210,DIM,1,"%02d/%02d   L2 R2 SET   START INDEX   %s",cur+1,PLAN_COUNT,
            !client && listenfd<0 ? "SELECT BUILD" : "< > SKIP 4");
  if(gift) text(-1,225,WHITE,1,"Y %s   A HINT   X TURN   B BACK",tracking==VISIT_ROUTE+cur-MOSS_MILL ? "UNTRACK" : "TRACK GIFT");
  else text(-1,225,WHITE,1,"%s",unlocked(cur) ?
            "A USE   X TURN   Y SUPPLIES   SEL+L1 LIST   B BACK" : "A HINT   X TURN   Y HINT   B BACK");
}
