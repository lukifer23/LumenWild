#pragma once
// Field Guide articles link to the same selectors as ordinary play.
// Only offer standalone games at the title. Opening a selector never
// confirms a journey, changes the active route or consumes materials.
static bool can_learn(void) {
  return returnto==PAUSED && !client && listenfd<0 && s.mode!=2 && !s.loss &&
         !down(me) && !riding(me) && !aloft(me) && !training && !sky.active;
}
typedef struct { const char *label; int dest,row; } GuideLink;
static GuideLink guide_link(int id) {
  if (returnto==TITLE) {
    switch(id) {
      case 0: case 12: case 36: return (GuideLink){"LEARN TO PLAY",CREATE,1};
      case 3: case 41: return (GuideLink){"PRACTICE RING",PLAY,0};
      case 26: return (GuideLink){"SUNBRACE",PLAY,2};
      case 40: case 43: return (GuideLink){"LANTERN WATCH",PLAY,3};
      case 7: return (GuideLink){"SKY TRAILS",SKY_MAP,0};
      case 25: return (GuideLink){"CONTROLLER",PAD,0};
      case 39: case 47: return (GuideLink){"WORLD SELECT",CREATE,0};
    }
    return (GuideLink){0};
  }
  if (returnto!=PAUSED || riding(me) || aloft(me) || down(me) || s.loss || training || sky.active)
    return (GuideLink){0};
  switch(id) {
    case 1: return (GuideLink){"DAWN OUTING",OUTINGS,TRIP_DAWN};
    case 2: case 20: return (GuideLink){"TOWN OUTING",OUTINGS,TRIP_VILLAGE};
    case 4: return (GuideLink){"COURT MAP",MAP,FROST};
    case 5: if (fern(FERN)) return (GuideLink){"FIND FERN",MAP,GROVE}; break;
    case 6: return (GuideLink){"MAIL OUTING",OUTINGS,TRIP_POST};
    case 8: return (GuideLink){"BUILD PLANS",PLANS,pattern};
    case 9: if (!client && listenfd<0) return (GuideLink){"PALETTE",PALETTE,0}; break;
    case 10: return (GuideLink){"COT RECIPE",BOOK,BED};
    case 11: return (GuideLink){"GUARDIANS",GUARDIANS,0};
    case 12: return (GuideLink){"CREW JOURNAL",MAP,-1};
    case 13: if (!client && listenfd<0 && savefile[0]) return (GuideLink){"PHOTO OUTING",OUTINGS,TRIP_LENS}; break;
    case 14: case 34: if (s.far.layout) return (GuideLink){"FAR SHORES",CROSSINGS,0}; break;
    case 15: return (GuideLink){"MY PLANS",MY_PLANS,0};
    case 16: return (GuideLink){"FISHING OUTING",OUTINGS,TRIP_FISH};
    case 17: return (GuideLink){"GRAZER OUTING",OUTINGS,TRIP_FRIEND};
    case 18: return (GuideLink){"OUTINGS",OUTINGS,-1};
    case 19: return (GuideLink){"RAIL GUIDE",RAIL_BOOK,0};
    case 21: return (GuideLink){"OVEN PLAN",PLANS,KILN};
    case 22: if (has_halls(&s)) return (GuideLink){"VAULT MAP",MAP,-2}; break;
    case 23: return (GuideLink){"SUN LAMP PLAN",PLANS,BEAM_LAMP};
    case 24: return (GuideLink){"TOOL BELTS",BELTS,0};
    case 25: return (GuideLink){"CONTROLLER",PAD,0};
    case 27: return (GuideLink){"MUSIC BOX PLAN",PLANS,CHIMES};
    case 28: return (GuideLink){"GUEST BOOK",GUESTBOOK,0};
    case 29: return (GuideLink){"RUN CLOCK PLAN",PLANS,CLOCK_TILE};
    case 30: case 31: return (GuideLink){"WALL SUPPLIES",PLANS,WALL};
    case 32: case 33: if (s.lagoon || s.far.layout) return (GuideLink){"COVE LOG",COVE_LOG,0}; break;
    case 35: return (GuideLink){"GLASS RECIPE",BOOK,GLASS};
    case 36: return (GuideLink){"BOOTS RECIPE",BOOK,BOOTS};
    case 37: return (GuideLink){"ATLAS",MAP,CAMP};
    case 38: return (GuideLink){"POST PLAN",PLANS,TRAIL_POST};
    case 42: return (GuideLink){"DOOR PLAN",PLANS,ENTRY};
    case 44: case 45: case 46:
      if (s.hollow.built) return (GuideLink){"HOLLOW FERRY",CROSSINGS,1};
      break;
  }
  return (GuideLink){0};
}
