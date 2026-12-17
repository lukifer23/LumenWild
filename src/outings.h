#pragma once
// Listen to authoritative milestones even while in a workbench, album
// or co-op menu. On entry, rejoin or reload, take a silent baseline.
static void outing_feedback(void) {
  if (training || sky.active || (!savefile[0] && !joined) || page==TITLE || page==WAITING ||
      page==LOST_LINK || page==CREATE || s.loss) {
    journal.observing=journal.showing=false;
    return;
  }
  unsigned mask=stamps();
  bool active=journal.observing && s.seed==journal.seed && s.tick-journal.tick<180;
  unsigned added=active ? mask&~journal.done : 0;
  if (!active || s.tick-journal.earned>=105) journal.showing=false;
  journal.observing=true;
  journal.seed=s.seed;
  journal.tick=s.tick;
  journal.done=mask;
  if (outing_route(tracking) && trip_done(tracked_trip()))
    tracking=mine_here(self())>=0 && !at_mine_exit(self()) ? TRACK_PLACE+CAVES : 0;
  if (!added) return;
  for(int i=0;i<TRIP_COUNT;i++) if (added&(1u<<i)) journal.latest=i;
  journal.earned=s.tick;
  journal.showing=true;
  int n=stamp_count();
  // Existing catch, care and camera sounds get the downbeat.
  chime(CHIME_ENTRY,.39f,1.12f,315);
  if (n==3 || n==6 || n==8) {
    chime(CHIME_ENTRY,.37f,1.35f,490);
    chime(CHIME_ENTRY,.32f,1.68f,674);
  }
  if (!client) milestone=true;
}
static int next_outing(void) {
  if (outing_route(tracking) && !trip_done(tracked_trip())) return tracked_trip();
  for (int i=0;i<TRIP_COUNT;i++)
    if (!trip_done(i) && (i!=TRIP_LENS || lens_ready())) return i;
  return !trip_done(TRIP_LENS) ? TRIP_LENS : TRIP_DAWN;
}
static void open_outings(void) {
  journal.returnRow=cur;
  journal.spread=false;
  openpage(OUTINGS);
  cur=next_outing();
  freeze=1;
  cue(FXTurn,.48f,1.02f,0);
}
static void outing_page(int pageId,int row) {
  if (pageId==PLANS) journal.planFrom=cur+1;
  openpage(pageId);
  cur=row;
  freeze=1;
  cue(FXTurn,.47f,1.13f,0);
}
static int reward_plan(void) { return journal.reward ? GLASS_SPIRE : TRAIL_TENT; }
static bool outing_allowed(int i) {
  if (i==TRIP_LENS && !lens_ready()) {
    warn("FIELD LENS   OPEN YOUR ISLAND IN LOCAL PLAY");
    return false;
  }
  return true;
}
static void outing_toggle(int i) {
  if (tracking==trip_route(i)) {
    tracking=0;
    journal.showing=false;
  } else if (trip_done(i)) {
    journal.spread=true;
    journal.reward=stamp_count()>=6;
    cue(FXTurn,.44f,1.21f,0);
    return;
  } else {
    if (!outing_allowed(i)) return;
    select_outing(i);
    lesson_pass(TRIP_LESSON);
  }
  openpage(PLAY);
  freeze=1;
  cue(FXChink,.42f,tracking ? 1.3f : .83f,0);
}
// One definition feeds the X legend and its handler. A stale item or
// target gets rechecked here, then again by the world when used.
enum { TRIP_MAP, TRIP_CARE, TRIP_VIEW, TRIP_SEEDS, TRIP_LOG, TRIP_REEL,
       TRIP_CRAFT, TRIP_EQUIP, TRIP_PLAN, TRIP_CAMERA, TRIP_GUIDE };
typedef struct { int op,item; const char *name; } TripAction;
static TripAction trip_action(int i) {
  Player *p=self();
  bool finished=trip_done(i);
  int recipe=trip_recipe(i,p);
  if (i==TRIP_FISH && s.anglers[me].timer) return (TripAction){TRIP_REEL,0,"RESUME"};
  if (!finished && recipe>=0) return (TripAction){TRIP_CRAFT,recipe,"RECIPE"};
  switch (i) {
    case TRIP_FRIEND: {
      int g=paw_focus(p);
      if (g>=0 && lead_free(me,g)) return (TripAction){TRIP_CARE,g,"CARE"};
      g=trip_grazer();
      if (g>=0) return (TripAction){TRIP_VIEW,g,"GRAZER"};
      break;
    }
    case TRIP_FISH: return finished ? (TripAction){TRIP_LOG,0,"TIDE LOG"} :
      (TripAction){TRIP_SEEDS,BEAN,"SEEDS"};
    case TRIP_HOME:
      if (!s.deeds[4] && p->inv[CHEST]) return (TripAction){TRIP_EQUIP,CHEST,"VAULT"};
      return (TripAction){TRIP_PLAN,finished ? WORKSHED : WALL,"PLANS"};
    case TRIP_VILLAGE:
      if (s.crit[6].kind==FARMER) return finished ? (TripAction){TRIP_GUIDE,2,"TOWNS"} :
        (TripAction){TRIP_EQUIP,BLOCK,"CUT STONE"};
      break;
    case TRIP_WINGS:
      if (glowdeep() && !finished && p->inv[BUSH]) return (TripAction){TRIP_EQUIP,BUSH,"BERRIES"};
      if (!glowdeep() && p->inv[BEAN]) return (TripAction){TRIP_EQUIP,BEAN,"SEEDS"};
      break;
    case TRIP_POST:
      if (original_mail() && finished) return (TripAction){TRIP_GUIDE,1,"JOURNAL"};
      break;
    case TRIP_LENS: return (TripAction){TRIP_CAMERA,0,"LENS"};
    case TRIP_DAWN: {
      int make=beacon_recipe(p);
      return make>=0 ? (TripAction){TRIP_CRAFT,make,"RECIPE"} : (TripAction){TRIP_GUIDE,3,"BEACON"};
    }
  }
  return (TripAction){TRIP_MAP,trip_place(i),"MAP"};
}
static void outing_shortcut(int i) {
  if (!outing_allowed(i)) return;
  TripAction a=trip_action(i);
  if ((client || listenfd>=0) && next.op) { warn("WAIT FOR CREW UPDATE"); return; }
  if ((a.op==TRIP_EQUIP || a.op==TRIP_SEEDS) && !stocked(a.item)) {
    warn("ITEM UNAVAILABLE   CHECK YOUR PACK");
    return;
  }
  if (!trip_done(i) && a.op!=TRIP_VIEW) select_outing(i);
  switch (a.op) {
    case TRIP_CARE: case TRIP_VIEW: grazer_open(a.item,a.op==TRIP_VIEW); return;
    case TRIP_LOG: tide_open(SUNFIN,-1); return;
    case TRIP_REEL: outing_page(PLAY,0); return;
    case TRIP_CRAFT: outing_page(BOOK,a.item); return;
    case TRIP_PLAN: outing_page(PLANS,a.item); previewTurns=0; return;
    case TRIP_CAMERA: open_lens(); return;
    case TRIP_MAP:
      outing_page(MAP,0);
      if (!mineMap && place(a.item).name) selectedPlace=a.item;
      return;
    case TRIP_GUIDE: outing_page(MAP,a.item); return;
    case TRIP_EQUIP: case TRIP_SEEDS:
      openpage(PLAY);
      pattern=SINGLE;
      buildTurns=0;
      freeze=1;
      use_material(a.item);
      cue(FXPack,.46f,1.12f,0);
      return;
  }
}
static bool outing_button(int key) {
  if (page!=OUTINGS) {
    if (page!=PAUSED || key!=14 || training || sky.active || aloft(me) || s.loss || down(me)) return false;
    open_outings();
    return true;
  }
  notice[0]=0;
  if (key==6 || down(me) || s.loss) { outing_page(PLAY,0); return true; }
  if (key==3 || (journal.spread && key==1)) {
    journal.spread=!journal.spread;
    journal.reward=stamp_count()>=6;
    cue(FXTurn,.44f,journal.spread ? 1.2f : .9f,0);
    return true;
  }
  if (key==1 || (key==13 && !journal.spread)) {
    outing_page(PAUSED,min(journal.returnRow,client ? 5 : 6));
    return true;
  }
  int dir=(key==11 || key==9 || key==13) ? -1 : (key==12 || key==10 || key==14) ? 1 : 0;
  if (dir) {
    if (journal.spread) journal.reward^=1;
    else cur=(cur+TRIP_COUNT+dir)%TRIP_COUNT;
    cue(FXClick,.41f,1+.036f*(journal.spread ? journal.reward : cur),0);
  } else if (journal.spread) {
    if (key==0) outing_page(PLANS,reward_plan());
  } else if (!key) outing_toggle(cur);
  else if (key==2) outing_shortcut(cur);
  return true;
}
