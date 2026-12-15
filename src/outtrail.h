#pragma once
// Outings are local guidance over shared achievements. No pin, teleport,
// terrain edit or inventory operation is involved in following a route.
static const char *outing_name(int trip) {
  switch (trip) {
    case TRIP_FRIEND: return "TRAIL FRIEND";
    case TRIP_FISH: return "FIRST CATCH";
    case TRIP_HOME: return "HOMESTEAD";
    case TRIP_VILLAGE: return s.crit[6].kind==FARMER ? "CANAL CREW" : "SEAL HUNT";
    case TRIP_WINGS: return glowdeep() ? "TWIN LIGHTS" : "SUN HARVEST";
    case TRIP_POST: return original_mail() ? "LOST MAIL" : "FIRST DRILL";
    case TRIP_LENS: return "FIELD LENS";
    case TRIP_DAWN: return "FIRST DAWN";
    default: return "";
  }
}
static void select_outing(int i) {
  // The builder has its own direction controls. Keep its undo history
  // but leave build mode for the compass and the L2 / Y interactions.
  if (builder.on) { builder.on=false; end_stroke(); pattern=SINGLE; buildTurns=0; }
  tracking=trip_route(i);
  journal.showing=false;
}
static int trip_grazer(void) {
  int closest=-1;
  float best=4096;
  for(int i=0;i<HERD;i++) if (grazer_id(i)) {
    float score=dist(self()->pos,s.crit[i].pos);
    if (!lead_free(me,i)) score+=1536;
    else if (s.herd[i].keeper!=me+1) score+=companion(i) ? 512 : 1024;
    if (score<best) { best=score; closest=i; }
  }
  return closest;
}
static int trip_farmer(void) {
  return dist(self()->pos,s.crit[6].pos)<=dist(self()->pos,s.crit[8].pos) ? 6 : 8;
}
// Prefer a nearby unstudied species. Only live, outdoor subjects are
// suggested, so a marker never points at a moth through the hill above it.
static int trip_subject(void) {
  int choice=-1;
  float best=1e6f;
  for (int i=0;i<=10;i++) {
    Mob *m=s.crit+i;
    int n=grazer_id(i) ? STUDY_GRAZER : fern(i) ? STUDY_FERN :
          m->kind==TRADER ? STUDY_MERCHANT : m->kind==FARMER ? STUDY_FARMER :
          m->kind==BAKER ? STUDY_BAKER : -1;
    if (n<0 || s.book.best[n] || !visible_mob(m)) continue;
    float d=dist(self()->pos,m->pos);
    if (d<best) { choice=i; best=d; }
  }
  return choice;
}
static const char *subject_label(int i) {
  return grazer_id(i) ? "GRAZER" : fern(i) ? "FERN" : i<0 ? "WILDLIFE" : resident(i);
}
static int closest_seal(void) {
  float best=1e6f;
  int goal=CAMP;
  for(int i=0;i<4;i++) if (sealed(i)) {
    float d=hypotf(px[i]+.5f-self()->pos.x,pz[i]+.5f-self()->pos.z);
    if (d<best) { goal=i; best=d; }
  }
  return goal;
}
static int trip_mine(Player *p,int trip) {
  if (!glowdeep() || s.loss) return 0;
  if (trip==TRIP_WINGS && glow_rank()<2) {
    if (!p->inv[BUSH] && s.mode!=2) return WANT_EXIT;
    return (bonded(s.crit+WEST_MOTH) ? 0 : WANT_WEST) |
           (bonded(s.crit+EAST_MOTH) ? 0 : WANT_EAST);
  }
  if (s.mode!=2 && trip==TRIP_HOME && !s.deeds[4] && !p->inv[CHEST] && !p->inv[COPPER])
    return WANT_COPPER;
  if (s.mode!=2 && trip==TRIP_POST && !original_mail() && p->inv[COPPER]<3) return WANT_COPPER;
  return 0;
}
static int outing_mine(Player *p) {
  if (!outing_route(tracking)) return 0;
  int trip=tracking-TRIP_ROUTE;
  int want=trip_mine(p,trip);
  if (!want && mine_here(p)>=0 && !at_mine_exit(p)) return WANT_EXIT;
  return want;
}
static int trip_place(int trip) {
  Player *p=self();
  if (trip_mine(p,trip)) return CAVES;
  switch(trip) {
    case TRIP_FRIEND: {
      int i=trip_grazer();
      return i>=0 ? HERD_ROUTE+i : CAMP;
    }
    case TRIP_FISH: return s.lagoon ? PIER : FISH_ROUTE+SUNFIN;
    case TRIP_VILLAGE: return s.crit[6].kind!=FARMER ? closest_seal() :
      trip_farmer()==6 ? WEST_TOWN : EAST_TOWN;
    case TRIP_WINGS: return glowdeep() ? CAVES : s.crit[6].kind==FARMER ? EAST_TOWN : CAMP;
    case TRIP_POST: return next_parcel()>=0 ? PARCELS : CAMP;
    case TRIP_LENS: {
      int id=trip_subject();
      return grazer_id(id) ? HERD_ROUTE+id : fern(id) ? GROVE :
             (id>=6 && id<=9) ? (id<=7 ? WEST_TOWN : EAST_TOWN) : CAMP;
    }
    default: return CAMP;
  }
}
static bool lens_ready(void) { return !client && listenfd<0 && savefile[0]; }
// Bring Down straight to the recipe when possible. An existing personal
// recipe pin always has priority and stays pinned when the outing ends.
static int trip_recipe(int trip,Player *p) {
  if (trip==TRIP_HOME && !s.deeds[4] && !p->inv[CHEST])
    return p->inv[BOARD]<6 && s.mode!=2 ? MAKE_BOARD : material_recipe(CHEST);
  if (trip==TRIP_VILLAGE && s.crit[6].kind==FARMER && p->inv[BLOCK]<4)
    return material_recipe(BLOCK);
  if (trip==TRIP_POST && !original_mail())
    return p->inv[BOARD]<4 && s.mode!=2 ? MAKE_BOARD : MAKE_DRILL;
  if (trip==TRIP_FISH && !p->inv[BEAN] && !lure() && s.mode!=2)
    return material_recipe(BEAN);
  return -1;
}
static void trip_point(Player *p,V q,D color,const char *label,const char *close) {
  float dx=q.x-p->pos.x,dz=q.z-p->pos.z;
  float angle=remainderf(atan2f(dx,-dz)-p->yaw,2*PI);
  int d=(int)hypotf(dx,dz);
  if (dx*dx+dz*dz>.16f) route_mark(angle);
  if (d<4 && close) route_line(color,"%s   %s",label,close);
  else if (hudStyle==HUD_TEXT) route_line(color,"%s  %s  %dM",label,
      fabsf(angle)<.22f ? "AHEAD" : angle<0 ? "LEFT" : "RIGHT",d);
  else route_line(color,"%s   %dM",label,d);
}
static void trip_craft(int recipe) {
  route_line(GOLD,"%s %s",pinnedRecipe>=0 && pinnedRecipe!=recipe ? "DOWN   FIND" : "DOWN   CRAFT",
             names[recipes[recipe].out]);
}
static const char *friend_step(int i) {
  const Bond *b=s.herd+i;
  if (!lead_free(me,i)) return "WITH CREWMATE";
  if (!b->order) return "Y THEN A   BEFRIEND";
  if (b->order==POINTING) return "L2 TAKE FIND";
  if (b->order==SEARCHING) return "FOLLOW GOLD DUST";
  if (b->walked==TRAIL_FULL) return "Y   SEARCH";
  return b->keeper==me+1 ? "WALK TOGETHER" : "Y   FOLLOW";
}
static void trip_friend(Player *p) {
  int i=trip_grazer();
  if (i<0) { route_line(TEAL,"LOOK FOR A GRAZER NEAR CAMP"); return; }
  const Bond *b=s.herd+i;
  if (!b->order && !p->inv[BUSH] && s.mode!=2) { route_line(GOLD,"R2 MINE A BERRY BUSH"); return; }
  if (b->keeper==me+1 && b->order==LEADING && b->walked<TRAIL_FULL) {
    route_line(GOLD,"WALK WITH %s   %d/16",grazer_name(i),b->walked/128);
    return;
  }
  trip_point(p,s.crit[i].pos,companion(i) ? GOLD : 0xffc288,grazer_name(i),friend_step(i));
}
static void trip_fish(Player *p) {
  if (s.anglers[me].timer) return; // The existing bite meter owns this prompt.
  if (trip_recipe(TRIP_FISH,p)>=0) {
    if (p->inv[BUSH]) trip_craft(material_recipe(BEAN));
    else route_line(GOLD,"R2 MINE A BERRY BUSH FOR SEEDS");
  } else if (p->belt[p->slot]!=BEAN) route_line(TEAL,"SELECT SEEDS   START SELECT A");
  else if (cast_cell(p,aim(p))>=0) route_line(TEAL,"L2 CAST   TAP AGAIN AT THE BITE");
  else {
    Place t=place(s.lagoon ? PIER : FISH_ROUTE+SUNFIN);
    if (!t.name) route_line(TEAL,"AIM AT DEEP WATER   L2 CAST");
    else trip_point(p,v(t.x+.5f,0,t.z+.5f),TEAL,t.name,"FACE WATER   L2 CAST");
  }
}
// The crosshair takes over when it already describes the exact action.
static bool outing_focus(Player *p,Hit h,int target,int water) {
  if (journal.showing || s.loss || builder.on) return false;
  switch (tracked_trip()) {
    case TRIP_FRIEND: return grazer_id(target) && lead_free(me,target) &&
      (companion(target) || p->inv[BUSH] || s.mode==2);
    case TRIP_FISH: return water>=0 && (p->inv[BEAN] || lure() || s.mode==2);
    case TRIP_VILLAGE: return target>=0 && s.crit[target].kind==FARMER &&
      p->belt[p->slot]==BLOCK && p->inv[BLOCK]>=4;
    case TRIP_WINGS: return target>=0 && s.crit[target].kind==MOTH && !bonded(s.crit+target) &&
      p->belt[p->slot]==BUSH && (p->inv[BUSH] || s.mode==2);
    case TRIP_POST: return target<0 && h.k>=0 && world[h.k]==PARCEL;
    default: return false;
  }
}
static bool outing_bearing(Player *p) {
  if (s.loss) return false;
  if (journal.showing && s.tick-journal.earned<105) {
    int n=stamp_count();
    const char *item=n==3 ? "TRAIL TENT" : n==6 ? "GLASS SPIRE" : n==8 ? "GOLD CREST" : NULL;
    route_line(GOLD,"%s   %d/8   %s",item ? "UNLOCKED" : "STAMP",n,
               item ? item : outing_name(journal.latest));
    return true;
  }
  if (!outing_route(tracking)) return false;
  int trip=tracked_trip();
  int wants=outing_mine(p);
  if (wants && mine_here(p)>=0 && (wants!=WANT_EXIT || !at_mine_exit(p))) {
    mine_bearing(p,wants);
    return true;
  }
  int recipe=trip_recipe(trip,p);
  if (trip==TRIP_FRIEND) trip_friend(p);
  else if (trip==TRIP_FISH) trip_fish(p);
  else if (trip==TRIP_LENS) {
    int i=trip_subject();
    if (!lens_ready()) route_line(TEAL,"LOAD THIS ISLAND IN LOCAL PLAY");
    else if (i<0) route_line(GOLD,"START L3   A PHOTO OF A NEW SUBJECT");
    else trip_point(p,s.crit[i].pos,TEAL,subject_label(i),"START L3   A SAVE PHOTO");
  } else if (trip==TRIP_VILLAGE && s.crit[6].kind==FARMER) {
    int i=trip_farmer();
    if (recipe>=0) {
      if (craft_batches(p,recipe,false)) trip_craft(recipe);
      else route_line(GOLD,"R2 MINE STONE   %d/3",p->inv[ROCK]);
    } else trip_point(p,s.crit[i].pos,TEAL,resident(i),
             p->belt[p->slot]==BLOCK ? "L2 GIVE 4 CUT STONE" : "EQUIP CUT STONE");
  } else if (trip==TRIP_WINGS && glowdeep() && wants==WANT_EXIT)
    route_line(GOLD,"R2 MINE BERRIES   %d MORE",2-glow_rank());
  else if (wants && wants!=WANT_EXIT)
    trip_point(p,v(MOUTH+.5f,0,58.5f),wants&WANT_MOTHS ? 0xe3b7ff : 0xffad70,
      wants&WANT_MOTHS ? "MOTHS   GLOWDEEP" : "COPPER   GLOWDEEP","TAKE THE STAIRS");
  else if (recipe>=0) {
    if (craft_batches(p,recipe,false)) trip_craft(recipe);
    else if (recipe==MAKE_BOARD) route_line(GOLD,"R2 MINE CEDAR   DOWN CRAFT PLANKS");
    else route_line(GOLD,"R2 MINE COPPER   %d/%d",p->inv[COPPER],recipes[recipe].a==COPPER ? recipes[recipe].na : recipes[recipe].nb);
  } else if (trip==TRIP_HOME) {
    if (!s.deeds[4]) route_line(TEAL,"%s",p->belt[p->slot]==CHEST ? "L2 PLACE YOUR VAULT" : "EQUIP VAULT   START RIGHT X");
    else route_line(TEAL,"L2 BUILD   %d/12   START L1 PLANS",s.deeds[0]);
  } else if (trip==TRIP_WINGS) route_line(GOLD,"L2 PICK RIPE SUNFRUIT   %d/3",s.deeds[1]);
  else {
    Place t=place(trip_place(trip));
    if (t.name) trip_point(p,v(t.x+.5f,0,t.z+.5f),t.color,t.name,
                           trip==TRIP_POST ? "L2 OPEN" : "L2 TAKE SEAL");
  }
  return true;
}
