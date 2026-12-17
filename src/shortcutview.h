#pragma once
// Draw only actions that the active screen accepts. This includes
// submenus that share the same page number with their parent.
static const char *shortcut_line(void) {
  if (training || sky.active || s.loss || down(me) || aloft(me)) return NULL;
  if (kitDesk.open) return "L1 BACK";
  switch(page) {
    case PLAY:
      if (riding(me)) return "R1 CENTER VIEW";
      if (draftMode==BOX_MARK) return "R1 RESET CORNERS";
      if (draftMode==STAMP_PLAN) return "R1 MIRROR PLAN";
      if (draftMode) return NULL;
      if (wave_ready(me)) return s.reef.rest[me] ? "WAVE DASH RECHARGING" : "L1 WAVE DASH";
      if (s.cloud.won && !self()->ground && !self()->fly && get(self()->pos)==AIR)
        return s.cloud.spent[me] ? "LAND TO RECHARGE" : "L1 WINDSTEP";
      if (client || listenfd>=0) return toggleSprint ? "L1 TOGGLE SPRINT   R1 RALLY" : "HOLD L1 SPRINT   R1 RALLY";
      return toggleSprint ? "L1 TOGGLE SPRINT   R1 MATCH BLOCK" : "HOLD L1 SPRINT   R1 MATCH BLOCK";
    case PAUSED:
      if (!riding(me) && !client && listenfd<0)
        return builder.on ? "L1 LENS   R1 END BUILD" : "L1 LENS   R1 BUILDER";
      break;
    case MAP:
      if (!cur && !mineMap && s.far.layout)
        return marking ? "R1 ZOOM" : "L1 FAR SHORES   R1 ZOOM";
      break;
    case PLANS: return catalogOrigin>=0 ? "L1 BUILD LIST" : "L1 BUILD LIST   R1 MY PLANS";
    case PALETTE: return "R1 MY PLANS";
    case MY_PLANS:
      if (desk.screen==BROWSE_PLANS && saved_drawing()->form.n)
        return "L1 BUILD LIST   R1 MIRROR";
      break;
    case FIELD_LENS: if (film.screen==COMPOSE) return "L1 TURN LENS   R1 RESET";break;
    case CROSSINGS: return ticket ? "L1 BACK   R1 SKY PORTS" : "L1 BACK";
    case TIDE_LOG:
      if (!tide.tips && tide.tank<0 && (s.lagoon || s.far.layout)) return "R1 COVE LOG";
      break;
    case COVE_LOG: return "R1 BACK";
    case POST_DESK:
      if (signDesk.mode==POST_LIST && post_total()) return "R1 ZOOM";
      if (signDesk.mode==POST_EDIT && signDesk.existing) return "R1 CLEAR SIGN";
      break;
    case BELTS:
      if (rack.page==BELT_SHELF && personal_belt() && belt_choice()->items[0]) return "R1 REMOVE LAYOUT";
      break;
    case BOOK: case BAG: case VAULT:
      if (kitPin.kit.count || (page==BOOK && planReturn>=0)) return "L1 BUILD LIST";
      if (page!=BOOK || (tradeReturn<0 && paletteReturn<0)) return "L1 PLANS";
      break;
  }
  return NULL;
}
static void shortcut_hint(void) {
  const char *line=shortcut_line();
  if (!line) return;
  int y=page==PLAY ? 82 : 214;
  box(4,y,312,19,0x0b192e);
  box(4,y,312,1,TEAL);
  text(12,y+6,GOLD,1,"SELECT HELD");
  text(89,y+6,WHITE,1,"%s",line);
}
