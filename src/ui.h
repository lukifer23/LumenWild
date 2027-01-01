#pragma once
#include "draw.h"
#include "copy.h"
#include "contents.h"
static bool clockModifier;
enum {
  TITLE,
  CREATE,
  PLAY,
  PAUSED,
  BAG,
  BOOK,
  VAULT,
  MAP,
  OPTIONS,
  HELP,
  CONNECT,
  WAITING,
  CONFIRM,
  FAILSAVE,
  COPY_SLOT,
  PLANS,
  ISLANDS, GEAR, TALK, PAD, STYLE, SKY_MAP, CREW, MAP_SETUP, CROSSINGS, LOST_LINK, CHARMS, PALETTE, WAYGATES, REST, GUARDIANS, FIELD_LENS, NAME_ENTRY, PORT_LOG, MY_PLANS, TIDE_LOG, COMPANIONS, OUTINGS, RAIL_BOOK, COOKBOOK, NEW_TRAILS, BELTS, STUDIO, GUESTBOOK, COURSE_CARD, COVE_LOG, POST_DESK, MOON_BOARD, CAMP_TOOLS, NIGHT_BOOK, KEEPER_PAGE
};
#include "musicdesk.h"
static const char *shapes[] = {"SINGLE", "ROW", "WALL", "FLOOR", "STAIRS", "GABLE", "DOOR",
  "BOOKSHELF", "OVEN", "ARCH", "BRIDGE", "CLOCK", "MUSIC BOX", "GARDEN", "BAKEHOUSE",
  "LODGE", "PAVILION", "GREENHOUSE", "BERRY ARBOR", "TRAIL POST", "LOOKOUT", "LIGHT PIER",
  "WAYGATE", "NURSERY", "WORKSHED", "BANDSTAND", "PORCH", "SPIRAL",
  "JAY ROOST", "APIARY", "TIDE HUT", "STAR LOFT", "GRAZER DEN", "TRAIL TENT", "GLASS SPIRE",
  "CEDAR RAIL", "RAIL RUN", "SUN RAIL", "BELL STOP",
  "SUN LAMP", "TURN PRISM", "RECEIVER", "SUN ARCH",
  "MOSS MILL", "PIE SHOP", "REEF GALLERY", "MOON STAGE",
  "TIDE WELL", "SUN ORGAN", "SONGBIRD NEST", "HERB RANGE",
  "RUN CLOCK", "BELL TILE", "SPRING MAT", "BELL YARD", "KITE JUMP", "SKY CROWN", "TIDAL DECK",
  "WATCHFIRE", "SPIKE ROW", "DART POST", "CRUSHER GATE"};
_Static_assert(LEN(shapes)==PLAN_COUNT,"plan names");
enum { HAND_FREE, FIRST_MARK, BOX_MARK, STAMP_PLAN };
static int draftMode,personalSlot,catalogOrigin=-1;
static void rename_drawing(const char *name);
static void drafting_hud(Player *p);
static int pattern, tracking, crewCheck, lastShownDeath=-1;
// Reserve the top half of a local route byte for the moving targets.
// The beacon keeps its original code so its Atlas toggle is shared.
enum { LINE_ROUTE=127, TRIP_ROUTE=128, VISIT_ROUTE=LINE_ROUTE-DISHES, VAULT_ROUTE=VISIT_ROUTE-HALLS,
       SHELL_ROUTE=VAULT_ROUTE-COVES*(YOUNG+1), HOLLOW_ROUTE=SHELL_ROUTE-SHORES };
static bool tracks_hollow(int n) { return (unsigned)(n-HOLLOW_ROUTE)<SHORES; }
static bool shell_route(int n) { return (unsigned)(n-SHELL_ROUTE)<COVES*(YOUNG+1); }
static int family_route(int n) { return (n-SHELL_ROUTE)/(YOUNG+1); }
static int tracked_shell(int n) { return (n-SHELL_ROUTE)%(YOUNG+1); }
static int to_shell(int c,int j) { return SHELL_ROUTE+c*(YOUNG+1)+j; }
static bool vault_route(int n) { return (unsigned)(n-VAULT_ROUTE)<HALLS; }
static int trip_route(int i) { return i==TRIP_DAWN ? 3 : TRIP_ROUTE+i; }
static bool outing_route(int n) { return (unsigned)(n-TRIP_ROUTE)<TRIP_DAWN; }
static int tracked_trip(void) {
  return tracking==3 ? TRIP_DAWN : outing_route(tracking) ? tracking-TRIP_ROUTE : -1;
}
static int trip_place(int trip);
static int outing_mine(Player *p);
static int trip_recipe(int trip,Player *p);
static bool outing_bearing(Player *p);
static bool outing_focus(Player *p,Hit h,int target,int water);
static const char *friend_step(int i);
static struct {
  D seed,tick,earned;
  unsigned done;
  int returnRow,reward,latest,planFrom;
  bool showing,observing,spread;
} journal;
static int buildTurns,previewTurns,planItem,planReturn=-1,tradeReturn=-1,giftReturn=-1;
static int paletteBack,paletteReturn=-1;
static bool palettePlans;
static int pinnedRecipe=-1,lastIsland,vaultReturn=-1;
typedef struct { char name[ISLE_NAME]; Design form; } Drawing;
typedef struct {
  Kit kit;
  int turns,drawing;
  Drawing copy;
} BuildPin;
static BuildPin kitPin;
static struct { int page,row; bool filtered; } planBack;
static struct {
  bool open;
  BuildPin shown;
  int selected;
  D quote;
  char hint[52];
} kitDesk;
static bool has_pin(void) { return pinnedRecipe>=0 || kitPin.kit.count; }
static bool kit_hud(Player *p,Hit h);
static bool kit_interrupted(void) {
  return self()->hurt && s.impact[me].cause && s.tick-s.impact[me].hurtTick<30;
}
static bool store_kit_pin(void);
static void load_kit_pin(void);
static bool remember_route(void);
static bool keeper_available(void);
static void reset_flight(void);
static void resume_combat(void);
static void restore_route(bool fresh);
static const char *cause_name[]={"","HARD LANDING","OUT OF AIR","STARVATION","WISP STRIKE","GUARDIAN","BURNED"};
enum { FPS_NATIVE, FPS_HALF, FPS_COUNT };
static int frameRate=FPS_NATIVE;
static bool filtered, invertLook, rawCamera, manualAim, toggleSprint;
static bool sprintOn, idleTracking, keepRunning;
static D lastInput;
typedef struct { int intent, target; bool following; } Stroke;
static Stroke stroke;
static int page, cur, returnto, slot = 1, mode, guest = 1, hosting, freeze,
                                addr[] = {192, 168, 36, 1};
static char basepath[600], notice[44];
static D seed = 1701;
static const char *land_title(D key) { return newLand ? landNames[newLand] : island_name(key); }
static Cmd next;
static int occupied, destination, newLayout, newRules, copyLayout;
static bool copyLine;
static D copyTrails;
static bool copyHalls,copyHollows,copyDark,copyUnder,copyRaids;
static D preview_sum;
static State info;
static char newName[ISLE_NAME];
static D slotMap[HOME_SIDE][HOME_SIDE];
static void survey_slot(const State *saved,D map[HOME_SIDE][HOME_SIDE]);
static void slotinfo(void) {
  occupied = 0;
  if (!basepath[0])
    return;
  char path[640];
  snprintf(path,sizeof path,"%s/isle%d.lw",basepath,slot);
  occupied=read_slot(path,&info);
  if (occupied>0) {
    Head header;
    memcpy(&header,packet,sizeof header);
    preview_sum=header.sum;
    survey_slot(&info,slotMap);
  }
}
static const char *slot_state(void) {
  return occupied==PENDING ? "PENDING" : occupied==BACKUP ? "BACKUP" : "SAVED";
}
#include "hudstyle.h"
#include "footpath.h"
#include "trailglow.h"
#include "lightview.h"
#include "mineguide.h"
static void open_chart(void);
#include "lessons.h"
static void openpage(int i) {
  lesson_page(i);
  if (i==TITLE) memset(&coach,0,sizeof coach);
  kitDesk.open=false;
  stroke=(Stroke){0};
  sprintOn=false;
  idleTracking=false;
  if (builder.on) end_stroke();
  if (draftMode && i!=PLAY) {
    draftMode=HAND_FREE;
    builder.on=false;
  }
  indexCursor=catalogOrigin=-1;
  if(i!=PLANS && i!=BOOK && i!=MY_PLANS && !(i==NAME_ENTRY && page==MY_PLANS)) planBack.page=0;
  if (i!=BOOK) paletteReturn=-1;
  if (i!=PLANS && i!=BOOK) { palettePlans=false; journal.planFrom=0; giftReturn=vaultReturn=-1; }
  if (i==PLAY) ribbon=(HudMemory){0};
  if (i==MAP) open_chart();
  if (i!=BOOK) planReturn=tradeReturn=-1;
  if (i==PLANS) { previewTurns=buildTurns; planItem=0; }
  if (i == TITLE) {
    memset(&journal,0,sizeof journal);
    personalSlot=0;
    close_builder();
    pattern = tracking = buildTurns = 0;
    newLayout=newRules=copyLayout=0;
    memset(newName,0,sizeof newName);
    pinnedRecipe=-1;
    kitPin=(BuildPin){0};
    lastShownDeath=-1;
  }
  if (i == CREATE)
    slotinfo();
  filtered=false;
  // A quick tab change or return to play must not discard a queued co-op action.
  bool preserve=(client || listenfd>=0) && ((page>=BAG && page<=VAULT) || page==GEAR || page==CHARMS || page==STYLE || page==TALK || page==GUARDIANS || page==BELTS) &&
                (i==PLAY || i==GEAR || i==CHARMS || i==STYLE || i==PLANS || i==BELTS || (i>=BAG && i<=VAULT));
  if((client || listenfd>=0) && (next.op==PREPARE_KIT || next.op==TURTLE_CALL || next.op==MOON_PLAY) && i!=TITLE && i!=LOST_LINK) preserve=true;
  page = i;
  cur = i==BAG ? max(0,self()->belt[self()->slot]-1) :
        i==BOOK ? bench_focus(self()) : 0;
  if ((i>=BAG && i<=VAULT) || i==GEAR) self()->ttl=0;
  if (preserve) { notice[0]=0; return; }
  memset(&next, 0, sizeof next);
  next.slot = -1;
  notice[0] = 0;
}
static const char *title[] = {"LOCAL WORLD", "HOST CO-OP", "JOIN A WORLD",
                              "FIELD GUIDE", "SETTINGS",   "EXIT"};
static const char *pausemenu[] = {
    "BACK TO GAME",   "OPEN MAP",   "FIELD GUIDE",   "SETTINGS",
    "RECALL TO CAMP", "SAVE WORLD", "SAVE AND LEAVE"};
static const char *labels[] = {"",
                               "WORLD SELECT",
                               "",
                               "CAMP MENU",
                               "PACK",
                               "WORKBENCH",
                               "SHARED VAULT",
                               "ATLAS",
                               "OPTIONS",
                               "FIELD GUIDE",
                               "WIRED AND LAN",
                               "LINKING",
                               "LEAVE UNSAVED",
                               "SAVE FAILED",
                               "COPY WORLD",
                               "BUILD PLANS", "ISLANDS", "GEAR", "TALK", "CONTROLLER", "OUTFITS", "SKY TRAILS", "CREW", "WORLD SIZE", "FAR SHORES", "LINK LOST", "CHARMS", "BUILDER"};
static int entries(void) {
  switch (page) {
  case TITLE:
    return LEN(title);
  case CREATE:
    return occupied ? 4 : 5;
  case PAUSED:
    return client ? 6 : 7;
  case BAG:
  case VAULT:
    return ITEMS - 1;
  case CHARMS: return FOCUS_COUNT;
  case GEAR: return LEN(gear);
  case STYLE: return style_count();
  case BOOK:
    return LEN(recipes);
  case CONNECT:
    return 7;
  case OPTIONS:
    return 15;
  case CONFIRM:
  case FAILSAVE:
    return 2;
  default:
    return 1;
  }
}
static void warn(const char *w) { snprintf(notice, sizeof notice, "%s", w); }
static void front(void) {
  bool noteOk=page==CONFIRM || remember_route();
  reset_flight();
  training=false;
  watchRun=(LanternWatch){0};
  memset(motion,0,sizeof motion);
  memset(pawPoses,0,sizeof pawPoses);
  swing=windup=followThrough=equipDip=offering=0;
  struck=placed=0;
  mining=false;
  netreset();
  closeworld();
  generate(1701, 0);
  openpage(TITLE);
  if (!noteOk) warn("WORLD SAVED   GUIDE SETTINGS NOT SAVED");
  freeze = 0;
}
#include "arena.h"
#include "islands.h"
#include "mapsetup.h"
// A retry preserves the result and opens a new slot for the same seed.
// Hosting is restarted only after the player confirms in world select.
static void finish_rush(bool retry) {
  if (!client && dirty && !savegame()) { openpage(FAILSAVE); return; }
  D original=s.seed;
  int layout=s.far.layout,rules=s.far.rules,land=s.land.style;
  bool local=!client;
  front();
  if (!retry || !local) return;
  int id=next_empty(slot);
  if (id) {
    slot=id;
    mode=3;
    seed=original;
    newLayout=layout;
    newRules=rules;
    newLand=land;
    openpage(CREATE);
    cur=entries()-1;
    warn("RETRY SAME SEED - RESULT KEPT");
    return;
  }
  warn("RESULT KEPT - NO EMPTY SLOTS");
}
static void launch(void) {
  if (occupied<0) { warn("UNREADABLE SAVE - SLOT PROTECTED"); return; }
  if (hosting) {
    listenfd = listener(PORT, crewCheck ? "127.0.0.1" : "0.0.0.0");
    if (listenfd < 0) {
      warn("PORT BUSY");
      return;
    }
  }
  int r = open_snapshot(basepath,slot,mode,seed,occupied,preview_sum,true);
  if (r < 0) {
    closeworld();
    netreset();
    if (r==-3) {
      openpage(CREATE);
      warn("SLOT CHANGED - CHECK BEFORE PLAY");
    } else warn(r == -2 ? "SAVE SLOT ALREADY OPEN" : "CANNOT OPEN - CHECK SAVES");
    return;
  }
  if (!r) memcpy(s.name,newName,sizeof newName);
  if (!r && (mode==0 || mode==3)) s.wild.rules=DARK_READY|DARK_WILDS;
  if (!r && ((newLayout && !expand_world(newLayout,world_rules(mode,newRules))) || !savegame())) {
    closeworld();
    netreset();
    warn("CANNOT SAVE - CHECK SPACE");
    return;
  }
  restore_route(!r);
  resume_combat();
  if (!movedOnLoad && (!coach.active || r || badmain || occupied==PENDING)) msg(self(), occupied==PENDING ? "RECOVERED INTERRUPTED SAVE" : badmain ? "RECOVERED BACKUP"
              : r     ? "WELCOME BACK"
              : s.far.layout ? "SELECT ATLAS   START R1 CREW SAVES"
                      : "SELECT MAP   DOWN CRAFT   X PACK");
  openpage(PLAY);
  freeze = 1;
}
static int nav(int delta) { return (cur + delta + entries()) % entries(); }
#include "inventory.h"
#include "focuspanel.h"
static void sendop(int op, int item) {
  if (!client && listenfd < 0 && op != RECALL) {
    if (!s.loss) {
      int ladders=self()->inv[STEPS];
      command(self(), op, item);
      if (op==EQUIP && item==STEPS && self()->belt[self()->slot]==STEPS) lesson_pass(EQUIP_LESSON);
      if ((op==CRAFT || op==CRAFT_FIVE) && self()->inv[STEPS]>ladders) lesson_pass(CRAFT_LESSON);
      dirty = true;
    }
    return;
  }
  next.op = op;
  next.item = item;
}
#include "beacon.h"
#include "supperpath.h"
#include "chart.h"
#include "linepath.h"
#include "crossings.h"
#include "notebook.h"
#include "planbook.h"
#include "kitprefs.h"
#include "trialbook.h"
#include "watchbook.h"
#include "toolbelts.h"
#include "recordcase.h"
#include "airtrail.h"
#include "crew.h"
#include "workshop.h"
#include "palette.h"
#include "gatemap.h"
#include "bedtime.h"
#include "talk.h"
#include "huntpanel.h"
#include "underhud.h"
#include "raidhud.h"
#include "stickprofile.h"
static void optionspath(char *p) { snprintf(p, 650, "%s/settings", basepath); }
static bool prefs(bool save) {
  char filename[650];
  optionspath(filename);
  if (save)
    mkdir(basepath, 0700);
  if (save) {
    // A power interruption must leave either the old or new settings readable.
    char temp[680];
    snprintf(temp,sizeof temp,"%s.XXXXXX",filename);
    int fd=mkstemp(temp);
    if (fd<0) { warn("SETTINGS NOT SAVED"); return false; }
    bool ok=dprintf(fd,"%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n", hd, farclip, sense, sound,
        showfps, third, music, frameRate, invertLook, rawCamera, manualAim, toggleSprint, keepRunning, hudStyle, hideLights)>0 &&
        write_sticks(fd) && !fsync(fd);
    if (close(fd) || !ok || rename(temp,filename)) {
      unlink(temp);
      warn("SETTINGS NOT SAVED");
      return false;
    }
    if (!sync_folder(basepath)) warn("CHECK SETTINGS AFTER RESTART");
    return true;
  }
  padProfile=factoryPad;
  FILE *f = fopen(filename,"r");
  if (f) {
    int a, b, c, d, e;
    if (fscanf(f, "%d %d %d %d %d", &a, &b, &c, &d, &e) == 5) {
      hd = !!a;
      farclip = limit(b, 16, 56);
      sense = limit(c, 1, 10);
      sound = limit(d, 0, 10);
      showfps = !!e;
      int cameraMode;
      third = fscanf(f, "%d", &cameraMode) == 1 && cameraMode != 0;
      int volume;
      music = fscanf(f, "%d", &volume) == 1 ? limit(volume, 0, 10) : (sound ? 7 : 0);
      int flag;
      frameRate=fscanf(f,"%d",&flag)==1 && (unsigned)flag<FPS_COUNT ? flag : FPS_NATIVE;
      invertLook=fscanf(f,"%d",&flag)==1 && flag!=0;
      rawCamera=fscanf(f,"%d",&flag)==1 && flag!=0;
      manualAim=fscanf(f,"%d",&flag)==1 && flag!=0;
      toggleSprint=fscanf(f,"%d",&flag)==1 && flag!=0;
      keepRunning=fscanf(f,"%d",&flag)==1 && flag!=0;
      hudStyle=fscanf(f,"%d",&flag)==1 && (unsigned)flag<HUD_COUNT ? flag : HUD_FIELD;
      hideLights=fscanf(f,"%d",&flag)==1 && flag==1;
      read_sticks(f);
    }
    fclose(f);
  }
  return true;
}
static void menu(int dy, int dx, int ok, int back, int tab) {
  if (page == PLAY)
    return;
  if (page==REST) { rest_action(ok,back,millis()); return; }
  if (page==GUARDIANS) { hunt_menu(dy,dx,ok,back,tab); return; }
  if (page==WAYGATES) { gate_action(dy,dx,ok,back,tab); return; }
  if (page==PALETTE) { palette_action(dy,dx,ok,back,tab); return; }
  if (page==SKY_MAP) { choose_circuit(dy,dx,ok,back,tab); return; }
  if (page==ISLANDS) { choose_island(dy,dx,ok,back,tab); return; }
  if (page == WAITING) {
    if (back)
      front();
    return;
  }
  if (page==PLANS) {
    if (back && giftReturn>=0) {
      if (resident_contact(self(),aim(self()))==speaker) {
        tradeReturn=giftReturn;
        back_to_trade();
      } else {
        openpage(PLAY);freeze=1;
        msg(self(),"MOVE CLOSER TO RESUME THE VISIT");
      }
      return;
    }
    if(back && vaultReturn>=0) {
      int room=vaultReturn;
      openpage(MAP);vault_page();vaultRoom=room;
      return;
    }
    if (back && journal.planFrom) {
      int row=journal.planFrom-1;
      openpage(OUTINGS);
      cur=row;
      return;
    }
    if(back && planBack.page) {
      int origin=planBack.page;
      planBack.page=0;
      openpage(origin);
      cur=planBack.row;
      filtered=planBack.filtered;
      return;
    }
    if (back) { openpage(PAUSED); return; }
    if (dx || dy) {
      cur=(cur+dy+4*dx+LEN(shapes))%LEN(shapes);
      notice[0]=0;
    }
    if (tab) { previewTurns=(previewTurns+1)%4; notice[0]=0; }
    if (ok) select_plan();
    return;
  }
  if (page==MAP && !cur && (marking || ok || dy || tab)) {
    chart_input(dy,dx,ok,back,tab); return;
  }
  if (page==MAP && cur==1 && tab && next_parcel()>=0) {
    tracking=tracking==TRACK_PLACE+PARCELS ? 0 : TRACK_PLACE+PARCELS;
    return;
  }
  if (page==MAP && cur==3 && tab && (!s.won || (s.court[0] && s.seals<4))) {
    tracking=tracking==3 ? 0 : 3;
    return;
  }
  if (page == MAP && cur==2 && tab && s.crit[6].kind==FARMER) {
    tracking=tracking>=3 ? 1 : (tracking+1)%3;
    return;
  }
  if(page==HELP && (tab || indexCursor>=0)) {
    if(indexCursor<0) indexCursor=guide_position(cur);
    else if(ok || back || tab) {
      if(ok) cur=contents[indexCursor].id;
      indexCursor=-1;
    } else indexCursor=(indexCursor+dy+dx*GUIDE_ROWS+GUIDE_PAGES)%GUIDE_PAGES;
    return;
  }
  if (page == HELP || page == MAP) {
    int pages=page==HELP ? GUIDE_PAGES : 4;
    if (dx || dy || tab)
      cur = (cur + (dx<0 || dy<0 ? pages-1 : 1)) % pages;
    if (page==MAP && cur==1) lesson_pass(JOURNAL_LESSON);
    if(ok || back) {
      bool book=page==HELP;
      openpage(returnto);
      if(book && (returnto==TITLE || returnto==PAUSED)) cur=returnto==TITLE ? 3 : 2;
    }
    return;
  }
  if (page==TALK) { talk_menu(dy,ok,back,tab); return; }
  if (page==STYLE) {
    if (back) { openpage(GEAR); cur=gearRow; }
    else if (ok) sendop(DRESS,style_id(cur));
    else if (dy || dx) { cur=nav(dy ? dy : dx); self()->ttl=0; }
    return;
  }
  if (page==CHARMS) {
    if (back || dx) { openpage(GEAR); cur=focusRow; }
    else if (dy) { cur=nav(dy); self()->ttl=0; }
    else if (ok) sendop(TUNE,cur);
    return;
  }
  if (page==GEAR) {
    if (dx) { focusRow=cur; openpage(CHARMS); cur=s.journey.charm[me].equipped; self()->ttl=0; }
    else if (back) { openpage(PLAY); freeze=1; }
    else if (tab) openpage(BAG);
    else if (ok) sendop(FIT,cur);
    else if (dy) { cur=nav(dy); self()->ttl=0; }
    return;
  }
  if (page==BAG && tab) { openpage(GEAR); return; }
  if (page==BOOK && tab) {
    if (inventory_move(0)) {
      pinnedRecipe=pinnedRecipe==cur ? -1 : cur;
      kitPin=(BuildPin){0};
      self()->ttl=0;
    }
    return;
  }
  if (page == BAG || page == BOOK || page == VAULT) {
    if (back) {
      if (page==BOOK && paletteReturn>=0) {
        int selected=paletteReturn;
        openpage(PALETTE);
        cur=selected;
        return;
      }
      if (page==BOOK && tradeReturn>=0) { back_to_trade(); return; }
      if (page==BOOK && planReturn>=0) {
        int id=planReturn,angle=previewTurns,material=planItem;
        openpage(PLANS);
        cur=id; previewTurns=angle; planItem=material;
        return;
      }
      openpage(PLAY);
      freeze = 1;
      return;
    }
    if (tab || dx) {
      openpage(BAG + (page - BAG + (dx < 0 ? 2 : 1)) % 3);
      return;
    }
    if (!inventory_move(dy)) return;
    if (ok) {
      sendop(page == BAG            ? EQUIP
             : page == BOOK         ? CRAFT
             : self()->inv[cur + 1] ? STORE
                                    : TAKE,
             page == BOOK ? cur : cur + 1);
    }
    return;
  }
  if (dy) {
    cur = nav(dy);
    notice[0] = 0;
  }
  if (page == TITLE) {
    if (back) {
      cur = 5;
      return;
    }
    if (!ok)
      return;
    switch (cur) {
    case 0:
    case 1:
      hosting = cur;
      openpage(CREATE);
      break;
    case 2:
      openpage(CONNECT);
      break;
    case 3:
    case 4:
      returnto = TITLE;
      openpage(cur == 3 ? HELP : OPTIONS);
      break;
    case 5:
      done = 1;
      break;
    }
    return;
  }
  if (page == COPY_SLOT) {
    if (back) {
      openpage(CREATE);
      return;
    }
    if (dx) {
      destination = (destination - 1 + dx + SLOTS) % SLOTS + 1;
      notice[0] = 0;
    } else if (ok) {
      D add=copyTrails|(copyHalls ? ADD_HALLS : 0)|(copyHollows ? ADD_HOLLOWS : 0)|(copyDark ? ADD_DARK : 0)|(copyUnder ? ADD_UNDER : 0)|(copyRaids ? ADD_RAIDS : 0);
      const char *error = add ?
        copy_projects(basepath,slot,destination,occupied,preview_sum,copyLayout,copyLine,add) : copyLine ?
        copy_options(basepath,slot,destination,occupied,preview_sum,copyLayout,true) : copyLayout ?
        copy_slot_as(basepath,slot,destination,occupied,preview_sum,copyLayout) :
        copy_slot(basepath,slot,destination,occupied,preview_sum);
      if (error)
        warn(error);
      else {
        slot = destination;
        openpage(CREATE);
        cur = 3;
        warn("COPIED - ORIGINAL UNCHANGED");
      }
    }
    return;
  }
  if (page == CREATE) {
    if (tab && occupied > 0 && !back) {
      destination=next_empty(slot);
      if (destination) { copyRaids=copyUnder=copyDark=copyHollows=copyHalls=false; copyLine=false; copyLayout=0; copyTrails=0; openpage(COPY_SLOT); return; }
      warn("NO EMPTY SLOTS");
      return;
    }
    if (back) {
      openpage(TITLE);
      return;
    }
    if (dx || ok) {
      int a = dx ? dx : 1;
      if (cur == 0) {
        slot = adjacent_slot(slot,a);
        slotinfo();
        notice[0] = 0;
      }
      if (occupied && cur > 0 && cur < 3)
        return;
      if (cur == 1)
        mode = (mode + a + 4) % 4;
      if (cur == 2)
        seed = ok ? hash(millis()) % 999999 : (seed + a + 1000000) % 1000000;
      if (!occupied && cur == 3) {
        // The four older lands follow the seed, so choosing one moves it.
        int land=((newLand ? newLand : landform(seed))+a+LANDS)%LANDS;
        newLand=land<EMBERFALL ? 0 : land;
        if (!newLand) seed=seed/4*4+(land+1)%4;
      }
      if (cur == entries()-1 && ok)
        launch();
    }
    return;
  }
  if (page == PAUSED) {
    if (tab) {
      third = !third;
      openpage(PLAY);
      prefs(true);
      freeze = 1;
      return;
    }
    if (back || (!cur && ok)) {
      openpage(PLAY);
      freeze = 1;
      return;
    }
    if (!ok)
      return;
    if (cur <= 3) {
      returnto = PAUSED;
      openpage(cur == 1 ? MAP : cur == 2 ? HELP : OPTIONS);
    } else if (cur == 4) {
      openpage(PLAY);
      sendop(RECALL, 0);
    } else if (client)
      front();
    else if (!savegame())
      openpage(FAILSAVE);
    else if (cur == 6)
      front();
    else
      warn(remember_route() ? "SAVED" : "WORLD SAVED   GUIDE SETTINGS NOT SAVED");
    return;
  }
  if (page == FAILSAVE || page == CONFIRM) {
    if (back || (ok && !cur))
      openpage(PAUSED);
    else if (ok && cur == 1) {
      if (page == FAILSAVE)
        openpage(CONFIRM);
      else
        front();
    }
    return;
  }
  if (page == OPTIONS) {
    if (back || (ok && cur == entries()-1)) {
      openpage(returnto);
      prefs(true);
      return;
    }
    if (!dx && !ok)
      return;
    if (!dx)
      dx = 1;
    switch (cur) {
    case 0:
      hd = !hd;
      break;
    case 1:
      farclip = limit(farclip + dx * 4, 16, 56);
      break;
    case 2:
      sense = limit(sense + dx, 1, 10);
      break;
    case 3:
      sound = limit(sound + dx, 0, 10);
      break;
    case 4:
      showfps = !showfps;
      break;
    case 5:
      third = !third;
      break;
    case 6:
      music = limit(music + dx, 0, 10);
      break;
    case 7: frameRate=(frameRate+FPS_COUNT+dx)%FPS_COUNT; break;
    case 8: invertLook=!invertLook; break;
    case 9: rawCamera=!rawCamera; break;
    case 10: manualAim=!manualAim; break;
    case 11: toggleSprint=!toggleSprint; break;
    case 12: keepRunning=!keepRunning; break;
    case 13: hudStyle=(hudStyle+dx+HUD_COUNT)%HUD_COUNT; break;
    }
    return;
  }
  if (page == CONNECT) {
    if (back) {
      openpage(TITLE);
      return;
    }
    if (dx || ok || tab) {
      int d = dx ? dx : 1;
      if (cur == 0)
        guest = (guest + 2 + d) % 3 + 1;
      else if (cur <= 4)
        addr[cur - 1] = (addr[cur - 1] + 256 + d * (tab ? 10 : 1)) % 256;
      else if (ok) {
        char ip[32];
        snprintf(ip, sizeof ip, "%d.%d.%d.%d", addr[0], addr[1], addr[2],
                 addr[3]);
        int usb = cur == 6;
        if (join(usb ? "127.0.0.1" : ip, usb ? PORT + 1 : PORT, guest))
          openpage(WAITING);
        else
          warn("CONNECTION FAILED");
      }
    }
  }
}
static void harbor_button(int x,int y,const char *key,const char *name,D accent) {
  int w=6*strlen(key)+8;
  box(x,y+1,w,9,lit(accent,138)); box(x+1,y,w-2,11,accent);
  text(x+4,y+2,INK,1,"%s",key);
  text(x+w+5,y+2,WHITE,1,"%s",name);
}
static void row(int i, int y, const char *label, const char *value) {
  if (i == cur) {
    box(45, y - 4, 230, 15, 0x27485e);
    box(45, y - 4, 3, 15, TEAL);
  }
  text(54, y, cur == i ? GOLD : WHITE, 1, "%s", label);
  text(266 - 6 * strlen(value), y, cur == i ? TEAL : DIM, 1, "%s", value);
}
#include "courtguide.h"
#include "vaultguide.h"
#include "shelltrail.h"
static void trail(Player *p) {
  if (s.far.layout && (ferry_bearing(p) || coast_bearing(p))) return;
  if(shell_bearing(p)) return;
  if(vault_bearing(p)) return;
  int i=court_at(fl(p->pos.x),fl(p->pos.z));
  if(court_guide(p,i)) return;
  if ((tracking==LINE_ROUTE || line_way_out()) && by_line(p)) {
    line_bearing(p);
    return;
  }
  if (tracking==LINE_ROUTE && has_line(&s)) {
    if(mine_here(p)>=0) mine_bearing(p,WANT_DEPOT);
    else bearing(p,(Place){MOUTH,59,GOLD,"GLOWDEEP STAIRS"});
    return;
  }
  if (outing_bearing(p)) return;
  if (visit_route(tracking)) { supper_bearing(p); return; }
  if (tracking>=TRACK_PLACE) {
    if (tracking==TRACK_PLACE+CAVES && mine_here(p)>=0 && !at_mine_exit(p)) {
      mine_bearing(p,WANT_EXIT);
      return;
    }
    Place t=place(tracking-TRACK_PLACE);
    if (t.name) bearing(p,t);
    else tracking=0;
    return;
  }
  if (tracking==3) {
    if (!s.loss && (!s.won || (s.court[0] && s.seals<4))) {
      beacon_course(p);
    }
    return;
  }
  if (!tracking || s.crit[6].kind!=FARMER) return;
  int town=tracking-1,stage=s.trust[town];
  const Project *job=stage<LEN(projects) ? projects+stage : NULL;
  int id=6+town*2;
  V goal=job ? s.crit[id+(job->role==BAKER)].pos : v(village_x(id)+.5f,18,64.5f);
  WalkCue cue=walk_toward(p,goal,1);
  float angle=cue.turn;
  int distance=cue.steps;
  const char *turn=distance<2 ? "HERE" : fabsf(angle)<.18f ? "AHEAD" : angle<0 ? "LEFT" : "RIGHT";
  if (!job) {
    route_line(GOLD,"%s FAIR %s %d   %s",town ? "EAST":"WEST",turn,distance,
         night_market(town) ? "OPEN" : "AFTER DARK");
    return;
  }
  Trade t=job->deal;
  route_line(p->inv[t.pay]>=t.cost ? TEAL : GOLD,"%s %s %d   %s %d/%d",
       resident(id+(job->role==BAKER)),turn,distance,names[t.pay],p->inv[t.pay],t.cost);
}
#include "interaction.h"
#include "feedback.h"
#include "instruments.h"
#include "mirrorhud.h"
#include "watchhud.h"
#include "belt.h"
#include "runhud.h"
static void gather_brackets(AimPixel cursor);
// Resolve the focus and route once for both the 3D guide and the HUD.
typedef struct { Hit hit; int target,water; bool focused; } HudAim;
static HudAim prepare_hud(void) {
  Player *p=self();
  needle=(RouteArrow){0};
  if((training && (ring_over() || arena.paused)) ||
     (!s.loss && (down(me) || s.far.time[me] || draftMode))) return (HudAim){0};
  Hit h=aim(p);
  int target=attack_target(p,h);
  int water=target<0 ? cast_cell(p,h) : -1;
  bool focused=outing_route(tracking) && outing_focus(p,h,target,water);
  if(!training && !challenging(me) && (!builder.on || s.loss) && !s.loss && s.runs.run[me].mode)
    race_bearing(p,s.runs.run[me]);
  else if(!training && !challenging(me) && (!builder.on || s.loss) && !focused) trail(p);
  return (HudAim){h,target,water,focused};
}
static void hud(Player *cam,bool external,HudAim focusAim) {
  Player *p = self();
  if (mirror_trial()) { mirror_hud();return; }
  if (training && (ring_over() || arena.paused)) { ring_hud(); return; }
  if (down(me) && !s.loss) { respawn_card(p); return; }
  if (s.far.time[me] && !s.loss) { channel_hud(p); return; }
  if (draftMode && !s.loss) { drafting_hud(p); return; }
  Hit h=focusAim.hit;
  bool focused=focusAim.focused;
  int target=focusAim.target,water=focusAim.water;
  bool cast=water>=0;
  Interaction use=interaction(p,h,target,water);
  int hello=use.action==Y_TRADE ? use.target : -1;
  if (builder.on && !s.loss) builder_hud(p);
  // Keep the compass, but give the resident one clear prompt when
  // we are close enough to hand over the tracked dish.
  int signId=use.action==Y_POST ? post_index(use.target) : -1;
  if (signId>=0 && tracking==TRACK_PLACE+POST_ROUTE+signId) needle.line[0]=0;
  if (hello>=6 && tracking==VISIT_ROUTE+hello-6 && can_share(hello)) needle.line[0]=0;
  const char *bridgeHint=target<0 ? weir_prompt(p,h) : NULL;
  if (bridgeHint && needle.focus && locked_court(WEIR) && deck_count()<3)
    route_line(GOLD,"CEDAR WEIR   BRIDGE %d/3",deck_count());
  if (needle.focus && target<0 && h.k==needle.focus-1 && needle.arriving) {
    // The reticle owns the L2 prompt. Use the upper line for context.
    int i=court_at(h.k%W,h.k/W%W);
    if (i>=0 && world[h.k]==RELIC) route_line(TEAL,"%s   %s",courts[i],boons[i]);
    if (i>=0 && rune(world[h.k])) {
      if (i==ECHO) route_line(GOLD,"ECHO HALL   NOTE %d OF 3",bells_lit(i)+1);
      else if (i==PEARL) route_line(TEAL,"PEARL WELL   HOLD A TO SURFACE");
      else if (i==WEIR) route_line(GOLD,"CEDAR WEIR   BRIDGE COMPLETE");
      else route_line(GOLD,"FROST SPIRE   TOP STEP");
    }
  }
  if (needle.line[0]) caption(50,needle.color,needle.line);
  bool collecting=false;
  if (!builder.on && !s.loss && !training && !challenging(me)) {
    if(pinnedRecipe>=0) recipe_hud(p,pinnedRecipe);
    else if(kitPin.kit.count && !s.runs.run[me].mode && !kit_interrupted() && target<0 && hello<0 &&
            !s.anglers[me].timer && !cast && use.action!=Y_PILOT && use.action!=Y_ROOM && use.action!=Y_POST && use.action!=Y_SHELL && use.action!=Y_MOON)
      collecting=kit_hud(p,h);
  }
  if (diskFault || writer.thread) {
    box(5,32,67,13,INK);
    text(9,35,diskFault ? PINK : GOLD,1,"%s",diskFault ? "SAVE ERROR" : "SAVING...");
  }
  Angler a=s.anglers[me];
  if (a.airUsed) {
    box(110,33,100,13,INK);
    text(114,36,WHITE,1,"AIR");
    box(136,36,70,6,PURPLE);
    box(136,36,(AIR_TICKS-a.airUsed)*70/AIR_TICKS,6,a.airUsed>270 ? PINK : TEAL);
  } else if(s.reef.home && !a.timer && get(eyes(p))==SEA && shelter_air(p)) {
    box(110,33,100,13,INK);
    text(115,36,TEAL,1,"NEST AIR");
    for(int i=0;i<3;i++) {
      int x=177+10*i,y=39+(int)(1.5f*sinf(.15f*(s.tick%3600)+i*1.57f));
      box(x-2,y-2,5,5,TEAL);box(x-1,y-1,3,3,INK);box(x-1,y-2,2,1,WHITE);
    }
  } else if (a.timer || p->belt[p->slot]==BEAN) {
    box(78,33,164,13,INK);
    if (a.timer) {
      bool bite=a.timer<=REEL_TICKS;
      text(-1,36,bite ? GOLD : TEAL,1,"%s",bite ? "BITE   TAP L2 TO REEL" : "WAIT FOR THE BITE");
      if (bite) {
        // Each of the 45 playable ticks owns three pixels. Include
        // both end ticks of the bonus zone, exactly as the host does.
        int w=gold_width(),cursor=93+3*(REEL_TICKS-a.timer);
        plate(86,144,148,18,great_catch(a.timer) ? GOLD : 0x457590);
        box(93,150,REEL_TICKS*3,5,0x247f96);
        box(93+3*(REEL_TICKS-GOLD_TICK-w),149,3*(2*w+1),7,GOLD);
        box(cursor-1,146,5,13,INK);
        box(cursor,147,3,11,WHITE);
      }
    } else text(-1,36,TEAL,1,"FISH %d/99   %s",a.fish,lure() ? "LURE" : "SEED BAIT");
  } else if (p->food<=2 && !s.loss && (s.mode==0 || s.mode==3)) {
    box(77,33,166,13,0x501f3c);
    text(-1,36,WHITE,1,"%s",p->inv[BUSH] || p->inv[FOOD] || p->inv[FRUIT] ?
         use.action==Y_SNACK ? "LOW FOOD   Y EAT" : "LOW FOOD   X PACK" : "LOW FOOD   GATHER BERRIES");
  }
  bool busy=hud_busy(p,max(target,hello));
  if (busy) vitals(p);
  bool fight=!training && (under_hud(p) || raid_hud(p));
  if(!training) fire_marker(cam);
  if (challenging(me) && !s.loss) hunt_hud(p);
  else if (fight) ;
  else if (!training && (busy || s.mode==3)) sundial(p);
  if (busy || needle.active) compass(p);
  if(needle.race && target<0 && pinnedRecipe<0) race_marker(cam);
  side_readout();
  if (!training && busy) draw_belt(p);
  int focus=max(target,hello);
  Mob *subject=use.action==Y_PILOT && guide_aim(p)==use.target ? s.cloud.guide+use.target : focus>=0 ? s.crit+focus : NULL;
  AimPixel cursor=aim_pixel(external ? cam : NULL,p,h,subject,cast);
  if(use.action==Y_SHELL && !p->mine && !stroke.intent) {
    V q;
    int c=cove_number(p->pos);
    if(turtle_at(c,use.target,poseFraction,&q)) {
      Lens l=lens(cam);
      if(!use.target) q.y+=.4f;
      else if(get(l.eye)!=SEA) q.y=pool_top(c)+1.13f;
      V d=add(q,mul(l.eye,-1));
      float z=fmaxf(.23f,dot(l.forward,d));
      int radius=limit((use.target ? .31f : .68f)*focal/z,10,29);
      cursor.x=limit(160+dot(l.right,d)*focal/z,radius+2,SW-3-radius);
      cursor.y=limit(120-dot(l.up,d)*focal/z,radius+2,SH-3-radius);
      frame_reticle(cursor,radius,scutes(kin_style(c),use.target));
    }
  } else reticle(p,h,focus,cast,cursor);
  if(collecting) gather_brackets(cursor);
  // In shoulder view the hat and head are just below the crosshair.
  // Keep the action above them. During a strike's recovery do not
  // advertise mining the wall that the defeated wisp just revealed.
  int actionY=external ? 82 : 139;
  // Close-up care and aquarium labels go above the subject. Both
  // route text and the pin can be present at the same time.
  int closeY=!has_pin() ? 69 : needle.line[0] ? 84 : 50;
  bool showAction=!a.timer && (target>=0 || !p->cool || !s.impact[me].target);
  if (challenging(me) && (guardian_id(target) || (target<0 && h.k>=0 && !cast))) {
    showAction=false;
    if (target<0 && !p->cool && !p->mine && !a.timer) {
      box(71,actionY,178,12,INK);
      text(-1,actionY+2,DIM,1,"%s",distant_wisp(p,h) ? "MOVE CLOSER TO STRIKE" : "R2 STRIKE   B AND R2 MINE");
    }
  }
  int pilot=use.action==Y_PILOT ? use.target : -1;
  if (showAction && use.action==Y_SHELL) shell_prompt(p,use.target,cursor.y>=135 ? closeY : 158);
  else if(use.action==Y_KEEPER) {
    char line[44];
    int n=wicks_lit();
    snprintf(line,sizeof line,"%s   Y TALK   %s",wardens[s.land.style-EMBERFALL].name,
             n<WICKS ? "THREE COLD BEACONS" : s.land.gift[me] ? "THE FIRES HOLD" : "YOUR GIFT IS READY");
    caption(speaker_row(cam,warden_spot(s.land.style),closeY),GOLD,line);
  }
  else if(use.action==Y_MOON) {
    int id=use.target;
    char line[50];
    MoonGame b=s.hollow.game[id];
    static const char *way[]={"UP","RIGHT","DOWN","LEFT"};
    if(!moon_ready(&s,id)) strcpy(line,"L2 TAKE THE LENS UPSTAIRS");
    else if(moon_done(moonMaps+id,b)) strcpy(line,"STAR LIT   Y FLOOR MAP");
    else if(moon_focus(p,h)!=id) strcpy(line,"Y FLOOR MAP   LOOK DOWN FOR L2");
    else snprintf(line,sizeof line,"L2 SLIDE %s   Y FLOOR MAP",way[moon_heading(p,id)]);
    caption(actionY,moonHue[id/3],line);
  }
  else if (use.action==Y_ROOM) {
    int i=cot_owner(use.target);
    char line[48];
    if(h.k==use.target && guest_in_view(p,h)<0) {
      const char *rest=!own_cot(p,h.k) ? "L2 SET RESPAWN" :
         sleep_hour() ? "L2 REST" : "COT SET";
      snprintf(line,sizeof line,"%s   Y %s",rest,i<0 ? "LODGE" : lodgerName[i]);
    } else if(i>=0 && desk_owner(h.k)==i && guest_in_view(p,h)<0) {
      snprintf(line,sizeof line,"L2 %s   Y TALK TO %s",world[h.k]==CHEST ? "VAULT" : "READ",lodgerName[i]);
    } else {
      snprintf(line,sizeof line,"Y TALK TO %s",i<0 ? "GUEST" : lodgerName[i]);
    }
    caption(external ? actionY : 163,i<0 ? GOLD : lodgeHue[i],line);
  } else if (pilot>=0) {
    char line[42];
    snprintf(line,sizeof line,"%s   Y TALK   %s",ports[port_kind(pilot)].guide,ports[port_kind(pilot)].name);
    caption(speaker_row(cam,s.cloud.guide[pilot].pos,closeY),GOLD,line);
  } else if (hello>=0) {
    char line[52];
    Trade deal=offer(s.crit+hello,p->belt[p->slot]);
    if (can_share(hello)) snprintf(line,sizeof line,"%s   Y TALK THEN R1 SHARE %s",resident(hello),dishes[hello-6].name);
    else if (target==hello && deal.pay && deal.pay==p->belt[p->slot])
      snprintf(line,sizeof line,"%s  Y TALK   L2 %d %s FOR %d %s",resident(hello),
               deal.cost,names[deal.pay],deal.count,names[deal.product]);
    else snprintf(line,sizeof line,"%s   Y TALK AND TRADE",resident(hello));
    caption(speaker_row(cam,s.crit[hello].pos,closeY),TEAL,line);
  } else if (showAction && target<0 && distant_wisp(p,h)) {
    box(67,actionY,186,12,INK);
    text(-1,actionY+2,GOLD,1,"%s",challenging(me) ? "MOVE CLOSER TO STRIKE" : "WISP   MOVE CLOSER TO STRIKE");
  } else if (!a.timer && !challenging(me) && stroke.intent && target<0 && !p->cool && h.k>=0 && !dig_limit(p,h.k)) {
    box(71,actionY,178,12,INK);
    text(-1,actionY+2,TEAL,1,"RELEASE R2 THEN HOLD TO MINE");
  } else if (showAction && cast && use.action!=Y_TANK && use.action!=Y_COOK) {
    int kind=water_kind(water%W,water/W%W,sun()<.36f);
    char line[44];
    snprintf(line,sizeof line,"%s   %s%s",shoal[kind].name,
             s.mode==2 || lure() ? "L2 CAST" : p->inv[BEAN] ? "L2 CAST 1 SEED" : "NEED BAIT",
             use.action==Y_LOG ? "   Y LOG" : "");
    caption(actionY,TEAL,line);
  } else if (showAction && use.action==Y_TANK) {
    char line[44]; int occupant=tank_fish(h.k);
    snprintf(line,sizeof line,"%s   Y AQUARIUM",occupant<0 ? "EMPTY" : shoal[occupant].name);
    caption(closeY,occupant<0 ? WHITE : TEAL,line);
  } else if (showAction && target<0 && gate_aim(p,h)>=0) {
    box(71,actionY,178,12,INK);
    text(-1,actionY+2,TEAL,1,"L2 WAYGATES   B AND L2 BUILD");
  } else if (showAction && (target >= 0 || h.k >= 0)) {
    const char *label = target < 0 ? names[world[h.k]]
        : s.crit[target].kind==MOTH ? (bonded(&s.crit[target]) ? "GLOWMOTH - BONDED" : "GLOWMOTH - L2 FEED 1 BERRY")
        : s.crit[target].kind >= TRADER ? resident(target)
        : s.crit[target].kind == 2 && s.wild.breed[target] ? foe_prompt(p,target)
        : s.crit[target].kind == 2 ? (wisp_flare(target) ? (brace_free(p) ? "WISP   R2 ATTACK" : "DODGE - R2 ATTACK") : target%2 ? "VIOLET WISP - R2 ATTACK" : "EMBER WISP - R2 ATTACK")
        : s.crit[target].wait ? "GRAZER - RESTING"
        : p->belt[p->slot] == BUSH ? "L2 FEED FOR FLEECE" : "R2 SHEAR   L2 WITH BERRIES";
    char action[44],lightAction[44];
    if (guardian_id(target)) {
      label="SELECT  RIGHT  Y  JOIN CHALLENGE";
    } else if (target>=0 && s.crit[target].kind==2 && s.journey.charm[me].equipped) {
      Charm f=s.journey.charm[me];
      int range=(int)ceilf(dist(s.crit[target].pos,p->pos));
      const char *key=wisp_flare(target) && !brace_free(p) ? "DODGE" : "R2";
      if(on_watch() && guard_row(target)) {
        bool ember=!(target&1);
        const char *who=!ember ? "VIOLET" : watchRun.taunt[target-FIRST_WISP] ? "EMBER LURED" : "EMBER";
        snprintf(action,sizeof action,"%s  %s %s  %dM",who,key,focusBook[f.equipped].name,range);
      } else snprintf(action,sizeof action,"%s  %s  %dM",key,focusBook[f.equipped].name,range);
      label=action;
    }
    if (target<0 && h.k>=0 && !dig_limit(p,h.k)) {
      bool pick=!training && !client && listenfd<0 && !p->mine && construction(world[h.k]) &&
                (pattern!=SINGLE || p->belt[p->slot]!=world[h.k]);
      snprintf(action,sizeof action,"R2 MINE %s%s",names[world[h.k]],pick ? "   SEL+R1 MATCH" : "");
      label=action;
    }
    const char *generic=target<0 ? label : NULL;
    if (target<0 && door(world[h.k]))
      label=open_door(world[h.k]) ? "L2 CLOSE DOOR" : "L2 OPEN DOOR";
    if (target<0 && h.k>=0) {
      int a=world[h.k];
      if (training && a!=BOARD) label="L2 PLACE PLANK";
      if (use.action==Y_ALTAR) label="Y GUARDIANS   R2 MINE LANTERN";
      if (a==RELIC) {
        int i=court_at(h.k%W,h.k/W%W);
        label=!locked_court(i) ? "L2 TAKE SKY SEAL" : i==ECHO ? "RING THE THREE NOTES FIRST" :
          i==WEIR && deck_count()!=3 ? "BUILD THE THREE PLANK BRIDGE" : "LOCKED - RING THE PINK BELL";
      }
      char beacon[36];
      if (a==WICK || a==WICK_LIT) {
        int i=wick_at(h.k);
        label=in_under(h.k%W,h.k/(W*W),h.k/W%W) ? a==WICK ? "L2 LIGHT THE WAY BACK" : "THE WAY BACK IS OPEN" : "BEACON LIT";
        if (i>=0 && a==WICK) {
          snprintf(beacon,sizeof beacon,"L2 LIGHT   %d %s",wick_fee(i)->count,names[wick_fee(i)->item]);
          label=beacon;
        }
      }
      if(a==WATCHFIRE || a==WATCHFIRE_LIT) label=fire_prompt(p,a);
      if(a==SPIKES) label="SPIKES   HURT RAIDERS ONLY";
      if(dart_post(a)) { snprintf(beacon,sizeof beacon,"DART POST   SHOOTS %s",bearing_name[a-DART_N]);label=beacon; }
      if(a==CRUSHER) label="CRUSHER   RAIDERS BELOW BEWARE";
      int plinth=s.under.built ? plinth_at(h.k) : -1;
      if (plinth>=0) {
        bool worn=s.under.gear[me]&(1<<plinth);
        snprintf(beacon,sizeof beacon,"%s%s",worn ? "WORN   " : "L2 TAKE   ",deepGear[plinth].name);
        label=beacon;
        caption(actionY-17,deepGear[plinth].hue,deepGear[plinth].power);
      }
      if (a==MAGMA) label="MAGMA   BUILD OVER IT TO CROSS";
      if (a==FUMAROLE) label=breathing() ? "STEP IN   THE STEAM LIFTS YOU" : "WAIT FOR THE STEAM";
      if (a==EMBERSTONE) label="R2 MINE FOR 2 LANTERNS";
      if (rune(a)) label=a==AWAKENED ? "BELL LIT" : a==RUNE ? "L2 RING STAR BELL" :
          a==CHORD1 ? "L2 RING ONE" : a==CHORD2 ? "L2 RING TWO" : "L2 RING THREE";
      if (a==RUNE) {
        int i=court_at(h.k%W,h.k/W%W);
        if (i==FROST && p->pos.y<s.court[i]+6) label="CLIMB TO THE TOP STEP";
        if (i==PEARL && get(eyes(p))!=SEA) label="HOLD B TO DIVE FIRST";
        if (i==WEIR && deck_count()!=3) label="PLANK THE THREE BLUE TILES";
      }
      if (a==STEPS) label="A CLIMB   B DOWN   R2 MINE";
      if (a==BED) label=!own_cot(p,h.k) ? "L2 SET RESPAWN" :
        sleep_hour() ? "L2 REST UNTIL DAWN" : client || listenfd>=0 || s.mode==3 ? "COT SET" : "COT SET   REST AT NIGHT";
      if (a==PARCEL) label="L2 OPEN LOST PARCEL";
      if (a==LENS) label="L2 COLLECT SUN LENS";
      if (a==SOCKET) label="LENS TAKEN";
      if (a==LIGHTHOUSE) label="L2 RESTORE LIGHTHOUSE";
      if (a==SUNLIT) label="LIGHTHOUSE RESTORED";
      if (a==VEIN) label="R2 BREAK SALT FOR GLASS";
      if (a==PRISM || a==GLEAM) label="L2 FLIP WITH NEIGHBORS";
      if (a==CHEST) label="L2 OPEN VAULT   B AND L2 BUILD";
      if (a==FRUIT) label=self_sown(h.k) ? "L2 HARVEST AND REPLANT" : nourished(me,BERRY_BUN) ? "L2 HARVEST   BUN BONUS +2" : bee_garden(h.k) ? "L2 HARVEST   BEE BONUS +1" : "L2 HARVEST SUNFRUIT";
      if (a==STAR && !p->inv[PICK]) label="SUNSTONE - NEED A DRILL";
      if (a==HEART) label=s.seals<3 ? "FIND 3 SEALS - SELECT THEN LEFT" :
        p->inv[CORE] ? "L2 RESTORE DAWN" : "DOWN - CRAFT STAR CORE";
      if (a==BEAM) label="DAWN RESTORED";
      if (a==SHELF) label="L2 READ A TIP   R2 MINE";
      if(use.action==Y_COURSE) label=clockModifier ? "B AND L2 BUILD ON CLOCK" : running_course(me) ? "L2 END RUN   Y COURSE CARD" :
          p->fly ? "UP LAND   Y COURSE CARD" : "L2 BELL RUN   Y COURSE CARD";
      if(a==RUN_BELL) label=running_course(me) ? "LAND ON THE GOLD TILE" : "BELL TILE   L2 AT RUN CLOCK";
      if(a==SPRING_MAT) label="SPRING MAT   A LEAP   B LAND";
      if (a==CLOCK_BLOCK) label="L2 TIME AND WEATHER";
      if (a==MUSIC_BOX || a==MUSIC_ON) {
        bool stage=stage_facing(h.k%W,h.k/(W*W),h.k/W%W)>=0;
        label=stage ? a==MUSIC_BOX ? "L2 PLAY MOON STAGE" : "L2 STOP MOON STAGE" :
              a==MUSIC_BOX ? "L2 PLAY MUSIC BOX" : "L2 STOP MUSIC BOX";
      }
      if(light_part(a)) {
        bool lit=lit_part(h.k);
        if(receiver(a)) label=a==SENSOR_WAIT ? "CLEAR THE DOORWAY" :
           lit ? "RECEIVER ON   R2 MINE" : "RECEIVER   AIM LIGHT HERE";
        else {
          snprintf(lightAction,sizeof lightAction,"%s   %s   L2 TURN %s",lit ? names[a] : "DARK PRISM",
                   bearing_name[optic_face(a)],bearing_name[(optic_face(a)+1)&3]);
          label=lightAction;
        }
      }
      if(p->belt[p->slot]==BOARD && mounts_sensor(h,pattern)) label="L2 MOUNT RECEIVER";
      else if((door(a) || a==MUSIC_BOX || a==MUSIC_ON) && light_control(h.k))
        label=door(a) ? "DOOR OPEN   WALK THROUGH" : "POWERED   TURN THE LIGHT AWAY";
      int vj=vault_at(h.k);
      if(vj>=0) {
        int k=vault_hit(p,h).k,part=world[k];
        if(part==LIGHT_CACHE) label=room_clear(&s,vj) ? "L2 OPEN LIGHT CACHE" : "POWER THE GATE FIRST";
        else if(part==EMPTY_CACHE) label="CACHE CLAIMED";
        else if(door(part)) label=open_door(part) ? "VAULT OPEN" :
            vj==1 ? "LOCKED   LIGHT BOTH RECEIVERS" : "LOCKED   LIGHT THE RECEIVER";
        else if(projector(part)) label="SUN LAMP   FOLLOW THE BEAM";
        else if(receiver(part)) label=part==SENSOR_ON ? "RECEIVER LIT" : "RECEIVER   AIM A BEAM HERE";
        else if(prism(part)) {
          VaultMap map=vault_map(s.seed,vj);
          int d=optic_face(part);
          if(room_clear(&s,vj)) label=generic;
          else {
            snprintf(lightAction,sizeof lightAction,"%s %s   L2 TURN %s",
                     gold_turn(vj,vault_mirror(map,k)) ? "PAIR" : lit_part(k) ? "PRISM" : "DARK",
                     bearing_name[d],bearing_name[(d+1)&3]);
            label=lightAction;
          }
        }
      }
      if (a==LAMP && tank_block(h.k)) label="Y AT GLASS   REMOVE THE FISH FIRST";
      if (a==OVEN) {
        int count=pie_yield(h.k);
        label=count==3 ? "L2 BAKE 3 PIES   1 FRUIT + 1 PLANK" : "L2 BAKE  1 FRUIT + 1 PLANK";
        if (s.anglers[me].fish && p->belt[p->slot]==BEAN) {
          snprintf(action,sizeof action,"L2 COOK %d PIES   1 %s%s",count,shoal[supper(me)].name,
                   s.mode==2 ? "" : " + 1 PLANK");
          label=action;
        }
        if (use.action==Y_COOK) {
          bool fish=s.anglers[me].fish && p->belt[p->slot]==BEAN;
          snprintf(action,sizeof action,"Y COOK   L2 3 PIES   %s + PLANK",fish ? shoal[supper(me)].name : "FRUIT");
          label=action;
        }
      }
      if (a==READY) label=pie_yield(h.k)==3 ? "GLAZED OVEN   L2 TAKE THREE PIES" : "L2 TAKE TWO PIES";
      if (a==SPROUT || a==BLOOM)
        label=fast_crop(h.k) ? (a==BLOOM ? "PUMPED BLOOM   2X GROWTH" : "PUMPED SEED   2X GROWTH") :
              watered(h.k) ? (a==BLOOM ? "IRRIGATED BLOOM" : "IRRIGATED SEED") : names[a];
    }
    if(use.action==Y_MUSIC && !mounts_sensor(h,pattern)) {
      int id=box_song(h.k);
      snprintf(action,sizeof action,"%s   Y EDIT %s SONG",
               light_control(h.k) ? "LIGHT LINK" : world[h.k]==MUSIC_ON ? "L2 STOP" : "L2 PLAY",
               recordLabels[id]);
      label=action;
    }
    if(bridgeHint) label=bridgeHint;
    if(use.action==Y_POST) {
      int i=post_index(use.target);
      if(i>=0) {
        const TrailPost *sign=s.posts+i;
        snprintf(action,sizeof action,"%s  %s   Y EDIT",sign->name,postWay[sign->arrow]);
        label=action;
      } else label="TRAIL POST   Y ADD SIGN";
    }
    char timer[36];
    if (fern(target)) label=fern_prompt();
    else if (use.action==Y_GRAZER) {
      const Bond *b=s.herd+target;
      const char *verb=!b->order ? (p->belt[p->slot]==BUSH && !s.crit[target].wait ?
          "Y BEFRIEND   L2 TRADE" : "Y BEFRIEND   R2 SHEAR") :
          b->order==POINTING ? "L2 CACHE   Y CARE" :
          b->gifts ? "Y COLLECT FLEECE" : b->order==SEARCHING ? "SEARCHING   Y CARE" :
          b->walked==TRAIL_FULL ? "Y CARE AND SEARCH" : "Y CARE";
      if (focused && tracked_trip()==TRIP_FRIEND) verb=friend_step(target);
      snprintf(action,sizeof action,"%s   %s",grazer_name(target),verb);
      label=tracking==TRACK_PLACE+HERD_ROUTE+target ? verb : action;
    }
    else if (target<0 && h.k>=0 && bramble(world[h.k]))
      label=world[h.k]==RIPE ? (nourished(me,BERRY_BUN) ? "L2 PICK 3 BERRIES" : "L2 PICK 2 BERRIES") : world[h.k]==BUD ? "BRAMBLE - FLOWERING" : "BRAMBLE - GROWING";
    else if (target >= 0 && s.crit[target].kind == 1 && s.crit[target].wait > 0) {
      snprintf(timer, sizeof timer, "GRAZER RESTING  %dS", (s.crit[target].wait+29)/30);
      label = timer;
    }
    bool hurt=s.impact[me].cause && s.tick-s.impact[me].hurtTick<30;
    int y=use.action==Y_POST && !hurt ? (needle.line[0] || has_pin() ? closeY : 50) :
          grazer_id(target) && !hurt && !external ? closeY :
          fern(target) && !hurt && !external ? 164 : actionY;
    bool wall=target<0 && label==generic && h.k>=0 && (in_halls(h.k%W,h.k/(W*W),h.k/W%W) || in_under(h.k%W,h.k/(W*W),h.k/W%W));
    bool racing=s.runs.run[me].mode && target<0 && h.k>=0 && !p->mine && !builder.on &&
          (label==generic || world[h.k]==RUN_BELL || world[h.k]==SPRING_MAT ||
           (world[h.k]==RUN_CLOCK && s.runs.run[me].mode==RUN_LIVE));
    bool placementTip=use.action==Y_COURSE && !clockModifier && p->ttl && !strcmp(p->note,clockPlaced);
    if (on_watch() && target<0 && h.k>=0 && world[h.k]!=BOARD) {
      bool lamp=h.k==idx(RING_X,RING_Y,RING_Z) || h.k==idx(RING_X,RING_Y+1,RING_Z);
      if (lamp) label=watchRun.health==WATCH_HEALTH ? "LAMP FULL" :
                       beside_lamp() ? "X MEND   4 SUNSTONE" : "MOVE CLOSER TO MEND";
      else placementTip=true;
    }
    if (!placementTip && !wall && !racing && (busy || label!=generic) && !(target<0 && world[h.k]==BEAM && s.victoryTicks))
      caption(y,signId>=0 ? postHue[s.posts[signId].color] : fern(target) ? GOLD : WHITE,label);
  }
  const char *note = a.timer ? (a.timer>REEL_TICKS ? "SWITCH ITEM TO CUT LINE" : "REEL IN GOLD FOR DOUBLE POINTS") : p->ttl ? p->note : names[p->belt[p->slot]];
  bool intro=!coach.active && s.tick<1380 && !s.loss && !s.won && !p->mine && !a.timer && target<0 && !p->ttl;
  if (builder.on && !p->ttl && !a.timer) note=pattern ?
    "LEFT UNDO   RIGHT REDO   SELECT END" : "HOLD L2 FOR A LINE   SEL+R1 MATCH   SELECT END";
  if (!builder.on && intro) note=s.tick>=420 && s.tick%600>=420 ?
      "START THEN RIGHT   PICK AN OUTING" : hello>=0 ? "LEFT STICK MOVE   RIGHT STICK LOOK   A JUMP" :
      "R2 ATTACK / MINE    L2 USE / PLACE";
  if (!p->ttl && !a.timer && s.cloud.won && !p->ground && !p->fly && get(p->pos)==AIR && !s.far.sailing[me] && !builder.on)
    note=s.cloud.gust[me] ? "WINDSTEP" : s.cloud.spent[me] ? "WINDSTEP RECHARGING" : "SEL+L1 WINDSTEP";
  if (!p->ttl && !a.timer && s.far.layout && s.far.sailing[me])
    note=s.far.boosts[me] ? "DASH RECHARGING   B HOP OFF" : "SKIFF   A DASH   B HOP OFF";
  else if (!p->ttl && !a.timer && s.far.layout && get(p->pos)==SEA && get(eyes(p))!=SEA && !p->fly)
    note="UP LAUNCH SKIFF   B DIVE";
  if (!p->ttl && !a.timer && !builder.on && target<0 && !challenging(me) && !s.runs.run[me].mode &&
      !s.far.sailing[me] && !p->fly && get(p->pos)==SEA && !riding(me)) {
    bool escort=s.reef.lead[me].child!=0;
    if(a.airUsed>=AIR_TICKS-90) note="LOW AIR   HOLD A TO SURFACE";
    else if(wave_ready(me)) note=s.reef.rest[me] ? "WAVE RECHARGING   A UP   B DIVE" : "SEL+L1 WAVE DASH   A UP   B DIVE";
    else if(escort || use.action==Y_SHELL || shell_route(tracking)) note="A SWIM UP   B DIVE   Y AT A TURTLE";
  }
  if (guardian_id(target) && challenging(me) && !p->ttl)
    note=s.hunt.phase==WEAK ? "R2 BONUS DAMAGE" : "R2 STRIKE   1 DAMAGE THROUGH GUARD";
  if (use.action==Y_BOARD && !p->ttl)
    note=at_depot(track_under(p)) ? "Y BOARD CART   SELECT GUIDE" : "Y RIDE CART   SELECT RAILS";
  if(!p->ttl && s.runs.run[me].mode && !a.timer && !builder.on && target<0 && !training) {
    const char *line=foot_prompt(p);
    if(line) note=line;
  }
  if (on_watch()) note=p->ttl ? p->note : "";
  else if (training && !arena.ticks) note=focusBook[ringLoadout].action;
  else if (training && !p->ttl) note="LEFT STICK MOVE   RIGHT STICK AIM";
  // Keep a close-up clear for the face and collar. The selected
  // item still has a label, aligned with the left end of the belt.
  // Leave the lettering above the belt clear of generic item hints.
  bool reading=use.action==Y_POST && !p->ttl && get(p->pos)!=SEA && !s.runs.run[me].mode;
  if (!reading && busy && !external && (grazer_id(target) || hello>=0 || pilot>=0) && note==names[p->belt[p->slot]]) {
    plate(40,185,14+6*(int)strlen(note),13,0x445a70);
    text(47,188,WHITE,1,"%s",note);
  } else if (!reading && (busy || use.action==Y_BOARD || s.far.sailing[me] || (s.far.layout && get(p->pos)==SEA && !p->fly))) {
    if(!below_roost(p) || (p->ttl && strcmp(note,needle.line)) || a.timer || builder.on || s.far.sailing[me])
      if(*note) caption(185,p->ttl ? TEAL : WHITE,note);
  }
  if (!s.loss && sun()<.36f && (s.mode==0 || s.mode==3) && hearth_shelter(p->pos)) {
    box(94,168,132,13,INK);
    text(-1,171,TEAL,1,"HEARTH WARDS WISPS");
  }
  if (!s.loss) {
    if(s.reef.rest[me] && wave_ready(me)) {
      int wait=wave_delay(),charge=(wait-min(wait,s.reef.rest[me]))*86/wait;
      box(116,198,88,3,INK);
      box(117,199,86,1,0x365872);
      box(117,199,charge,1,TEAL);
      box(117+charge,199,1,1,WHITE);
    }
    if (busy) charm_meter();
    combat_hud(target,cursor);
  }
  if (training) { ring_hud(); return; }
  lesson_hud();
  if (s.won && s.victoryTicks > 0) {
    panel(36, 65, 248, 63);
    text(-1, 75, GOLD, 2, "DAWN RESTORED");
    text(-1, 98, TEAL, 1, "DAY %d   SCORE %d", s.days + 1, p->score);
    text(-1, 112, WHITE, 1, "SELECT THEN LEFT FOR YOUR RECORD");
  }
  if (s.loss) {
    panel(36, 72, 248, 97);
    text(-1, 89, PINK, 2, "DUSK FELL");
    text(-1, 111, WHITE, 1, "SCORE %d - SEALS %d", p->score, s.seals);
    text(-1, 124, TEAL, 1, "SEED %06u   DEATHS %d",s.seed,p->deaths);
    if (!client) text(-1, 140, GOLD, 1, "X RETRY IN A NEW SLOT");
    text(-1, 153, WHITE, 1, "%s",client ? "START LEAVE WORLD" : "START SAVE RESULT AND LEAVE");
  }
}
#include "guideplay.h"
static void control_guide(void) {
  static const char *const keys[][4]={
    {"L STICK","WALK","R STICK","LOOK"},
    {"A","JUMP / SWIM UP","B","GUARD / DIVE"},
    {"X","PACK / GEAR","Y","TALK / EAT"},
    {"L2","USE / PLACE","R2","MINE / ATTACK"},
    {"L1 R1","BELT SLOT","DOWN","CRAFT"},
    {"LEFT","USE","RIGHT","ATTACK"},
    {"SELECT","ATLAS","UP","FLY IF EARNED"},
    {"START","PAUSE","THEN R2","CAMP TOOLS"}
  };
  for(int i=0;i<LEN(keys);i++) {
    int y=40+i*15;
    if (!(i%2)) box(8,y-4,304,15,0x14243a);
    for(int j=0;j<2;j++) {
      text(13+151*j,y,TEAL,1,"%s",keys[i][j*2]);
      text(61+151*j,y,WHITE,1,"%s",keys[i][j*2+1]);
    }
  }
  text(-1,165,GOLD,1,"SEL+ MEANS HOLD SELECT FIRST");
  text(-1,179,WHITE,1,"%s",client || listenfd>=0 ?
       "SEL+L1 SPRINT     SEL+R1 RALLY CREW" : "SEL+L1 SPRINT     SEL+R1 MATCH BLOCK");
  text(-1,196,PINK,1,"RELEASE START BEFORE PRESSING SELECT");
}
static void guide(void) {
  static const char *lines[][11] = {
      [1] =
      {"RESTORE THE FALLEN DAWN", "FIND 3 GOLD SEALS ON YOUR MAP",
       "RING THE BELL THEN L2 THE GOLD CUBE", "DIG COPPER AND GATHER WOOD",
       "MAKE A DRILL IN WORKBENCH", "SELECT IN CAVE   X GUIDE   A EXIT",
       "CRAFT A CORE - USE CAMP ALTAR", "LANTERNS WARD OFF NIGHT WISPS",
       "USE A COT TO SET RESPAWN", "PLANT SEEDS ON MEADOW OR DIRT",
       "DOWN CRAFT   X PIN RECIPE TO HUD"},
      {"VILLAGES ON THE CAMP ROAD", "WEST 43 64     EAST 85 64",
       "Y TALK   X TRACK THE CURRENT JOB", "Y IN TRADES FOR TIPS AND RECIPES",
       "L2 HARVEST GOLD SUNFRUIT", "MOSS BUYS FRUIT FOR PLANKS",
       "OVEN L2   1 FRUIT AND 1 PLANK", "2 PIES   GLAZED 3 PIES OR Y TO COOK",
       "SOL BUYS PIES FOR COPPER", "SOL TRADES STONE FOR BRICKS",
       "STORMS   WEAR CLOAK OR SHELTER"},
      {"NIGHT WISPS   EXPEDITION AND RUSH","R2 OR RIGHT ON D PAD   HOLD TO HIT",
       "STAY WITHIN FOUR BLOCKS AND AIM","HANDS DEAL 1   DRILL DEALS 3",
       "BRIGHT WINGS WARN OF A STRIKE","PLACE LANTERNS OR RETURN TO CAMP",
       "Y EATS PIES THEN FRUIT OR BERRIES","AT ZERO HP PRESS A TO RESPAWN",
       "KEEP YOUR PACK   LOSE UP TO 30 SCORE","TITLE X   PRACTICE IN THE RING",
       "PAUSE R2   NIGHT BOOK FOR OTHER CREATURES"},
      {"STARRY COURTS   NEW ISLANDS","SELECT ATLAS   L1 R1 PICK A PLACE",
       "X TRACK   A MARK A CUSTOM WAYPOINT","FROST   CLIMB THE BLUE STEPS",
       "ECHO    L2 RING ONE THEN TWO THEN THREE","PEARL   HOLD B TO DIVE   A TO RISE",
       "WEIR    PLACE PLANKS ON BLUE TILES","L2 RING THE BELL THEN TAKE THE SEAL",
       "SEALS GIVE CREW GIFTS AND OUTFITS","X PACK   X GEAR   Y OUTFITS",
       "DAWN AND FOUR SEALS   Y TO TRAVEL"},
      {"COPPERLEAF GROVE   NEW ISLANDS", "FOLLOW THE CAMP ROAD WEST TO X54",
       "TURN NORTH AT THE LANTERN TRAIL", "FERN WAITS AT 54 40",
       "L2 OFFER A BERRY FOR FLEECE", "WALK BESIDE HER TO THE DIG",
       "HOLD R2 TO MINE THE COPPER", "L2 PICK RED BERRIES FROM CANES",
       "CANES BLOOM AND FRUIT AGAIN", "PAUSE THEN L1 FOR BERRY ARBOR",
       "16 PLANKS   2 BERRIES   1 LANTERN"},
      {"SIDE ROADS   NEW ISLANDS","FOLLOW THE SHRINE ROADS FROM CAMP",
       "EACH HAS A TURN TO A LITTLE SHELTER","SELECT THEN RIGHT FOR THE JOURNAL",
       "X TRACK THE NEAREST LOST PARCEL","L2 OPEN THE BOX FOR SUPPLIES",
       "ALL FOUR BRING CINDER TO YOUR CREW","SHE SLOWS HUNGER ABOVE GROUND",
       "BACK AT WORLD SELECT","CHANGE THE SEED TO TRY FOUR LANDS",
       "YOUR OLD ISLANDS KEEP THEIR TERRAIN"},
      {"TITLE Y   SKY TRAILS   NO SLOT USED","LEFT RIGHT COURSE   A FLY",
       "R2 BOOST   L2 BRAKE   RIGHT AIM","LEFT STICK MOVE   X FACE NEXT GATE",
       "R1 OR A RISE   L1 OR B DIVE","Y HEIGHT ASSIST WHILE FLYING",
       "START PAUSE   X RETRY   B COURSES","SELECT ON COURSE PAGE   BEST GHOST",
       "FINISH ALL FOUR FOR PRISM WINGS","SIX DEEDS OR CREATIVE   SOLO ONLY",
       "SELECT LEFT Y   FLY KEEPER CIRCUIT"},
      {"START L1 PLANS   START AGAIN FOR INDEX","UP DOWN CHOOSE   L2 R2 SWITCH SETS",
       "L1 R1   CHANGE MATERIAL ON BASIC PLANS","X ROTATE   A SELECT   B BACK",
       "Y FIND A MISSING RECIPE   B TO RETURN","TEAL OUTLINE READY   PINK BLOCKED",
       "SEL+R1 MATCH BLOCK SOLO   SEL+R1 RALLY ONLINE","L2 PLACE   R2 MINE TO CHANGE IT",
       "LOOKOUT   HOLD A ON THE LADDER","LIGHT PIER   AIM AT OPEN WATER",
       "SEL+L1 BUILD LIST   SEL+R1 MY PLANS IN THIS MENU"},
      {"SOLO BUILDER   PAUSE R2   BUILDER","A EQUIP BLOCK   Y RECIPE OR SOURCE",
       "X PLANS   A SELECT   Y TURN WHILE BUILDING","TAP L2 PLACE   HOLD L2 AND STRAFE FOR ROWS",
       "SEL+R1 MATCH   LEFT UNDO   RIGHT REDO","X BLOCKS   SELECT RETURN TO NORMAL",
       "UNDO ONLY WORKS UNTIL A BUILD CHANGES","MEADOW   CRAFT WITH EARTH AND SEEDS",
       "BUILD TWO WAYGATES ON LEVEL GROUND","L2 ON A GATE   PICK A ROUTE   A TRAVEL",
       "KEEP THE OPENING AND ONE EXIT CLEAR"},
      {"MAKE A COT   4 PLANKS AND 2 FLEECE","L2 ON COT   SET YOUR RESPAWN POINT",
       "L2 AGAIN AT NIGHT   REST UNTIL 06:30","A CONFIRM   B CANCEL   STAY IN PLACE",
       "EXPEDITION   NEED 2 FOOD   SPEND 1","REST RECOVERS UP TO FOUR HEALTH",
       "CROPS GROW AND OVENS FINISH AS YOU SLEEP","KEEP TWO DRY BLOCKS ABOVE THE COT",
       "PLACE A LANTERN TO WARD OFF WISPS","NO REST IN CO-OP OR DUSK RUSH",
       "TRY A NIGHT MARKET BEFORE YOU REST"},
      {"COURT GUARDIANS   OPTIONAL TRIALS","TAKE THE SEAL AT EACH COURT FIRST",
       "SELECT   RIGHT   Y FOR GUARDIANS","OR AIM AT THE ALTAR LAMP AND PRESS Y",
       "X TRACK COURT   A BEGIN OR LEAVE","B AND R2 TO MINE DURING THE TRIAL",
       "READ THE WARNING   DODGE OR TAKE COVER","R2 STRIKE   BONUS DAMAGE WHEN OPEN",
       "STAY WITHIN 17 BLOCKS   LIMIT 2 MIN","HAVEN AND CREATIVE GET THREE CHANCES",
       "WIN A RELIC   Y TO WEAR OR STOW IT"},
      {"READING THE HUD","HEARTS FOR LIFE   AMBER FOR FOOD",
       "THE DIAL SHOWS WORLD TIME AND WEATHER","SELECT THEN LEFT   X TRACK THE BEACON",
       "ALIGN THE DIAMOND WITH THE GOLD NOTCH","SIDE ARROWS POINT TOWARD A HIDDEN GOAL",
       "ATLAS   X TRACK   R2 TRAIL LIGHTS","FOLLOW THE LIGHTS AROUND CORNERS",
       "SETTINGS   HUD   TEXT FOR NUMBERS","QUIET STOWS YOUR BELT AFTER 3 SECONDS",
       "L1 OR R1 TO BRING IT BACK"},
      {"FIELD LENS   SOLO ONLY","PAUSE   R2 CAMP TOOLS   A FIELD LENS",
       "RIGHT STICK PAN   LEFT FOR FINE AIM","L1 R1 ZOOM   SEL+L1 PORTRAIT   SEL+R1 RESET",
       "LEFT RIGHT TINT   UP DOWN LIGHT","SELECT CLEAN VIEW   A SAVE   X ALBUM",
       "Y JOURNAL   D PAD FOR HABITAT HINTS","FIND 2 4 6 8 SUBJECTS FOR BUILD PLANS",
       "SCORES REWARD SIZE AND CENTERING","KEEP ALL OF THE SUBJECT IN THE FRAME",
       "B BACK TO CAMP MENU   START RESUME"},
      {"CLOUD HARBORS   256 WORLDS","THREE COURSES PER CHART   SIX IN ALL",
       "ATLAS THEN SEL+L1   PICK AN OUTER ISLAND","SEL+R1 PREVIEW   X TAKE FERRY TO THE PIER",
       "FACE THE GUIDE   Y TALK   A BOARD","GOLD LIGHTS ARE GOALS   TEAL IS DONE",
       "SELECT DURING PLAY FOR RETRY OR RETURN","RUNNING A COURSE COSTS NO FOOD OR LIFE",
       "ONE WIN   SEL+L1 IN MIDAIR TO DASH","TWO   LAND ANY FALL WITHOUT DAMAGE",
       "THREE   CALL A FERRY ON OPEN DRY LAND"},
      {"MY PLANS   START THEN L1 THEN SEL+R1","LEFT RIGHT SLOT   X CAPTURE A BUILD",
       "L2 MARK EACH CORNER   HOLD R2 WIDE","D PAD MOVE END   L1 LOWER R1 RAISE",
       "MAX 8 PER SIDE   60 BLOCKS   Y REVIEW","Y NAME   START APPLY   A SAVE",
       "A BUILD   Y TURN   SEL+R1 MIRROR","L2 ON TOP OF A BLOCK   GOLD IS PIVOT",
       "SOLO   LEFT UNDO   RIGHT REDO","SELECT EXIT   USE ON ANY WORLD",
       "CREW MEMBERS PAY FROM THEIR OWN PACK"},
      {"PAUSE   R2 CAMP TOOLS   CHOOSE TIDE LOG","A EQUIP SEEDS   X TRACK FISHING WATER",
       "FACE DEEP WATER   L2 CAST ONE SEED","AT THE BITE TAP L2   GOLD FOR A BONUS",
       "DAY   WEST LEAFSKIP   EAST GLASS RAY","SUNFIN IN THE MIDDLE   MOON EEL AT NIGHT",
       "CATCH TWO KINDS FOR AN EASIER BONUS","THREE FOR FREE BAIT   FOUR FOR A COAT",
       "EACH OUTER ISLAND HAS ITS OWN SPECIES","SEEDS AT OVEN   PLANK AND FISH MAKE PIES",
       "GLASS ON LANTERN   Y AT GLASS FOR TANK"},
      {"GRAZERS   SELECT MAP THEN L2 TO FIND","X TRACK   Y VIEW   CARRY ONE BERRY",
       "Y AT A GRAZER   A TO MAKE FRIENDS","ONE FOLLOWER EACH   X NAME   B BACK",
       "Y THEN SEARCH   FOLLOW THE GOLD DUST","L2 CLAIM   WALK 16 BLOCKS TO REFILL",
       "ONE FIND DOUBLES FLEECE FROM TRADE","THREE FINDS DOUBLE FUTURE REWARDS",
       "STAND ON FLEECE   Y SET MAT   STEP OFF","ADD A ROOF TWO TO FIVE BLOCKS ABOVE",
       "A GRAZER AT HOME GIVES FLEECE AT DAWN"},
      {"OUTINGS   START THEN RIGHT","UP DOWN TO CHOOSE AN ISLAND GOAL",
       "A TRACK   FOLLOW THE COMPASS AND HINT","X OPENS A SHORTCUT FOR THE NEXT STEP",
       "A ON THE SAME ROUTE TO STOP TRACKING","PLAY ANY ORDER   YOU CAN EARN STAMPS",
       "EVEN WHEN NOT FOLLOWING A ROUTE","Y REWARDS   A INSPECT THE PLAN",
       "3 TRAIL TENT   6 GLASS SPIRE","8 GOLD CREST ON YOUR PACK AND WRIST",
       "THE FIELD LENS REQUIRES LOCAL PLAY"},
      {"RAIL GUIDE   START THEN LEFT","A TRACK THE GLOWDEEP DEPOT   X PLANS",
       "L2 LAY RAILS   TWO BLOCKS OF HEADROOM","EXIT BUILDER   STAND ON TRACK   Y RIDE",
       "A GO   R2 FAST   L2 BRAKE   B OFF","L1 LEFT   UP STRAIGHT   R1 RIGHT",
       "CHOOSE BEFORE THE NEXT SWITCH","X REVERSE   Y WHISTLE   SELECT GUIDE",
       "START AT THE DEPOT AND FIND THE MAIL","PASS ALL THREE LETTERS THEN GO HOME",
       "EARN THE CONDUCTOR SUIT FOR YOUR CREW"},
      {"WIND AND HEARTH   4 JOBS IN EACH TOWN",
       "GIVE 4 CUT STONE TO MOSS OR IVY","THE PUMP DOUBLES GROWTH IN GARDENS",
       "GIVE 3 GLASS TO SOL OR KIO","TRY THEIR OVENS OR BUILD A BAKEHOUSE",
       "AT HOME HANG 3 GLASS OVER AN OVEN","LEAVE ONE AIR BLOCK ABOVE THE HEAT",
       "L2 FOR 3 PIES   Y FOR THE COOKBOOK","ARROWS CHOOSE   X FISH   Y SLOW",
       "TAP A IN GOLD TO ADD 30 SECONDS","MISSES STILL COOK   B CANCELS FREE"},
      {"SHARE A MEAL   EARN A PLAN",
       "MOSS   BERRY BUN    SELF SEEDING MILL","SOL    SUN TOAST    TWIN OVEN SHOP",
       "IVY    REEF POT     FIVE FISH TANKS","KIO    MOON TART    FESTIVAL STAGE",
       "AT THE PLATE   A EAT OR X EAT AND TRACK","VISIT WHILE THE EFFECT IS ACTIVE",
       "Y TALK   R1 SHARE   KEEP YOUR BONUS","R1 AGAIN TO VIEW THEIR PLAN",
       "OR START THEN L1   UP FOR GIFT PLANS","Y ON A LOCKED GIFT TO TRACK IT"},
      {"PRISM VAULTS   WEST OF GLOWDEEP","SELECT   PICK GLOWDEEP   Y THEN R2",
       "L1 R1 ROOM   A TRACK THE ROOM","IN THE ROOMS   SELECT OPENS THE CHART",
       "FOLLOW LIGHT FROM THE FIXED LAMP","L2 TURN A PRISM OR ITS STAND",
       "AMBER TURN   AIM FOR THE PINK DIAMOND","TWIN TIDE   LIGHT BOTH AT ONCE",
       "STAR LOOM   GOLD TURNS TWO PRISMS","Y ON THE CHART FOR ONE HINT AT A TIME",
       "L2 AT THE CACHE   ALL THREE EARN A COAT"},
      {"LIGHTWORKS   START THEN L1 FOR PLANS","L2 R2 SWITCH SETS   FIND LIGHTS",
       "EACH PART USES ONE PLANK AND ONE CORE","SUN LAMP   ADD ONE SUNSTONE",
       "TURN PRISM   ADD GLASS","RECEIVER   ADD A LANTERN",
       "BEAMS TRAVEL 24 BLOCKS THROUGH GLASS","L2 TURN A LAMP OR PRISM A QUARTER TURN",
       "MOUNT A RECEIVER ON A DOOR OR MUSIC BOX","TURN THE LIGHT AWAY TO SWITCH IT OFF",
       "TRY THE SUN ARCH   L2 AT ITS LEFT PRISM"},
      {"TOOL BELTS   X PACK THEN R2", "UP DOWN   FOUR PRESETS AND SIX OF YOURS",
       "LEFT RIGHT CHOOSE THE STARTING ITEM", "A EQUIP   PINK DOT MEANS OUT OF STOCK",
       "X COPY CURRENT   Y EDIT THE HIGHLIGHT", "D PAD PICK ITEM   L1 R1 PICK SLOT",
       "A PIN   SELECT CHOOSE STARTING SLOT", "X NAME   Y CHOOSE SAVE DESTINATION",
       "START SAVE   B CANCEL   SEL+R1 REMOVE", "BELTS WORK ACROSS ALL YOUR WORLDS",
       "ONLY SHORTCUTS TRAVEL BETWEEN ISLANDS"},
      {"TUNE STICKS   SETTINGS THEN Y THEN X", "L1 R1   LEFT MOVE OR RIGHT LOOK",
       "RELEASE THE STICK AND TAP Y TO CENTER", "GOLD INPUT   TEAL GAME MOVEMENT",
       "D PAD UP DOWN   CHOOSE A SETTING", "LEFT RIGHT ADJUST   MOVE STICK TO TEST",
       "RAISE DEAD ZONE TO STOP DRIFT", "LOWER FULL TILT TO REACH TOP SPEED",
       "RAISE FINE CONTROL TO AIM MORE SLOWLY", "X RESET THIS STICK   B CANCEL CHANGES",
       "A SAVES BOTH STICKS ON THIS DEVICE"},
      {"SUNBRACE   PRACTICE WITH X X AT TITLE", "A BEGIN   RIGHT STICK TURN   A FACE",
       "FACE THE WISP   TAP B ON THE FLASH", "TAP IN GOLD TO CLEAR IT AND HEAL 1",
       "RELEASE B BETWEEN CATCHES", "TURN TOWARD THE NEXT WISP",
       "X X GEAR   TWO COPPER AND ONE GLASS", "CATCH ON FOOT   LANTERNS KEEP YOU SAFE",
       "NIGHT WISPS   EXPEDITION OR DUSK RUSH", "SIX ISLAND CATCHES EARN DAYBREAK",
       "CATCHES DO NOT STOP COURT ATTACKS"},
      {"MUSIC ROOM   START L1   BUILD PLANS", "MUSIC BOX   ONE PLANK   L2 TO PLACE",
       "L2 PLAY OR STOP   Y WRITE A SONG", "D PAD MOVE   A ADD OR REMOVE NOTE",
       "L1 R1 PART   SELECT SWITCH PAGE", "X LISTEN   L2 UNDO   R2 REDO",
       "Y TOOLS   SPEED KEY FEEL AND STARTERS", "RECORD CASE   8 SONGS ON THIS DEVICE",
       "START SAVES TO THIS ISLAND   B BACK", "PLANK GLASS BRICK EACH GET A TUNE",
       "OTHER FLOORS SHARE THE HOME SONG"},
      {"LANTERN LODGE   Y AT A COT", "PLACE A VAULT OR SHELF 1 TO 3 STEPS AWAY",
       "LEVEL FLOOR   LEAVE A CLEAR WALK", "LOW ROOF AND A LANTERN BY THE WALK",
       "THE LODGE PLAN MAKES A READY ROOM", "A INVITE   L2 STILL USES YOUR FURNITURE",
       "Y TALK   A GIVE   X SAY GOODBYE", "DO 3 WISHES TO EARN A BUILD PLAN",
       "FRIEND ALL FOUR FOR THE INNKEEPER COAT","SELECT RIGHT RIGHT Y   LODGE REGISTER",
       "WISHES STAY DONE EVEN WHEN GUESTS MOVE"},
      {"BELL RUN   BUILD YOUR OWN RACE", "START L1   FROM SINGLE L2   BELL RUN",
       "TRY THE BELL YARD ON A FLAT 3X5 SITE","AIM AT THE CYAN CLOCK   Y COURSE CARD",
       "L2 ARM   STAND ON CLOCK   MOVE TO START","STEP ON EACH GOLD TILE IN ANY ORDER",
       "A LEAP FROM RED MATS   HOLD B TO LAND","RETURN TO THE CLOCK WITHIN 120 SECONDS",
       "L2 CANCEL   B AND L2 BUILD ON THE CLOCK","RING FOUR   TRY A TWO BLOCK CLIMB",
       "EARN THREE RIBBONS FOR THE SKYRUNNER"},
      {"START L1   PICK A PLAN   SEL+L1 LIST","SEL+R1 MY PLANS   SEL+L1 ON A SAVED DRAWING",
       "L1 R1   COUNT UP TO NINE COPIES","L2 R2   CHANGE MATERIAL ON BASIC PLANS",
       "GOLD EDGE FOR FINISHED PARTS","BLUE EDGE FOR RECIPE INGREDIENTS",
       "PINK NUMBERS SHOW WHAT TO GATHER","A TO CHECK EACH MISSING ITEM",
       "Y PIN THE LIST   START TO PLAY","LOOK FOR A GOLD CROSSHAIR AS YOU MINE",
       "DOWN THEN SEL+L1 TO SEE YOUR LIST AGAIN"},
      {"THE LIST CHECKS YOUR PACK FIRST","BY A VAULT   X TO INCLUDE SHARED ITEMS",
       "LEFT RIGHT   CHANGE AN OVEN RECIPE","OVEN BATCHES NEED AN IDLE OVEN NEARBY",
       "A REVIEW   UP DOWN TO CHECK EACH LINE","TAKE FROM VAULT   USE IN RECIPES",
       "END SHOWS YOUR PACK AFTER CRAFTING","B CANCEL   A CONFIRM ALL BATCHES",
       "EXTRA PARTS STAY IN YOUR PACK","A EQUIP THE PLAN   L2 PLACE ONE COPY",
       "CREATIVE   EQUIP FREE WITHOUT CRAFTING"},
      {"TURTLE COVE   WALK SOUTH FROM CAMP","AT THE END OF THE PIER LOOK TO THE LEFT",
       "FACE NORI AND PRESS Y FOR THE COVE LOG","OR USE SEL+R1 IN THE TIDE LOG",
       "PICK A NAME   A TRACK   X VIEW LOCAL MAP","FOLLOW THE COMPASS TO THE BUBBLES",
       "B DIVE   FACE THE HATCHLING   Y CALL","SWIM TO THE NEST   STAY CLOSE",
       "LEAVE ROOM FOR THE LITTLE ONE TO SWIM IN","Y AT YOUR HATCHLING TO ASK IT TO WAIT",
       "SAVE AT ANY TIME TO RETURN LATER"},
      {"SWIMMING   A TO RISE   B TO DIVE","SURFACE FOR AIR BEFORE THE BLUE BAR EMPTIES",
       "FIT FINS IN GEAR TO SWIM FASTER","REEF POT SLOWS AIR USE AND ADDS SPEED",
       "BRING THREE HATCHLINGS TO ONE NEST","THE NEST NOW REFILLS AIR FOR EVERYONE",
       "LOOK FOR SHELLBACK IN YOUR OUTFITS","TAP SEL+L1 FOR A WAVE DASH IN WATER",
       "STEER THE DASH WITH THE LEFT STICK","L1 R1 AT THE COVE LOG TO CHANGE ISLAND",
       "OTHER FAMILIES HELP THE DASH REFILL FASTER"},
      {"AT SEA   EXPAND A COPY FOR MORE ISLANDS","ATLAS THEN SEL+L1 OPENS CROSSINGS",
       "CHOOSE AN ISLAND WITH LEFT OR RIGHT","X FERRY FROM CAMP OR A DOCK OR LIGHTHOUSE",
       "SWIM OUT AND SURFACE IN OPEN WATER","UP LAUNCH SKIFF   A DASH   B STEP OFF",
       "AT CROSSINGS PICK HOME   Y CHANNEL RUN","PASS FOURTEEN GATES TO SET A RECORD",
       "EACH GATE RECHARGES THE SKIFF","B LEAVE THE RACE   KEEP YOUR OLD BEST",
       "RIDE THROUGH THE GOLD GATES IN ORDER"},
      {"BUILD UNDERWATER   STAND ON THE BOTTOM","LOOK AT A SOLID FACE   L2 PLACE A BLOCK",
       "R2 MINE BY OPEN WATER TO REFILL THE GAP","LEAVE A CLEAR WAY BACK TO THE SURFACE",
       "TURTLES SWIM IN WATER BLOCKS ONLY","ONE OPEN BLOCK IS A PASSAGE FOR A TURTLE",
       "A DIVER NEEDS TWO BLOCKS OF HEADROOM","A CORNER ALONE DOES NOT JOIN TWO CHANNELS",
       "ANIMALS CANNOT SWIM THROUGH GLASS","THE NEST NEEDS THREE BY THREE OPEN WATER",
       "CHECK YOUR BUILD FROM BELOW WITH FINS"},
      {"ON FOOT   HOLD B TO TAKE SMALL STEPS",
       "KEEP B HELD AS YOU NEAR A DROP","FACE THE EDGE AND LOOK DOWN",
       "L2 ON THE SIDE OF A BLOCK TO EXTEND IT","WALK ON THE NEW BLOCK AND REPEAT",
       "A JUMP RELEASES THE LEDGE GUARD","TAP JUST BEFORE LANDING TO JUMP AGAIN",
       "HOLD A TO KEEP HOPPING OR CLIMB A LADDER","B TO CLIMB DOWN OR DIVE IN WATER",
       "BOOTS IN YOUR PACK ADD HEIGHT AND SPEED","START THEN X FOR A VIEW OVER YOUR SHOULDER"},
      {"SELECT OPENS YOUR ATLAS","L1 R1 CHANGE THE DESTINATION",
       "X TRACK IT   R2 TRAIL LIGHTS ON OR OFF","A TO SET A PERSONAL WAYPOINT",
       "D PAD MOVE   X CENTER ON YOURSELF","L1 R1 MOVE EIGHT BLOCKS WEST OR EAST",
       "A CONFIRM AND TRACK   B CANCEL","Y ON YOUR WAYPOINT TO REMOVE IT",
       "TRY MARKING THE ENTRANCE TO A CAVE","START THEN L2 FOR SHARED TRAIL POSTS",
       "AIM AT A POST AND TAP Y TO ADD A SIGN"},
      {"START THEN L2   Y FOR THE TRAIL POST PLAN","SET TWO PLANKS UNDER ONE LANTERN",
       "AIM AT ANY OF THE THREE BLOCKS AND TAP Y","LEFT RIGHT PICK A PRESET   X TYPE A NAME",
       "START APPLIES THE NAME   A SAVES THE SIGN","DOWN TO CHOOSE A CREST THEN DYE THEN ARROW",
       "ALL PLAYERS CAN SEE AND EDIT THE SIGN","START L2   CHOOSE A POST   A TRACK IT",
       "SEL+R1 ZOOMS IN IF TWO POSTS ARE CLOSE","TO REMOVE A SIGN   Y AT THE POST THEN SEL+R1",
       "A TO CLEAR   B TO CANCEL   R2 MINES BARE POSTS"},
      {"SOLO OR HOST   START FOR THE CAMP MENU","SAVE WORLD KEEPS YOU IN THE GAME",
       "SAVE AND LEAVE RETURNS TO THE TITLE","WAIT FOR THE TITLE BEFORE POWERING OFF",
       "TO TRY A NEW BUILD ON A COPY","CHOOSE LOCAL WORLD AND YOUR OLD SLOT",
       "X COPY WORLD   LEFT RIGHT EMPTY SLOT","A TO COPY   B TO CANCEL",
       "A COPY KEEPS YOUR ORIGINAL IN ITS SLOT","PLAY THE NEW COPY OR HOST IT FOR TWO",
       "CHECK THE SLOT NUMBER BEFORE YOU START"},
      {"TITLE X THEN Y   DEFEND THE LAMP","LEFT RIGHT PICK A COURT   L1 R1 CHARM",
       "A STARTS YOUR BUILD COUNTDOWN","L2 PLACE COVER   R2 MINE OR ATTACK",
       "UP STARTS THE NEXT WAVE EARLY","R1 FACE WISP   L1 FACE LAMP",
       "EMBER SEEKS THE LAMP   VIOLET SEEKS YOU","HIT AN EMBER TO DRAW IT AWAY",
       "B CATCH ON THE FLASH   Y EAT BERRIES","X AT THE LAMP   4 SUNSTONE MEND 2 LIGHTS",
       "START PAUSE   CLEAR ALL 3 WAVES TO WIN"},
      {"NIGHT WISPS   EXPEDITION AND DUSK RUSH","EMBER SLOWS THEN RUSHES STRAIGHT IN",
       "VIOLET WEAVES BEFORE IT CLOSES","PINK EYES WARN OF THE NEXT STRIKE",
       "FACE THE WISP   HOLD R2 TO ATTACK","THE CROSS FLASH AND HP BAR CONFIRM A HIT",
       "WATCH THE TEAL BAR FOR THE NEXT STRIKE","RELEASE R2 BEFORE MINING AGAIN",
       "X X THEN R1   CHOOSE A CHARM","A BELL SWEEP HITS A GROUP IN FRONT",
       "THE STAR ROD CAN REACH TWELVE BLOCKS"},
      {"NIGHT SHELTERS   WALLS AND LIGHTS","R2 GATHER WOOD   DOWN CRAFT PLANKS",
       "L2 STACK PLANKS TO SEAL A PASSAGE","A LOW WALL CAN BE CLIMBED",
       "WISPS FOLLOW OPENINGS AROUND CORNERS","GLASS BLOCKS ATTACKS IN BOTH DIRECTIONS",
       "LEAVE TWO BLOCKS OF HEADROOM IN A HALL","KEEP THE FLOOR DRY AND GIVE WALKERS SPACE",
       "A ROOM AT THE SIDE LETS TWO PEOPLE PASS","IN LANTERN WATCH PLANKS CAN BREAK",
       "USE COVER TO BUY TIME TO MEND THE LAMP"},
      {"WIN A WATCH TO OPEN ECLIPSE THERE","TITLE X THEN Y   CHOOSE YOUR COURT",
       "Y CHANGES BETWEEN NORMAL AND ECLIPSE","EXPECT TWELVE WISPS AND A DOUBLE GATE",
       "THE LAMP LOSES TWO LIGHTS PER HIT","R2 HIT AN EMBER BEFORE IT REACHES HOME",
       "GOLD   NO DAMAGE TO THE LAMP","SILVER   KEEP AT LEAST FOUR LIGHTS",
       "BRONZE   KEEP THE LAMP LIT","BEST RESULTS STAY HERE FOR EACH CHARM",
       "WATCH ROUNDS LEAVE ISLAND SAVES ALONE"},
      {"A GOLD STONE SLIDES UNDER THE GLASS","LOOK ALONG THE FLOOR   L2 SLIDE",
       "Y OPENS THE FLOOR MAP","UP ALWAYS POINTS AWAY FROM THE ENTRANCE",
       "USE THE PAD OR LEFT STICK TO AIM","A SENDS THE STONE ALL THE WAY TO A STOP",
       "CROSS EVERY PINK FLOWER TO LIGHT IT","FINISH ON THE STAR   SLATE BLOCKS A SLIDE",
       "X TAKES BACK ONE SLIDE   Y SHOWS A HINT","START THEN A TO RESET   B TO LEAVE",
       "GOLD AT PAR   X TO TRACK THE NEXT FLOOR"},
      {"THREE MOONWINGS LIVE ON THE FAR SHORES","R1 AT THE TITLE FOR A NEW WIDE WORLD",
       "ATLAS THEN SEL+L1 FOR FAR SHORES","LEFT RIGHT PICK AN ISLAND   DOWN TO SALT",
       "Y SWITCH TO THE HOLLOW   X TAKE FERRY","FOLLOW THE ROAD TO THE MINE RAMP",
       "R2 CUT A PATH THROUGH BOTH SALT WALLS","L2 TAKE THE LENS ON THE PEDESTAL",
       "CONTINUE DOWN THE STAIRS BEHIND IT","FIND THE THREE DOORS   Y ON A FLOOR",
       "THREE STARS   X GUIDES YOU TO THE FERRY"},
      {"FREE A MOONWING BY LIGHTING THREE STARS","EACH ISLAND HAS THREE FLOORS OF ITS OWN",
       "THE FIRST WING FINDS EXPOSED COPPER","THE SECOND ALSO FINDS SUNSTONE",
       "LOOK BELOW Y15 FOR A FLUTTERING SCOUT","CHECK THE ORE NEXT TO ITS BRIGHT TAIL",
       "GLASS AND STONE HIDE A VEIN","EQUIP A DRILL TO MINE SUNSTONE",
       "THREE WINGS CUT STONE AND ORE FASTER","YOUR WHOLE CREW SHARES THESE REWARDS",
       "R2 ON THE SURFACE ATLAS TO HIDE LIGHTS"},
      {"NEW WIDE ISLANDS HAVE ALL NINE FLOORS","YOU CAN ADD THEM TO A COPY OF AN OLD SAVE",
       "HIGHLIGHT THE WORLD IN WORLD SELECT","X COPY   CHOOSE AN EMPTY SLOT",
       "COMPACT ISLAND   X CHOOSE AN ARCHIPELAGO","WIDE ISLAND   L2 TURN ADD HOLLOWS ON",
       "A MAKES THE COPY   THE ORIGINAL STAYS","THE MINE SITES ARE CHECKED FIRST",
       "A BUILD OR DIG IN THE WAY CANCELS IT","KEEP YOUR WORK AND TRY ANOTHER ISLAND",
       "OPEN THE NEW SLOT AND VISIT FAR SHORES"}};
  _Static_assert(LEN(lines)==GUIDE_PAGES,"guide navigation");
  if(indexCursor>=0) { guide_index(cur);return; }
  guide_title(contents+guide_position(cur));
  if (!cur) control_guide();
  else for(int i=0;i<11;i++)
    text(-1,43+i*15,i%2 ? WHITE : TEAL,1,"%s",lines[cur][i]);
  GuideLink link=guide_link(cur);
  if (link.label) text(-1,222,GOLD,1,"Y %s   X INDEX   < > PAGE   B BACK",link.label);
  else if (!cur && can_learn())
    text(-1,222,GOLD,1,"%s",coach.active ? "Y PAUSE LESSONS   L1 R1 STEP   X INDEX   B BACK" :
         "Y CAMP LESSONS   X INDEX   < > PAGE   B BACK");
  else text(-1,222,WHITE,1,"< > PAGE     X INDEX     B CLOSE");
}
static void atlas(void) {
  if (cur==3) { beacon_journal(); return; }
  if (cur==2) {
    text(-1,44,GOLD,1,"%s",s.loss ? "VILLAGE REQUESTS" : "VILLAGE REQUESTS    Y LODGES");
    if (s.crit[6].kind!=FARMER) {
      text(-1,92,DIM,1,"NO VILLAGES ON THIS ISLAND");
      text(-1,110,WHITE,1,"START A NEW SLOT FOR VILLAGES");
      return;
    }
    for (int i=0;i<2;i++) {
      int stage=s.trust[i], y=61+51*i;
      text(52,y,tracking==i+1 ? GOLD : TEAL,1,"%s  X%d   TRUST %d/%d",i?"EAST":"WEST",village_x(6+i*2),stage,LEN(projects));
      if (stage<LEN(projects)) {
        const Project *job=projects+stage;
        text(52,y+13,WHITE,1,"%s",job->name);
        Trade d=job->deal;
        text(52,y+26,GOLD,1,"%s %d %s FOR %d %s",resident(6+i*2+(job->role==BAKER)),d.cost,names[d.pay],d.count,names[d.product]);
      } else {
        text(52,y+13,WHITE,1,"NIGHT MARKET  %s",night_market(i) ? "OPEN" : "AFTER DARK");
        text(52,y+26,GOLD,1,"%s 2 MOSAIC   %s 1 GLASS",resident(6+i*2),resident(7+i*2));
      }
    }
    text(-1,165,GOLD,1,"X TRACK %s   EQUIP GOODS AND USE L2",tracking==1 ? "WEST" : tracking==2 ? "EAST" : "OFF");
    if (night_market(0) || night_market(1)) {
      text(-1,181,WHITE,1,"GROWERS GIVE 2 FLEECE");
      text(-1,194,TEAL,1,"BAKERS GIVE 2 LANTERNS");
      return;
    }
    if (s.trust[0]==FRIENDS || s.trust[1]==FRIENDS) {
      text(-1,181,WHITE,1,"Y AT THE GLAZED OVEN   REEF POT");
      text(-1,194,TEAL,1,"LIGHT THE MARKET TO COOK MOON TART");
      return;
    }
    text(-1,181,WHITE,1,"%s",market_hours() ? "GROWER 3 CEDAR / BAKER 4 BRICKS" :
        showers() || sun()<.36f ? "SHELTERING AT THE COTTAGES" : "WORKING IN THE FIELDS");
    text(-1,194,TEAL,1,"%s",market_hours() ? "GET 2 FLEECE / 2 COPPER" :
         "ROAD MARKET OPENS AT 10:40");
    return;
  }
  if (cur) {
    text(-1, 44, GOLD, 1, "CREW JOURNAL   %d / 6", badges());
    for (int i = 0; i < 6; i++) {
      int y = 64 + i * 15;
      int complete = s.deeds[i] == goals[i];
      box(57, y, 6, 6, complete ? TEAL : PURPLE);
      text(72, y, complete ? TEAL : WHITE, 1, "%s", quests[i]);
      text(230, y, GOLD, 1, "%d/%d", s.deeds[i], goals[i]);
    }
    text(-1, 160, badges() >= 3 ? TEAL : DIM, 1, "3   HOLD JUMP TO GLIDE");
    text(-1, 173, badges() >= 6 ? TEAL : DIM, 1, "6   UP TO TOGGLE FLIGHT");
    if (!s.parcel[0]) text(-1,188,WHITE,1,"RIGHT   VILLAGE REQUESTS");
    else if (parcel_count()==4) text(-1,188,GOLD,1,"CINDER   HALF HUNGER ABOVE GROUND");
    else text(-1,188,GOLD,1,"LOST PARCELS %d/4   X %s",parcel_count(),
      tracking==TRACK_PLACE+PARCELS ? "UNTRACK" : "TRACK NEAREST");
    return;
  }
  chart();
}
static const char *saved_area(const State *state) {
  V q=state->p[0].pos;
  int i=shore_id(fl(q.x),fl(q.z));
  if (state->far.layout && i>=0) return coasts[coast_kind(state->far.layout,i)].name;
  if (state->lagoon && q.z>=73 && q.z<104 && fabsf(q.x-64)<20) return "LAGOON";
  if (q.y<13) return "CAVES";
  if (state->crit[FERN].kind==1 && state->crit[FERN].hp>=WAITING_FERN &&
      fabsf(q.x-GROVE_X)<8 && q.z>=28 && q.z<46) return "GROVE";
  if (q.y>=24) return "RIDGE";
  if (state->crit[6].kind==FARMER && fabsf(q.z-64)<10) {
    if (fabsf(q.x-43)<10) return "WEST TOWN";
    if (fabsf(q.x-85)<10) return "EAST TOWN";
  }
  if (fabsf(q.x-64)<9 && fabsf(q.z-64)<9) return "CAMP";
  return "WILDS";
}
static void menuart(void) {
  char a[90];
  if (page==MAP && cur==0) { chart(); return; }
  dim(152);
  panel(37, 12, 246, 215);
  if (page==PAUSED && riding(me)) {
    text(50,22,GOLD,2,"RAILWAY");
    plate(164,20,108,18,TEAL);
    text(172,25,WHITE,1,"LEFT  RAIL GUIDE");
  } else if (page==PAUSED && !aloft(me) && !s.loss && !down(me)) {
    text(50,22,GOLD,2,"CAMP MENU");
    plate(165,20,112,18,TEAL);
    text(170,25,WHITE,1,"RIGHT OUTINGS");
    text(254,25,GOLD,1,"%d/8",stamp_count());
  } else text(-1, 22, GOLD, 2, "%s", labels[page]);
  if (page == MAP)
    atlas();
  if (page == PAUSED) {
    for (int i = 0; i < entries(); i++)
      row(i, 49 + i * 18, client && i == 5 ? "LEAVE WORLD" :
          i==1 && riding(me) ? "RAIL GUIDE" : i==4 && aloft(me) ? "RETURN TO PIER" : i==1 && aloft(me) ? "COURSE OPTIONS" : pausemenu[i],
          i==1 && riding(me) ? "SELECT" :
          i==2 && coach.active ? "Y IN GUIDE TO PAUSE" :
          i!=cur ? "" : i==3 ? "SOUND LOOK PAD" : i==2 ? "HOW THINGS WORK" :
          i==1 && !aloft(me) ? "PLACES AND DEEDS" : i==4 && !aloft(me) ? "GO TO COT OR CAMP" :
          i==5 && !client ? "KEEP PLAYING" : i==6 ? "TO TITLE SCREEN" : "");
    if (riding(me)) text(-1,184,GOLD,1,"LANTERN LINE   R1 CREW   X CAMERA");
    else if (aloft(me))
      text(-1,184,TEAL,1,"IN COURSE   SELECT TO RETRY OR RETURN");
    else text(-1,177,TEAL,1,"SHAPE   %s",shapes[pattern]);
    text(-1, riding(me) || aloft(me) ? 195 : 187, DIM, 1, "%s",
         riding(me) ? "SAVE TO KEEP YOUR CART AND DELIVERY TIME" :
         aloft(me) ? "SAVE TO KEEP YOUR TIME AND PROGRESS" :
         pattern==ARCH ? "5 WIDE   4 HIGH   13 BLOCKS" :
         pattern==BRIDGE ? "3X5 WITH RAILS   25 BLOCKS" :
         stamp_cost(pattern) ? "AIM AT NEAR EDGE OF LEVEL 3X4" :
         floats(pattern) && !rail_plan(pattern) ? "AIM AT LEVEL SHORE OR WATER" :
         pattern==WAYGATE ? "AIM AT MIDDLE OF LEVEL 3 WIDE" :
         pattern==TRAIL_POST ? "AIM AT GROUND   Y ON POST TO SIGN" :
         rail_plan(pattern) ? "L2 LAY TRACK   Y RIDE FROM ON TOP" :
         pattern>=GARDEN ? "AIM AT NEAR EDGE OF LEVEL 3X3" :
         pattern==CLOCKWORK ? "1 PLANK   L2 FORECAST" :
         pattern==CHIMES ? "1 PLANK   L2 PLAY   Y EDIT SONG" :
         pattern==KILN ? "1 BRICK   FEED FRUIT AND PLANK" :
         pattern==ENTRY ? "2 PLANKS   L2 OPEN OR CLOSE" :
         pattern==LIBRARY ? "1 PLANK   L2 READ" :
         pattern==GABLE ? "5X5 ROOF   25 BLOCKS" :
         pattern==STAIRS ? "3 STEPS   6 BLOCKS" :
         client || listenfd >= 0 ? "ONLINE - TIME CONTINUES" : modes[s.mode]);
    if (!riding(me) && !aloft(me)) {
      harbor_button(46,199,"L1","PLANS",TEAL);
      harbor_button(128,199,"R1","CREW",TEAL);
      harbor_button(205,199,"R2","TOOLS",TEAL);
      if (!notice[0] && !coach.active) {
        harbor_button(46,213,"Y","SHAPE",GOLD);
        harbor_button(128,213,"X",third ? "1ST PERSON" : "3RD PERSON",0x86c6ff);
        harbor_button(222,213,"B","PLAY",DIM);
      }
    }
  }
  if (page == CONNECT) {
    for (int i = 0; i < 5; i++) {
      snprintf(a, sizeof a, "< %d >", i ? addr[i - 1] : guest);
      row(i, 48 + i * 19, i ? "IPV4 BYTE" : "GUEST SLOT", a);
    }
    row(5, 146, "JOIN ADDRESS", "TCP 36470");
    row(6, 165, "USB VIA PC OR MAC", "TETHER");
    text(-1, 188, DIM, 1, "%s",cur==6 ? "START THE USB LINK ON THE COMPUTER FIRST" : "EACH GUEST NEEDS A UNIQUE SLOT");
  }
  if (page == WAITING)
    text(-1, 92, TEAL, 1, "WAITING FOR WORLD...");
  if (page == OPTIONS) {
    int first=min(entries()-10,max(cur-5,0));
    for (int i = first; i < first+10; i++) {
      snprintf(a, sizeof a, "%d",i==1 ? farclip : i==2 ? sense : i==3 ? sound : music);
      row(i, 44 + (i-first)*15,
          ((const char *[]){"PICTURE", "VIEW DISTANCE", "LOOK SPEED", "SOUND EFFECTS",
                            "SHOW FPS", "CAMERA", "MUSIC", "FRAME RATE", "INVERT LOOK", "MOTION",
                            "WISP AIM", "SEL+L1 SPRINT", "IDLE PAUSE", "HUD", "RETURN"})[i],
          i == 0   ? (hd ? "SHARP" : "FAST")
          : i == 4 ? (showfps ? "ON" : "OFF")
          : i == 5 ? (third ? "THIRD PERSON" : "FIRST PERSON")
          : i == 7 ? (frameRate==FPS_HALF ? "HALF SYNC" : "NATIVE SYNC")
          : i == 8 ? (invertLook ? "ON" : "OFF")
          : i == 9 ? (rawCamera ? "DIRECT" : "SMOOTH")
          : i == 10 ? (manualAim ? "MANUAL" : "FOLLOW ON R2")
          : i == 11 ? (toggleSprint ? "TOGGLE" : "HOLD")
          : i == 12 ? (keepRunning ? "OFF" : "45 SECONDS")
          : i == 13 ? ((const char *[]){"FIELD","QUIET","TEXT"})[hudStyle]
          : i == 14 ? ""
                   : a);
    }
    box(276,40,2,150,0x263953);
    box(276,40+first*150/entries(),2,1500/entries(),TEAL);
    text(-1,195,TEAL,1,"%s",cur==10 ? "STICK OVERRIDES FOLLOW" :
      cur==11 ? "STOP WALKING TO END A TOGGLED RUN" :
      cur==13 ? (hudStyle==HUD_QUIET ? "STOW BELT AFTER 3S   L1 R1 TO SHOW" :
                 hudStyle==HUD_TEXT ? "NUMBERS AND TRAVEL DIRECTIONS" : "COMPASS   LIFE   FOOD   LOCAL TIME") :
      cur==12 ? "SOLO WORLDS ONLY   CO-OP STAYS LIVE" :
      cur==7 ? (frameRate==FPS_HALF ? "ONE FRAME EVERY TWO DISPLAY SCANS" : "MATCH THE DISPLAY   FASTEST RESPONSE") :
      ((const char *[]){"FAST IS NEARLY AS CLEAR BUT SMOOTHER","LOWER IS FASTER   36 SUITS MOST PLACES",
        "HOW FAST THE RIGHT STICK TURNS","STEPS TOOLS AND CREATURES","FRAMES PER SECOND IN THE CORNER",
        "ALSO X IN THE CAMP MENU","0 TURNS THE SONGS OFF","","UP ON THE STICK LOOKS DOWN",
        "SMOOTH BLENDS STEPS BETWEEN TICKS","","","","","SAVE THESE SETTINGS"})[cur]);
  }
  if (page == CONFIRM || page == FAILSAVE) {
    row(0, 86, "BACK TO MENU", "");
    row(1, 115, page == CONFIRM ? "DISCARD CHANGES" : "ABANDON SAVE", "");
  }
  text(-1, page==PAUSED && !riding(me) && !aloft(me) ? 214 : 210, notice[0] ? PINK : DIM, 1, "%s",
       notice[0]      ? notice
       : page==PAUSED && riding(me) ? "LEFT RAIL MAP    X CAMERA    B RESUME"
       : page==PAUSED && aloft(me) ? "X CAMERA   B RESUME"
       : page==PAUSED && coach.active && coach.stage==PLAN_LESSON ? "LESSON   PRESS L1 FOR BUILD PLANS"
       : page==PAUSED && coach.active && (coach.stage==LENS_LESSON || coach.stage==PHOTO_LESSON) ? "LESSON   R2 TOOLS THEN A FOR LENS"
       : page==PAUSED && coach.active && coach.stage==TRIP_LESSON ? "LESSON   PRESS RIGHT FOR OUTINGS"
       : page == PAUSED ? (riding(me) || aloft(me) || coach.active ? "B RESUME" : "")
       : page == OPTIONS && cur == 3 ? "LEFT RIGHT VOLUME   X TEST   Y PAD"
       : page == OPTIONS ? "LEFT RIGHT CHANGE   Y PAD TEST   B BACK"
       : page == MAP && cur==1 && !s.loss ? "Y GUARDIANS   LEFT RIGHT TABS   B BACK"
       : page == MAP && cur==3 && keeper_available() && savefile[0] ? "Y FLY KEEPER CIRCUIT   B BACK"
       : page==CONFIRM || page==FAILSAVE ? "UP DOWN PICK   A SELECT   B BACK"
                      : "LEFT RIGHT CHANGE    B BACK");
}
