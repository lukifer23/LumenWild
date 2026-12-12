#pragma once
#include "draw.h"
#include "copy.h"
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
  PLANS
};
static const char *shapes[] = {"SINGLE", "ROW", "WALL", "FLOOR", "STAIRS", "GABLE", "DOOR", "BOOKSHELF", "OVEN", "ARCH", "BRIDGE", "CLOCK", "MUSIC BOX", "GARDEN", "BAKEHOUSE", "LODGE"};
static int pattern, tracking;
static int page, cur, returnto, slot = 1, mode, guest = 1, hosting, freeze,
                                addr[] = {192, 168, 36, 1};
static char basepath[600], notice[44];
static D seed = 1701;
static Cmd next;
static int occupied, destination;
static D preview_sum;
static State info;
static void slotinfo(void) {
  occupied = 0;
  if (!basepath[0])
    return;
  for (int i = 0; i < 2; i++) {
    char path[680];
    snprintf(path, sizeof path, "%s/isle%d.lw%s", basepath, slot,
             i ? ".bak" : "");
    int result = loadfile(path, &info);
    if (result == 1) {
      Head header;
      memcpy(&header, packet, sizeof header);
      preview_sum = header.sum;
      occupied = i + 1;
      return;
    }
    if (result < 0)
      occupied = -1;
  }
}
static void openpage(int i) {
  if (i == TITLE)
    pattern = tracking = 0;
  if (i == CREATE)
    slotinfo();
  page = i;
  cur = 0;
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
                               "LEAVE WITHOUT SAVING",
                               "SAVE FAILED",
                               "COPY WORLD",
                               "BUILD PLANS"};
static int entries(void) {
  switch (page) {
  case TITLE:
    return LEN(title);
  case CREATE:
    return 4;
  case PAUSED:
    return client ? 6 : 7;
  case BAG:
  case VAULT:
    return ITEMS - 1;
  case BOOK:
    return LEN(recipes);
  case CONNECT:
    return 7;
  case OPTIONS:
    return 8;
  case CONFIRM:
  case FAILSAVE:
    return 2;
  default:
    return 1;
  }
}
static void warn(const char *w) { snprintf(notice, sizeof notice, "%s", w); }
static void front(void) {
  netreset();
  closeworld();
  generate(1701, 0);
  openpage(TITLE);
  freeze = 0;
}
static void launch(void) {
  if (hosting) {
    listenfd = listener(PORT, "0.0.0.0");
    if (listenfd < 0) {
      warn("PORT BUSY");
      return;
    }
  }
  int r = openworld(basepath, slot, mode, seed);
  if (r < 0) {
    closeworld();
    netreset();
    warn(r == -2 ? "SAVE SLOT ALREADY OPEN" : "CANNOT OPEN - CHECK SAVES");
    return;
  }
  if (!r && !savegame()) {
    closeworld();
    netreset();
    warn("CANNOT SAVE - CHECK SPACE");
    return;
  }
  msg(self(), badmain ? "RECOVERED BACKUP"
              : r     ? "WELCOME BACK"
                      : "SELECT FOR MAP - START FOR GUIDE");
  openpage(PLAY);
  freeze = 1;
}
static int nav(int delta) { return (cur + delta + entries()) % entries(); }
static void sendop(int op, int item) {
  if (!client && listenfd < 0 && op != RECALL) {
    if (!s.loss) {
      command(self(), op, item);
      dirty = true;
    }
    return;
  }
  next.op = op;
  next.item = item;
}
static void optionspath(char *p) { snprintf(p, 650, "%s/settings", basepath); }
static void prefs(bool save) {
  char filename[650];
  optionspath(filename);
  if (save)
    mkdir(basepath, 0700);
  FILE *f = fopen(filename, save ? "w" : "r");
  if (!f)
    return;
  if (save)
    fprintf(f, "%d %d %d %d %d %d %d\n", hd, farclip, sense, sound, showfps, third, music);
  else {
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
    }
  }
  fclose(f);
}
static void menu(int dy, int dx, int ok, int back, int tab) {
  if (page == PLAY)
    return;
  if (page == WAITING) {
    if (back)
      front();
    return;
  }
  if (page==PLANS) {
    if (back) { openpage(PAUSED); return; }
    if (dx || dy) {
      cur=(cur+dy+4*dx+LEN(shapes))%LEN(shapes);
      notice[0]=0;
    }
    if (ok) {
      if (!unlocked(cur)) { warn("EARN TRUST IN ONE VILLAGE"); return; }
      pattern=cur;
      openpage(PLAY);
      freeze=1;
      int item=pattern==KILN ? BRICK :
               pattern>=GARDEN ? lead_item(pattern) :
               pattern==ENTRY || pattern==LIBRARY || pattern==CHIMES || pattern==CLOCKWORK ? BOARD : 0;
      if (item && self()->inv[item]) sendop(EQUIP,item);
    }
    return;
  }
  if (page == MAP && cur==2 && tab && s.crit[6].kind==FARMER) {
    tracking=(tracking+1)%3;
    return;
  }
  if (page == HELP || page == MAP) {
    if (dx || dy || tab)
      cur = (cur + (dx<0 || dy<0 ? 2 : 1)) % 3;
    if (ok || back)
      openpage(returnto);
    return;
  }
  if (page == BAG || page == BOOK || page == VAULT) {
    if (back) {
      openpage(PLAY);
      freeze = 1;
      return;
    }
    if (tab || dx) {
      openpage(BAG + (page - BAG + (dx < 0 ? 2 : 1)) % 3);
      return;
    }
    if (dy)
      cur = nav(dy);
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
      destination = (destination - 1 + dx + 9) % 9 + 1;
      notice[0] = 0;
    } else if (ok) {
      const char *error = copy_slot(basepath, slot, destination, occupied, preview_sum);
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
      for (int i = 1; i < 9; i++) {
        destination = (slot - 1 + i) % 9 + 1;
        if (empty_slot(basepath, destination)) {
          openpage(COPY_SLOT);
          return;
        }
      }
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
        slot = (slot - 1 + a + 9) % 9 + 1;
        slotinfo();
        notice[0] = 0;
      }
      if (occupied && cur > 0 && cur < 3)
        return;
      if (cur == 1)
        mode = (mode + a + 4) % 4;
      if (cur == 2)
        seed = ok ? hash(millis()) % 999999 : (seed + a + 1000000) % 1000000;
      if (cur == 3 && ok)
        launch();
    }
    return;
  }
  if (page == PAUSED) {
    if (tab) {
      third = !third;
      prefs(true);
      openpage(PLAY);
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
      warn("SAVED");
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
    if (back || (ok && cur == 7)) {
      prefs(true);
      openpage(returnto);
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
static void row(int i, int y, const char *label, const char *value) {
  if (i == cur) {
    box(45, y - 4, 230, 15, 0x27485e);
    box(45, y - 4, 3, 15, TEAL);
  }
  text(54, y, cur == i ? GOLD : WHITE, 1, "%s", label);
  text(266 - 6 * strlen(value), y, cur == i ? TEAL : DIM, 1, "%s", value);
}
static void plans_panel(void) {
  int first=min(LEN(shapes)-9,max(0,cur-4));
  for (int i=first;i<first+9;i++) {
    int y=50+(i-first)*16;
    if (i==cur) box(46,y-3,89,13,0x27485e);
    text(51,y,i==cur ? GOLD : unlocked(i) ? WHITE : DIM,1,"%s",shapes[i]);
    if (!unlocked(i)) text(122,y,PINK,1,"%d",i-GARDEN+1);
  }
  text(146,50,TEAL,1,"%02d / %02d",cur+1,LEN(shapes));
  if (cur>=GARDEN) {
    Blueprint b=blueprint(cur);
    // Project the same bill of blocks from the side nearest the builder.
    for (int depth=3;depth>=-1;depth--)
      for (int y=0;y<=2;y++)
        for (int i=0;i<b.n;i++) {
          int x=b.parts[i].x,z=b.parts[i].z;
          if (x+z!=depth || b.parts[i].y!=y) continue;
          int u=218+(x-z)*15,v=113-depth*6-y*13;
          D c=tint[b.parts[i].block];
          for (int j=-14;j<=14;j++) {
            int top=v+abs(j)*6/15;
            box(u+j,top,1,13,lit(c,j<0 ? 160 : 210));
            box(u+j,v-6+abs(j)*6/15,1,12-2*(abs(j)*6/15),c);
          }
        }
    int y=135;
    for (int i=1;i<ITEMS;i++) if (b.cost[i]) {
      int have=self()->inv[i];
      text(146,y,have>=b.cost[i] || s.mode==2 ? WHITE : PINK,1,"%s",names[i]);
      text(218,y,GOLD,1,"%3d/%d",have,b.cost[i]);
      y+=12;
    }
    text(146,186,unlocked(cur)?TEAL:PINK,1,unlocked(cur) ? "3X3 LEVEL SITE" : "NEEDS TRUST %d",cur-GARDEN+1);
  } else {
    const char *description[]={"ONE BLOCK","3 WIDE","3 WIDE  2 HIGH","3X3 FLOOR","3 STEPS","5X5 ROOF",
      "L2 OPEN OR CLOSE","L2 READ TIPS","L2 BAKE PIES","5 WIDE  4 HIGH","5 LONG WITH RAILS","L2 FORECAST","L2 PLAY OR STOP"};
    int count[]={1,3,6,9,6,25,2,1,1,13,25,1,1};
    text(146,84,GOLD,1,"%s",shapes[cur]);
    text(146,106,WHITE,1,"%s",description[cur]);
    text(146,134,TEAL,1,"%d %s",count[cur],cur==KILN ? "BRICK" :
      cur==ENTRY || cur==LIBRARY || cur==CLOCKWORK || cur==CHIMES ? "PLANKS" : "BLOCKS");
    text(146,178,DIM,1,"LEFT RIGHT SKIP 4");
  }
}
static void trail(Player *p) {
  if (!tracking || s.crit[6].kind!=FARMER) return;
  int town=tracking-1,stage=s.trust[town];
  if (stage>=LEN(projects)) {
    text(-1,54,GOLD,1,"%s FRIENDS",town ? "EAST":"WEST");
    return;
  }
  const Project *job=projects+stage;
  Mob *m=&s.crit[6+town*2+(job->role==BAKER)];
  float dx=m->pos.x-p->pos.x,dz=m->pos.z-p->pos.z;
  float angle=remainderf(atan2f(dx,-dz)-p->yaw,2*PI);
  int distance=(int)hypotf(dx,dz);
  const char *turn=distance<2 ? "HERE" : fabsf(angle)<.18f ? "AHEAD" : angle<0 ? "LEFT" : "RIGHT";
  Trade t=job->deal;
  box(43,50,234,14,INK);
  text(-1,53,p->inv[t.pay]>=t.cost ? TEAL : GOLD,1,"%s %s %d   %s %d/%d",
       job->role==FARMER ? "MOSS" : "SOL",turn,distance,names[t.pay],p->inv[t.pay],t.cost);
}
static void hud(void) {
  Player *p = self();
  trail(p);
  Angler a=s.anglers[me];
  if (a.airUsed) {
    box(110,33,100,13,INK);
    text(114,36,WHITE,1,"AIR");
    box(136,36,70,6,PURPLE);
    box(136,36,(AIR_TICKS-a.airUsed)*70/AIR_TICKS,6,a.airUsed>270 ? PINK : TEAL);
  } else if (a.timer || p->belt[p->slot]==BEAN) {
    box(78,33,164,13,INK);
    if (a.timer) text(-1,36,a.timer<=REEL_TICKS ? GOLD : TEAL,1,"%s",
         a.timer<=REEL_TICKS ? "BITE - L2 REEL NOW" : "WAIT FOR THE BITE");
    else text(-1,36,TEAL,1,"SUNFIN %d   SEEDS FOR BAIT",a.fish);
  }
  panel(5, 5, 87, 24);
  text(10, 10, PINK, 1, "HP");
  text(10, 19, GOLD, 1, "FD");
  for (int i = 0; i < 10; i++) {
    box(25 + i * 6, 10, 5, 6, i < p->hp ? PINK : PURPLE);
    box(25 + i * 6, 20, 5, 5, i < p->food ? GOLD : PURPLE);
  }
  panel(204, 5, 110, 24);
  text(209, 10, WHITE, 1, "DAY %d   %s", s.days + 1,
       showers() ? (p->pos.y+1.57f>=24 ? "SNOW" : storm() ? "STORM" : "RAIN") : mist() ? "MIST" : sun() < .36 ? "NIGHT" : "LIGHT");
  text(209, 19, TEAL, 1, s.won ? "BEACON LIT" : "SEALS %d/3", s.seals);
  if (showfps)
    text(101, 9, GOLD, 1, "%d FPS", fps);
  if (client || listenfd >= 0) {
    int n = 0;
    for (int j = 0; j < N; j++)
      n += s.p[j].active;
    text(103, 19, WHITE, 1, "CREW %d  P%d", n, me);
  }
  for (int i = 0; i < 8; i++) {
    int x = 43 + i * 29, m = p->belt[i], a = p->inv[m];
    box(x, 204, 28, 32, i == p->slot ? GOLD : 0x4d5675);
    box(x + 2, 206, 24, 28, INK);
    icon(x + 6, 208, m, 2);
    if (s.mode == 2)
      text(x + 11, 226, TEAL, 1, "+");
    else
      text(x + 5, 226, a ? WHITE : PINK, 1, "%3d", a);
  }
  box(155, 119, 11, 3, INK);
  box(159, 115, 3, 11, INK);
  box(156, 120, 9, 1, WHITE);
  box(160, 116, 1, 9, WHITE);
  Hit h = aim(p);
  if (p->mine && h.k >= 0) {
    box(143, 129, 34, 4, INK);
    box(144, 130, min(32, p->mine * 32 / cost(p, world[h.k])), 2, GOLD);
  }
  int target = victim(p, fminf(4, h.t));
  bool cast=target<0 && cast_cell(p,h)>=0;
  if (!a.timer && cast) {
    box(96,139,128,12,INK);
    text(-1,141,TEAL,1,"%s",s.mode==2 ? "L2 CAST" : p->inv[BEAN] ? "L2 CAST - 1 SEED" : "OUT OF BAIT");
  } else if (!a.timer && (target >= 0 || h.k >= 0)) {
    const char *label = target < 0 ? names[world[h.k]]
        : s.crit[target].kind==MOTH ? (bonded(&s.crit[target]) ? "GLOWMOTH - BONDED" : "GLOWMOTH - L2 FEED 1 BERRY")
        : s.crit[target].kind >= TRADER ? offer(&s.crit[target],p->belt[p->slot]).label
        : s.crit[target].kind == 2 ? "DUSK WISP"
        : s.crit[target].wait ? "GRAZER - RESTING"
        : p->belt[p->slot] == BUSH ? "L2 FEED FOR FLEECE" : "GRAZER - OFFER BERRIES";
    if (target<0 && door(world[h.k]))
      label=open_door(world[h.k]) ? "L2 CLOSE DOOR" : "L2 OPEN DOOR";
    if (target<0 && h.k>=0) {
      int a=world[h.k];
      if (a==CLOCK_BLOCK) label="L2 TIME AND WEATHER";
      if (a==MUSIC_BOX || a==MUSIC_ON) label=a==MUSIC_BOX ? "L2 PLAY MUSIC BOX" : "L2 STOP MUSIC BOX";
      if (a==OVEN) label=s.anglers[me].fish && p->belt[p->slot]==BEAN ?
          "L2 COOK  1 SUNFIN + 1 PLANK" : "L2 BAKE  1 FRUIT + 1 PLANK";
      if (a==READY) label="L2 TAKE TWO PIES";
      if (a==SPROUT || a==BLOOM)
        label=watered(h.k) ? (a==BLOOM ? "IRRIGATED BLOOM" : "IRRIGATED SEED") : names[a];
    }
    char timer[36];
    if (target >= 0 && s.crit[target].kind == 1 && s.crit[target].wait > 0) {
      snprintf(timer, sizeof timer, "GRAZER RESTING  %dS", (s.crit[target].wait+29)/30);
      label = timer;
    }
    int w = strlen(label) * 6 + 10;
    box(160 - w / 2, 139, w, 12, INK);
    text(-1, 141, DIM, 1, "%s", label);
  }
  const char *note = a.timer ? (a.timer>REEL_TICKS ? "SWITCH ITEM TO CUT LINE" : "SUNFIN ON THE LINE") : p->ttl ? p->note : names[p->belt[p->slot]];
  int nw = strlen(note) * 6 + 10;
  box(160 - nw / 2, 188, nw, 13, INK);
  text(-1, 191, p->ttl ? TEAL : WHITE, 1, "%s", note);
  if (p->hurt > 28) {
    box(0, 0, 320, 2, PINK);
    box(0, 238, 320, 2, PINK);
  }
  if (s.won && s.victoryTicks > 0) {
    panel(36, 65, 248, 63);
    text(-1, 75, GOLD, 2, "DAWN RESTORED");
    text(-1, 98, TEAL, 1, "DAY %d   SCORE %d", s.days + 1, p->score);
    text(-1, 112, WHITE, 1, "THE ISLES ARE SAFE - KEEP BUILDING");
  }
  if (s.loss) {
    panel(36, 78, 248, 65);
    text(-1, 89, PINK, 2, "DUSK FELL");
    text(-1, 111, WHITE, 1, "SCORE %d - SEALS %d", p->score, s.seals);
    text(-1, 124, GOLD, 1, "START TO LEAVE - TRY A NEW SLOT");
  }
}
static void guide(void) {
  static const char *lines[][11] = {
      {"MOVE   LEFT STICK / WASD", "LOOK   RIGHT STICK / ARROWS",
       "R2     DIG / REPEL    HOLD", "L2     PLACE / USE SHRINE",
       "L1 R1  CHANGE BELT SLOT", "A      JUMP / SWIM UP",
       "B      DESCEND / BACK", "X      PACK     Y  EAT",
       "SELECT ATLAS    START PAUSE", "CREATIVE   UP TO FLY",
       "START THEN X   CHANGE CAMERA"},
      {"RESTORE THE FALLEN DAWN", "FIND 3 GOLD SEALS ON YOUR MAP",
       "USE THE GOLD CUBE AT EACH", "DIG COPPER AND GATHER WOOD",
       "MAKE A DRILL IN WORKBENCH", "DIG SUNSTONE BELOW Y 13",
       "CRAFT A CORE - USE CAMP ALTAR", "LANTERNS WARD OFF NIGHT WISPS",
       "USE A COT TO SET RESPAWN", "PLANT SEEDS ON MEADOW OR DIRT",
       "PACK LEFT/RIGHT CHANGES TABS"},
      {"VILLAGES ON THE CAMP ROAD", "WEST 43 64     EAST 85 64",
       "MOSS TRADES BERRIES FOR SEEDS", "PLANT BESIDE WATER FOR FAST GROWTH",
       "L2 HARVEST GOLD SUNFRUIT", "MOSS BUYS FRUIT FOR PLANKS",
       "OVEN L2   1 FRUIT AND 1 PLANK", "TAKE TWO PIES WHEN GOLD",
       "SOL BUYS PIES FOR COPPER", "SOL TRADES STONE FOR BRICKS",
       "STORMS   WEAR CLOAK OR SHELTER"}};
  for (int i = 0; i < 11; i++)
    text(-1, 49 + i * 13, i % 2 ? WHITE : TEAL, 1, "%s", lines[cur][i]);
}
static void atlas(void) {
  if (cur==2) {
    text(-1,44,GOLD,1,"VILLAGE REQUESTS");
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
        text(52,y+26,GOLD,1,"%s",job->deal.label);
      } else {
        text(52,y+13,WHITE,1,"FRIENDS   BETTER SEED AND PIE DEALS");
        text(52,y+26,GOLD,1,"9 SEEDS PER BERRY   3 COPPER PER SALE");
      }
    }
    text(-1,165,GOLD,1,"X TRACK %s   EQUIP GOODS AND USE L2",tracking==1 ? "WEST" : tracking==2 ? "EAST" : "OFF");
    text(-1,181,WHITE,1,"%s",market_hours() ? "MOSS 3 CEDAR / SOL 4 BRICKS" :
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
    text(-1, 188, WHITE, 1, "RIGHT   VILLAGE REQUESTS");
    return;
  }
  Player *p = self();
  for (int x = 0; x < W; x++)
    for (int z = 0; z < W; z++) {
      int h = top(x, z);
      pixels[z + 44][x + 55] =
          h < 15 ? tint[SEA] : lit(tint[at(x, h - 1, z)], min(300, h * 12));
    }
  for (int i = 0; i < 4; i++) {
    int x = px[i], z = pz[i];
    bool live = false;
    for (int y = 1; y < H; y++)
      if (at(x, y, z) == RELIC)
        live = true;
    box(53 + x, 42 + z, 5, 5, live ? GOLD : INK);
  }
  if (s.crit[6].kind==FARMER) {
    for(int i=6;i<=8;i+=2) box(53+village_x(i),106,5,5,TEAL);
    text(190,105,TEAL,1,"VILLAGES");
  }
  if (glowdeep()) {
    box(53+MOUTH,42+58,5,5,0xb78cff);
    for (int id=WEST_MOTH;id<=EAST_MOTH;id++)
      box(53+roost_x(id),42+FORK_Z,5,5,bonded(s.crit+id) ? GOLD : 0xb78cff);
    text(190,169,0xd8bfff,1,"MOTHS %d/2",glow_rank());
    text(-1,199,WHITE,1,"%s",glow_rank()==2 ? "LIGHT + HALF HUNGER / PIP BUYS ORE" :
      "CAVE 68 58 - FEED BOTH MOTHS BERRIES");
  }
  if (s.lagoon) {
    box(53+64,42+82,5,5,0x58bfff);
    text(190,37,0x58bfff,1,"PIER 64 82");
  }
  box(117, 106, 5, 5, PINK);
  for (int j = 0; j < N; j++)
    if (s.p[j].active) {
      V q = s.p[j].pos;
      box(54 + q.x, 43 + q.z, 3, 3, j == me ? WHITE : TEAL);
    }
  box(54 + p->pos.x + 4 * sinf(p->yaw), 43 + p->pos.z - 4 * cosf(p->yaw), 2, 2,
      INK);
  if (s.pinTime) {
    box(52 + s.pinX, 41 + s.pinZ, 7, 7, 0xff5af3);
    text(190, 180, 0xff5af3, 1, "PING %d %d", s.pinX, s.pinZ);
  }
  text(-1, 188, GOLD, 1, "RIGHT   CREW JOURNAL");
  text(190, 49, WHITE, 1, "YOU %d %d", (int)p->pos.x, (int)p->pos.z);
  text(190, 63, TEAL, 1, "HEIGHT %d", (int)p->pos.y);
  text(190, 79, GOLD, 1, "GOLD SEALS");
  text(190, 93, PINK, 1, "CAMP 64 64");
  text(190, 117, DIM, 1, "SCORE %d", p->score);
  text(190, 129, DIM, 1, "DEATHS %d", p->deaths);
  text(190, 145, TEAL, 1, "SEED");
  text(190, 157, WHITE, 1, "%u", s.seed);
}
static void menuart(void) {
  char a[90];
  Player *p = self();
  if (page == TITLE) {
    dim(56);
    box(31, 18, 258, 44, INK);
    box(31, 18, 258, 2, GOLD);
    box(31, 60, 258, 2, TEAL);
    text(-1, 25, 0x995534, 3, "LUMENWILD");
    text(-1, 23, GOLD, 3, "LUMENWILD");
    text(-1, 49, TEAL, 1, "THE LANTERN ISLES");
    for (int j = 0; j < 2; j++) {
      int x = j ? 259 : 48;
      icon(x, 30, LAMP, 2);
      box(x + 4, 26, 8, 3, GOLD);
      box(x + 5, 46, 6, 2, TEAL);
    }
    panel(72, 77, 176, 120);
    for (int i = 0; i < 6; i++) {
      if (i == cur) {
        box(78, 83 + 18 * i, 164, 17, 0x28435b);
        box(78, 83 + 18 * i, 3, 17, TEAL);
        text(86, 88 + i * 18, GOLD, 1, ">");
      }
      text(-1, 88 + i * 18, i == cur ? GOLD : WHITE, 1, "%s", title[i]);
    }
    box(0, 221, 320, 19, INK);
    text(-1, 227, notice[0] ? PINK : DIM, 1, "%s",
         notice[0] ? notice : "A SELECT     B BACK     0.9");
    return;
  }
  dim(152);
  panel(37, 12, 246, 215);
  text(-1, 22, GOLD, 2, "%s", labels[page]);
  if (page==PLANS) plans_panel();
  if (page == HELP)
    guide();
  if (page == MAP)
    atlas();
  if (page == COPY_SLOT) {
    text(-1, 56, GOLD, 1, "FROM SLOT %02d   %s", slot, occupied == 2 ? "BACKUP" : "SAVED");
    text(-1, 75, WHITE, 1, "%s   DAY %d", modes[info.mode], info.days + 1);
    snprintf(a, sizeof a, "< %02d >", destination);
    row(0, 104, "COPY TO SLOT", a);
    int free_slot = empty_slot(basepath, destination);
    text(-1, 137, free_slot ? TEAL : PINK, 1, "%s", free_slot ? "EMPTY SLOT" : "PROTECTED - CHOOSE AN EMPTY SLOT");
    text(-1, 169, DIM, 1, "INCLUDES CREW PACKS AND VAULT");
    text(-1, 183, DIM, 1, "ORIGINAL WILL STAY IN PLACE");
  }
  if (page == CREATE) {
    snprintf(a, sizeof a, "< %02d >", slot);
    row(0, 54, "SAVE SLOT", a);
    row(1, 77, "MODE", modes[occupied > 0 ? info.mode : mode]);
    snprintf(a, sizeof a, "%06u", occupied > 0 ? info.seed : seed);
    row(2, 100, occupied ? "SEED" : "SEED / A REROLL", a);
    row(3, 123, hosting ? "HOST / RESUME" : "PLAY / RESUME", "A");
    if (occupied < 0)
      text(-1, 148, PINK, 1, "UNREADABLE SAVE - SLOT PROTECTED");
    else if (occupied > 0)
      text(-1, 148, GOLD, 1, "DAY %d   SEALS %d   %s", info.days + 1,
           info.seals,
           info.loss  ? "ENDED"
           : info.won ? "RESTORED"
                      : "RESUME");
    else
      text(-1, 148, TEAL, 1, "%s",
           ((const char *[]){"RESTORE DAWN / SURVIVE AT NIGHT",
                             "QUIET BUILDING / NO HUNGER",
                             "ENDLESS MATERIALS / FLIGHT",
                             "RESTORE DAWN IN THREE DAYS"})[mode]);
    if (occupied > 0)
      text(-1, 166, occupied == 2 ? PINK : DIM, 1, "%s  HP %d  PLANKS %d",
           occupied == 2 ? "BACKUP" : "SAVED", info.p[0].hp, info.p[0].inv[BOARD]);
    else if (!occupied)
      text(-1, 166, DIM, 1, "NEW WORLD - EMPTY SLOT");
    text(-1, 181, hosting ? PINK : WHITE, 1, "%s",
         hosting ? "HOST ON A TRUSTED LINK ONLY"
                 : "NO AUTOMATIC WORLD REPLACEMENT");
  }
  if (page == PAUSED) {
    for (int i = 0; i < entries(); i++)
      row(i, 52 + i * 19, client && i == 5 ? "LEAVE WORLD" : pausemenu[i], "");
    text(-1, 184, TEAL, 1, "Y CYCLE   < %s >", shapes[pattern]);
    text(-1, 195, DIM, 1, "%s",
         pattern==ARCH ? "5 WIDE   4 HIGH   13 BLOCKS" :
         pattern==BRIDGE ? "3X5 WITH RAILS   25 BLOCKS" :
         pattern>=GARDEN ? "AIM AT NEAR EDGE OF LEVEL 3X3" :
         pattern==CLOCKWORK ? "1 PLANK   L2 FORECAST" :
         pattern==CHIMES ? "1 PLANK   L2 PLAY OR STOP" :
         pattern==KILN ? "1 BRICK   FEED FRUIT AND PLANK" :
         pattern==ENTRY ? "2 PLANKS   L2 OPEN OR CLOSE" :
         pattern==LIBRARY ? "1 PLANK   L2 READ" :
         pattern==GABLE ? "5X5 ROOF   25 BLOCKS" :
         pattern==STAIRS ? "3 STEPS   6 BLOCKS" :
         client || listenfd >= 0 ? "ONLINE - TIME CONTINUES" : modes[s.mode]);
  }
  if (page == BAG || page == BOOK || page == VAULT) {
    bool kilnReady=page==BOOK && (s.mode==2 || nearby(p,OVEN));
    int start = max(0, min(entries() - 9, cur - 4));
    for (int i = start; i < min(start + 9, entries()); i++) {
      int y = 47 + 14 * (i - start), t = i + 1;
      if (i == cur)
        box(46, y - 3, 228, 13, 0x27485e);
      if (page == BOOK) {
        Recipe r = recipes[i];
        t = r.out;
        snprintf(a, sizeof a, "%d %s%s", r.na, names[r.a], r.nb ? " +" : "");
        if (r.nb)
          snprintf(a + strlen(a), sizeof a - strlen(a), " %d %s", r.nb,
                   names[r.b]);
        if (i>=KILN_GLASS) text(113,y,kilnReady ? GOLD : DIM,1,"OVEN");
        text(148, y, s.mode == 2 || ((i<KILN_GLASS || kilnReady) &&
             p->inv[r.a] >= r.na && p->inv[r.b] >= r.nb) ? TEAL : PINK,
             1, "%s", a);
      } else {
        text(166, y, DIM, 1, "X%d", p->inv[t]);
        if (page==BAG && t==BEAN) text(207,y,TEAL,1,"FISH %d",s.anglers[me].fish);
        if (page == VAULT)
          text(207, y, TEAL, 1, "V %d", s.vault[t]);
      }
      icon(51, y, t, 1);
      text(65, y, i == cur ? GOLD : WHITE, 1, "%s", names[t]);
    }
    if (page == BOOK) {
      Recipe r = recipes[cur];
      if (cur>=KILN_GLASS && !kilnReady)
        text(-1,180,PINK,1,"STAND NEAR AN IDLE OVEN");
      else text(-1, 180, TEAL, 1, "A +%d  OWN %d   MISSING %d / %d", r.num,
           p->inv[r.out], s.mode == 2 ? 0 : max(0, r.na - p->inv[r.a]),
           s.mode == 2 ? 0 : max(0, r.nb - p->inv[r.b]));
    } else
      text(-1, 180, TEAL, 1, "%s",
         page == BAG ? "A PIN TO BELT / GEAR AUTO"
                     : "A STORE OR TAKE     Y TAKE");
    if (page == BAG && !p->ttl)
      text(-1, 195, GOLD, 1, "BELT %d   %s",p->slot+1,names[p->belt[p->slot]]);
    else if (p->ttl)
      text(-1, 195, GOLD, 1, "%s", p->note);
  }
  if (page == CONNECT) {
    for (int i = 0; i < 5; i++) {
      snprintf(a, sizeof a, "< %d >", i ? addr[i - 1] : guest);
      row(i, 48 + i * 19, i ? "IPV4 BYTE" : "GUEST SLOT", a);
    }
    row(5, 146, "JOIN ADDRESS", "TCP 36470");
    row(6, 165, "USB VIA MAC", "LOCAL LINK");
    text(-1, 188, DIM, 1, "EACH GUEST NEEDS A UNIQUE SLOT");
  }
  if (page == WAITING)
    text(-1, 92, TEAL, 1, "WAITING FOR WORLD...");
  if (page == OPTIONS) {
    for (int i = 0; i < 8; i++) {
      snprintf(a, sizeof a, "%d",
               (int[]){hd, farclip, sense, sound, showfps, third, music, 0}[i]);
      row(i, 46 + i * 20,
          ((const char *[]){"DETAIL", "VIEW BLOCKS", "LOOK SPEED", "SFX",
                            "SHOW FPS", "CAMERA", "MUSIC", "RETURN"})[i],
          i == 0   ? (hd ? "320X240" : "160X120")
          : i == 5 ? (third ? "THIRD PERSON" : "FIRST PERSON")
          : i == 7 ? ""
                   : a);
    }
  }
  if (page == CONFIRM || page == FAILSAVE) {
    row(0, 86, "BACK TO MENU", "");
    row(1, 115, page == CONFIRM ? "DISCARD CHANGES" : "ABANDON SAVE", "");
  }
  text(-1, 210, notice[0] ? PINK : DIM, 1, "%s",
       notice[0]      ? notice
       : page == PLANS ? "A SELECT    ARROWS MOVE    B BACK"
       : page == COPY_SLOT ? "LEFT RIGHT SLOT   A COPY   B CANCEL"
       : page == CREATE && occupied > 0 ? "X COPY WORLD    A SELECT    B BACK"
       : page == BOOK ? "Y MAKE UP TO 5 BATCHES   B BACK"
       : page == BAG ? "L1 R1 BELT   Y NEXT STOCKED ITEM"
       : page == VAULT ? "PACK / VAULT    LEFT RIGHT TABS"
       : page == PAUSED ? (third ? "L1 PLANS   X FIRST PERSON   B RESUME" : "L1 PLANS   X THIRD PERSON   B RESUME")
       : page == OPTIONS && cur == 3 ? "LEFT RIGHT VOLUME   X TEST"
       : page == HELP ? "LEFT RIGHT PAGE   B CLOSE"
                      : "LEFT RIGHT CHANGE    B BACK");
}
