#pragma once
#include "world.h"
typedef struct {
  int out, num, a, na, b, nb;
} Recipe;
enum { MAKE_BOARD=0, MAKE_DRILL=4, MAKE_CORE=15, KILN_GLASS=16, KILN_BRICK, KILN_MOSAIC, MAKE_MEADOW };
static const Recipe recipes[] = {
    {BOARD, 5, LOG, 1, 0, 0},        {BLOCK, 4, ROCK, 3, 0, 0},
    {STEPS, 6, BOARD, 2, 0, 0},      {LAMP, 5, COPPER, 1, LOG, 1},
    {PICK, 1, COPPER, 3, BOARD, 4},  {GLASS, 6, SAND, 3, ROCK, 1},
    {BRICK, 5, DIRT, 4, ROCK, 1},    {TILES, 6, BLOCK, 2, GLASS, 1},
    {CHEST, 1, BOARD, 6, COPPER, 1}, {BED, 1, BOARD, 4, WOOL, 2},
    {BOOTS, 1, WOOL, 2, COPPER, 2},  {COAT, 1, WOOL, 4, BOARD, 2},
    {BEAN, 4, BUSH, 1, 0, 0},        {FOOD, 3, FRUIT, 2, BUSH, 1},
    {JADE, 6, STAR, 1, BLOCK, 1},    {CORE, 1, STAR, 3, COPPER, 3},
    [KILN_GLASS]={GLASS, 9, SAND, 3, BOARD, 1},
    [KILN_BRICK]={BRICK, 8, DIRT, 4, BOARD, 1},
    [KILN_MOSAIC]={TILES, 10, BLOCK, 4, GLASS, 2},
    [MAKE_MEADOW]={GRASS, 4, DIRT, 4, BEAN, 1}};
static bool needs_oven(int i) { return i>=KILN_GLASS && i<=KILN_MOSAIC; }
enum { FRIENDS=3 };
static bool recipe_known(int id) {
  return id!=KILN_MOSAIC || s.mode==2 || max(s.trust[0],s.trust[1])>=FRIENDS;
}
enum {
  JUMP = 1,
  DIG = 2,
  USE = 4,
  DOWN = 8,
  ACT = 16,
  FLY = 32,
  SPRINT = 64,
  PING = 128,
  WINDSTEP = 1 << 19,
  SKATE_KEYS = 15 << 20,
  PERSONAL_PLAN = 1 << 24, FLIP_PLAN = 1 << 25,
  QUOTED_USE = 1 << 28, BRACE_TAP = 1 << 29,
  TAP_SHIFT = 26, // 8..13 are the building shape
  TAP_MASK = (JUMP | DIG) << TAP_SHIFT,
  // A held attack must not turn into an instruction to excavate the
  // wall behind the victim if the host has already moved that victim.
  WISP_ONLY = 1 << 15, GRAZER_ONLY = 1 << 16,
  CONTACT_MASK = WISP_ONLY | GRAZER_ONLY
};
enum { EQUIP = 1, CRAFT, STORE, TAKE, RECALL, CRAFT_FIVE, STORE_ONE, TAKE_ONE, MARK, WAYFARE, FIT, RESPAWN, BARTER, DRESS, CLEAR_FALL, FERRY, REGATTA, TUNE, WAY_TRIP, CHALLENGE, EQUIP_RELIC, SKY_TRIP, TEND_TANK, CARE, BOARD_CART, DRIVE_CART, SHARE_MEAL, WEAR_BELT, WRITE_SONG, HOST_VISIT, PREPARE_KIT, TURTLE_CALL, MOON_PLAY, WARDEN_GIFT };
// A design can fit inside eight blocks on each axis. Each entry holds
// three local three-bit coordinates and a seven-bit material number.
// Keep all four players' largest builds in a single tick on the wire.
enum { PLAN_CELLS=60, TICK_EDITS=N*(PLAN_CELLS+2), DESIGN_SIDE=8 };
typedef struct {
  U n,width,height,length;
  uint16_t blocks[PLAN_CELLS];
} Design;
_Static_assert(sizeof(Design)==124 && (int)MATERIALS<128,"design record");
typedef struct {
  float dx, dz, yaw, pit;
  int bits, slot, op, item;
  // A bound action keeps its quoted target. Personal plans add a complete
  // design. The host checks the target again for either kind of request.
  D surface;
  // These requests are mutually exclusive. Ordinary movement stays
  // at 32 bytes and a full personal plan still takes 160 bytes.
  union { Design design; U layout[8]; Song song; struct { D revision,desk; } meeting; };
} Cmd;
static Cmd in[N];
static bool dirty;
static bool milestone;
static bool training;
enum { RING_Y=18 };
#include "watchstate.h"
static const int goals[] = {12, 3, 1, 3, 1, 1};
static const char *quests[] = {"PLACE 12 BLOCKS", "HARVEST 3 SUNFRUIT CROPS",
                               "MAKE A DRILL",    "FIND 3 SKY SEALS",
                               "PLACE A VAULT",   "RESTORE THE BEACON"};
static int badges(void) {
  int n = 0;
  for (int i = 0; i < 6; i++)
    n += s.deeds[i] >= goals[i];
  return n;
}
static void deed(int i) {
  if (s.deeds[i] >= goals[i])
    return;
  if (++s.deeds[i] == goals[i]) {
    int n = badges();
    if (n == 3)
      allmsg("SKY SAIL - HOLD JUMP WHILE FALLING");
    if (n == 6)
      allmsg("ISLE KEEPERS - UP FOR FREE FLIGHT");
  }
}
// A tick can contain a two-cell door removal and a full plan per player.
// Environmental changes run after players and use the remaining space.
static int changes[TICK_EDITS], nc;

#ifndef HEADLESS
static void build_changed(int k);
static void edit_effect(int k, int old, int material);
static int editSpan;
#define effect_group(n) (editSpan=(n))
#else
#define edit_effect(k, old, material) ((void)0)
#define effect_group(n) ((void)0)
#endif
// A relay may change the visible state of a switch in a recorded
// structure. Keep the history entry only for that automatic transition.
// Turning a prism, mining and manual door changes are ordinary edits.
static int resting_material(int a) {
  if(receiver(a)) return SENSOR;
  if(open_door(a)) return a-2;
  return a==MUSIC_ON ? MUSIC_BOX : a;
}
static void course_edit(int k,int old,int block);
static bool edit_cell(int k,int m,bool automatic) {
  if (!valid_cell(k) || nc == LEN(changes))
    return false;
  if(automatic && resting_material(m)!=resting_material(world[k])) return false;
  if(moon_tile(m) || inside_hollow(&s,k)) return false;
  if(!hall_change(k,world[k],m)) return false;
  if(m!=world[k] && post_guard(k)) return false;
  if(light_part(m) && !light_part(world[k]) && lightGrid.count>=LIGHT_LIMIT) return false;
  if (m!=world[k] && s.railway.kind) {
    int x=k%W,y=k/(W*W),z=k/W%W;
    if(line_reservation(x,y,z)) return false;
    // An offline rider never reserves a building site. If the crew
    // dismantles this siding, the guest will return on foot instead.
    for(int id=1;id<N;id++) if (!s.p[id].active && riding(id) &&
       ((!rail(m) && k==tie_index(s.railway.cart[id].tie,W)) ||
        ((solid(m) || m==SEA) && in_cell(s.p[id].pos,cartBody,x,y,z)))) stow_cart(id);
  }
#ifndef HEADLESS
  if (!automatic && m!=world[k]) build_changed(k);
#endif
  if(!automatic && m!=world[k]) keep_cove(k,world[k],m);
  edit_effect(k, world[k], m);
  if(light_part(m)) s.lightworks|=HAS_LIGHTWORKS;
  if(raid_part(m)) s.raid.built=1;
  if (rail(m) && !s.railway.kind) s.railway.kind=CUSTOM_RAIL;
  if(!automatic) course_edit(k,world[k],m);
  world[k] = m;
  if(!automatic) room_edit(k);
  refresh_column(k);
  changes[nc++] = k;
  dirty = true;
  return true;
}
static bool change(int k,int m) { return edit_cell(k,m,false); }
static void apply_blocks(const int *cells,const U *blocks,int count) {
  effect_group(count);
  for(int j=0;j<count;j++) change(cells[j],blocks[j]);
  effect_group(0);
}
static const char clockPlaced[]="RUN CLOCK   L2 START   Y COURSE CARD";
static void give(Player *p, int a, int n) {
  if (a > 0 && a < ITEMS)
    p->inv[a] = min(999, p->inv[a] + n);
}
static bool placeable(int a) {
  return a > 0 && a <= TILES && a != SEA && a != ROOT && a != HEART &&
         a != RELIC && a != BEAM && a != SPROUT && a != FRUIT;
}
static int cost(Player *p, int m) {
  if (s.mode == 2)
    return 3;
  int c = m == EMBERSTONE || m == FUMAROLE ? 21 : m == ROCK || m == COPPER || m == STAR || m == CHAR || m == BLOCK ? 21
          : m == LOG                                                       ? 14
                                                                           : 7;
  if (p->inv[PICK]) c=max(3,c/3);
  if (boon(ECHO)) c=max(2,2*c/3);
  if (s.wild.trophy[p-s.p][BURROWER-1]>=5 && (m==ROCK || m==COPPER || m==STAR || m==CHAR)) c=max(2,4*c/5);
  if ((m==ROCK || m==COPPER || m==STAR || m==CHAR) && wings(&s)==3) c=max(2,(c+1)/2);
  return nourished(p-s.p,SUN_TOAST) ? max(2,3*c/4) : c;
}
static int nearby(Player *p, int a) {
  for (int x = -3; x <= 3; x++)
    for (int y = -2; y <= 2; y++)
      for (int z = -3; z <= 3; z++)
        if (at(fl(p->pos.x) + x, fl(p->pos.y) + y, fl(p->pos.z) + z) == a)
          return 1;
  return 0;
}
static bool can_pin(int a) {
  return placeable(a) || a==BEAN || a==FOOD || a==FRUIT;
}
static bool valid_layout(const U slots[8],int first) {
  if((unsigned)first>=8) return false;
  for(int i=0;i<8;i++) if(!can_pin(slots[i])) return false;
  return true;
}
// Only the shortcuts change. A slot can point at a material that has
// run out, just like a stack emptied by building. Never create stock.
static bool wear_belt(Player *p,const U slots[8],int first) {
  int id=p-s.p;
  if(!valid_layout(slots,first)) return false;
  if(s.anglers[id].timer) { msg(p,"FINISH FISHING FIRST");return false; }
  if(down(id) || s.loss || training || riding(id) || aloft(id)) return false;
  int stocked=0;
  for(int i=0;i<8;i++) stocked+=p->inv[slots[i]]>0;
  memcpy(p->belt,slots,sizeof p->belt);
  p->slot=first;
  p->mine=0;
  char line[44];
  snprintf(line,sizeof line,"BELT READY   %d/8 IN STOCK",stocked);
  msg(p,line);
  dirty=true;
  return true;
}
static int craft_batches(Player *p,int i,bool kiln) {
  if (!recipe_known(i) || (needs_oven(i) && !kiln)) return 0;
  Recipe r=recipes[i];
  int n=min(5,(999-p->inv[r.out])/r.num);
  if (s.mode!=2) {
    n=min(n,p->inv[r.a]/r.na);
    if (r.nb) n=min(n,p->inv[r.b]/r.nb);
  }
  return n;
}
static void damage(Player *p,int n,int cause);
static bool settle_mob(Mob *m,int x,int z);
#include "landplay.h"
#include "voyage.h"
#include "skiff.h"
#include "tram.h"
#include "placement.h"
#include "design.h"
#include "kit.h"
#include "lightworks.h"
#include "bells.h"
#include "gear.h"
#include "hunt.h"
#include "underplay.h"
static void barter(Player *p,int code);
static void way_trip(Player *p,int dest);
static int victim(Player *p,float range);
static bool raid_use(Player *p,int k);
static bool raid_spoils(Player *p,Mob *m);
static void dismantle_trap(Player *p,int k);
#include "windship.h"
static void turtle_call(Player *p,int request);
static void tend_tank(Player *p,int request);
static void care_for(Player *p,int request);
static void share_meal(Player *p,int dish);
static void command(Player *p, int op, int a) {
  if (riding(p-s.p) && op!=RECALL) { if(op) msg(p,"B STEP OFF FIRST"); return; }
  if (op==SKY_TRIP) { sail_sky(p,a); return; }
  if (aloft(p-s.p)) {
    if(op==RECALL) sail_sky(p,0);
    return;
  }
  if (op==SHARE_MEAL) { share_meal(p,a); return; }
  if (op==TURTLE_CALL) { turtle_call(p,a); return; }
  if (op==CARE) { care_for(p,a); return; }
  if (op==TEND_TANK) { tend_tank(p,a); return; }
  if (op==CHALLENGE) { hunt_command(p,a); return; }
  if (op==EQUIP_RELIC) { toggle_relic(p,a); return; }
  if (op==WAY_TRIP) { way_trip(p,a); return; }
  if (op==TUNE) { tune_charm(p,a); return; }
  if (op==REGATTA) { start_channel(p); return; }
  if (op==FERRY) { ferry(p,a); return; }
  if (op==DRESS) {
    if (!outfit_ready(a)) { msg(p,a==SHELLBACK ? "BRING A TURTLE FAMILY HOME" : a==SKYRUNNER ? "EARN THREE BELL RUN RIBBONS" : a==INNKEEPER ? "FINISH THREE WISHES FOR EACH GUEST" : a==DAYBREAK ? "CATCH SIX WISPS WITH A SUNBRACE" : a==LAMPLIGHTER ? "OPEN ALL THREE LIGHT CACHES" : a==PASTRY_CHEF ? "SERVE ALL FOUR OVEN DISHES" : a==CONDUCTOR ? "FINISH A LANTERN LINE MAIL RUN" : a==MARINER ? "LOG FOUR KINDS IN THE TIDE LOG" : "TAKE THE MATCHING SEAL"); return; }
    s.outfit[p-s.p]=a;
    msg(p,"OUTFIT EQUIPPED");
    milestone=true;
    return;
  }
  if (op==BARTER) { barter(p,a); return; }
  if (op==FIT) { make_gear(p,a); return; }
  if (op==WARDEN_GIFT) { warden_gift(p); return; }
  if (op==CLEAR_FALL) {
    s.lastFall[p-s.p]=(FallSite){0};
    msg(p,"FALL MARKER CLEARED");
    milestone=true;
    return;
  }
  if (op==MARK && a>=0 && a<=W*W) {
    set_pin(&s,p-s.p,a);
    msg(p,a ? "WAYPOINT SAVED" : "WAYPOINT CLEARED");
    milestone=true;
    return;
  }
  if (op==WAYFARE) { wayfare(p,a); return; }
  if (op == RECALL) {
    disembark(p-s.p);
    int hx=p->homeX, hy=p->homeY, hz=p->homeZ;
    p->homeX = 64;
    p->homeY = 18;
    p->homeZ = 66;
    int f = p->food, h = p->hp;
    spawn(p);
    p->homeX=hx; p->homeY=hy; p->homeZ=hz;
    s.anglers[p-s.p].airUsed=0;
    cut_line(p-s.p);
    p->hp = h;
    p->food = max(1, f - 2);
    msg(p, "RETURNED TO CAMP");
    return;
  }
  if ((op == CRAFT || op == CRAFT_FIVE) && (unsigned)a < LEN(recipes)) {
    if (!recipe_known(a)) {
      msg(p,"REACH TRUST 3 IN EITHER VILLAGE");
      return;
    }
    if (needs_oven(a) && s.mode!=2 && !nearby(p,OVEN)) {
      msg(p,"NEED AN IDLE OVEN NEARBY");
      return;
    }
    Recipe r = recipes[a];
    if (op == CRAFT_FIVE) {
      int batches = craft_batches(p,a,true);
      if (batches) {
        r.na *= batches;
        r.nb *= batches;
        r.num *= batches;
      }
    }
    if (s.mode != 2 && (p->inv[r.a] < r.na || p->inv[r.b] < r.nb)) {
      msg(p, "NEED MATERIALS");
      return;
    }
    if (p->inv[r.out] + r.num > 999) {
      msg(p, "STACK FULL");
      return;
    }
    if (s.mode != 2) {
      p->inv[r.a] -= r.na;
      p->inv[r.b] -= r.nb;
    }
    give(p, r.out, r.num);
    char made[44];
    snprintf(made, sizeof made, "MADE %d %s", r.num, names[r.out]);
    msg(p, made);
    if (r.out == PICK)
      deed(2);
    p->score += 5 * (r.num / recipes[a].num);
    return;
  }
  if (a <= 0 || a >= ITEMS)
    return;
  if (op == EQUIP && (p->inv[a] || (a==BEAN && (s.anglers[p-s.p].fish || lure()))) &&
      can_pin(a)) {
    p->belt[p->slot] = a;
    msg(p, names[a]);
  }
  if (op == STORE || op == TAKE || op==STORE_ONE || op==TAKE_ONE) {
    bool store=op==STORE || op==STORE_ONE;
    if (s.mode == 2) {
      msg(p, "CREATIVE - UNLIMITED STOCK");
      return;
    }
    if (!nearby(p, CHEST)) {
      msg(p, "STAND BESIDE A VAULT");
      return;
    }
    int *from = store ? p->inv : s.vault,
        *to = store ? s.vault : p->inv;
    int amount = min(999 - to[a], from[a]);
    if (op==STORE_ONE || op==TAKE_ONE) amount=min(1,amount);
    from[a] -= amount;
    to[a] += amount;
    if (!amount) msg(p,from[a] ? "DESTINATION FULL" : "NOTHING TO MOVE");
    else {
      char note[44];
      snprintf(note,sizeof note,"%s %d %s",store ? "STORED" : "TOOK",amount,names[a]);
      msg(p,note);
    }
  }
}

// Leave doors and ladders targetable. A creature behind a closed door
// or glass is protected, one in an open doorway is within reach.
static int in_sight(Player *p,Hit h,float range) {
  if (h.k>=0 && h.t<range && !solid(world[h.k]))
    h=trace(eyes(p),dir(p),range,BODY_RAY);
  return victim(p,fminf(range,h.t));
}
static int aimed_mob(Player *p,Hit h) {
  return in_sight(p,h,4);
}
// A wisp between attack reach (4) and mining reach (6) must not make
// a swing dig out the player's own wall behind it.
static bool distant_wisp(Player *p,Hit h) {
  if (!spirits_about() ||
      (h.k>=0 && h.t<=4 && solid(world[h.k]))) return false;
  int j=in_sight(p,h,6);
  return j>=0 && s.crit[j].kind==2;
}
#include "gates.h"
#ifndef HEADLESS
#include "buildlog.h"
#endif
// The host calculates the complete bill and the site against this
// tick's terrain. No partial edits, even if two players build at once.
static bool design_obscured(Player *p,Hit h) {
  return h.k>=0 && (in_sight(p,h,6)>=0 || clip_friends(p-s.p,eyes(p),dir(p),h.t)<h.t);
}
static void place_design(Player *p,Hit h,const Cmd *c) {
  if (training || aloft(p-s.p) || s.far.sailing[p-s.p] || s.anglers[p-s.p].timer) {
    msg(p,"FINISH THE CURRENT ACTIVITY FIRST"); return;
  }
  if (design_surface(h)!=c->surface) { msg(p,"TARGET CHANGED   AIM AGAIN"); return; }
  if (design_obscured(p,h)) {
    msg(p,"SOMEONE IS IN THE WAY"); return;
  }
  int facing=((c->bits&TURN_MASK)>>TURN_SHIFT) | (c->bits&FLIP_PLAN ? 4 : 0);
  Blueprint b;
  Plan plan=design_site(p,h,&c->design,facing,&b);
  if (plan.error) {
    char line[44];
    plan_problem(&plan,line,sizeof line);
    msg(p,line);
    return;
  }
  if (nc+plan.n>LEN(changes)) { msg(p,"BUSY   TRY AGAIN"); return; }
#ifndef HEADLESS
  Stamp record;
  bool remember=builder.on && p==s.p;
  if (remember) {
    record=before_build(p,h,&plan,facing);
    record.design=c->design;
    if (s.mode!=2) memcpy(record.cost,b.cost,sizeof b.cost);
  }
#endif
  apply_blocks(plan.cells,plan.blocks,plan.n);
  for(int j=0;j<plan.n;j++) {
    deed(0);
    if (plan.blocks[j]==CHEST) deed(4);
  }
  if(s.mode!=2) for (int i=1;i<ITEMS;i++) p->inv[i]-=b.cost[i];
#ifndef HEADLESS
  if (remember) placed_build(record);
#endif
  char line[44];
  snprintf(line,sizeof line,"BUILT   %d BLOCK%s",plan.n,plan.n==1 ? "" : "S");
  msg(p,line);
  milestone=true;
}
#include "harvest.h"
#include "fishing.h"
#include "moonplay.h"
#include "quickuse.h"
#include "cook.h"
#include "tunebox.h"
#include "lodge.h"
#include "runplay.h"
#include "foraging.h"
#include "companions.h"
#include "nursery.h"
#include "lettering.h"
static void open_parcel(Player *p,int k) {
  for(int i=0;i<4;i++) if ((int)s.parcel[i]==k && world[k]==PARCEL) {
    Parcel gift=supplies[i];
    if (s.mode!=2 && (p->inv[gift.item]>999-gift.amount ||
        p->inv[gift.extra]>999-gift.quantity)) {
      msg(p,"MAKE ROOM FOR BOTH ITEMS");
      return;
    }
    if (!change(k,LAMP)) return;
    if (s.mode!=2) {
      give(p,gift.item,gift.amount);
      give(p,gift.extra,gift.quantity);
    }
    p->score+=50;
    milestone=true;
    int n=parcel_count();
    char note[44];
    snprintf(note,sizeof note,"PARCEL %d/4  +%d %s  +%d %s",n,gift.amount,names[gift.item],
             gift.quantity,names[gift.extra]);
    if (n==4) allmsg("CINDER JOINED - HALF SURFACE HUNGER");
    else msg(p,note);
    return;
  }
}
static void apply_use(Player *p, Hit h, int pattern,int turns,bool keepClock) {
  h=build_hit(p,h,pattern);
  int k = h.k, a = p->belt[p->slot], m = k < 0 ? 0 : world[k];
  int target=aimed_mob(p,h);
  if (s.anglers[p-s.p].timer) { fish_action(p,h); return; }
  if (guest_in_view(p,h)>=0) { msg(p,"Y TALK   LODGE GUEST"); return; }
  if (guide_aim(p)>=0) { msg(p,"Y TALK   CLOUD HARBOR"); return; }
  if (warden_aim(p)) { msg(p,"Y TALK   LIGHT THE THREE BEACONS"); return; }
  if(target<0 && clip_shells(eyes(p),dir(p),h.t)<h.t) {
    msg(p,"TURTLE   AIM BESIDE IT OR PRESS Y");return;
  }
  if (target<0 && fish_action(p,h)) return;
  if (fern(target)) { feed_fern(p,a); return; }
  if (target<0 && bramble(m)) { pick_berries(p,k); return; }
  if (target>=0 && s.crit[target].kind==MOTH) {
    Mob *m=s.crit+target;
    if (bonded(m)) msg(p,glow_rank()==2 ? "BOTH LIT - PIP WANTS SUNSTONE" : "FIND THE OTHER ROOST");
    else if (a!=BUSH || (!p->inv[BUSH] && s.mode!=2)) msg(p,"EQUIP BERRIES AND USE L2");
    else {
      if (s.mode!=2) p->inv[BUSH]--;
      m->hp=4;
      p->score+=50;
      allmsg(glow_rank()==2 ? "TWO MOTHS - CAVE HUNGER HALVED" : "MOTH LIGHT - THE CREW GLOWS BELOW Y13");
    }
    return;
  }
  if (target>=0 && s.crit[target].kind>=TRADER) {
    exchange(p,&s.crit[target],a);
    return;
  }
  if (target>=0) {
    Mob *grazer=s.crit+target;
    if (guardian_id(target)) msg(p,"R2 TO STRIKE   DODGE THE WARNING");
    else if (grazer->kind==2) msg(p,"R2 ATTACK OR PLACE A LANTERN");
    else if (companion(target) && s.herd[target].order==POINTING)
      care_for(p,care_request(target,OPEN_CACHE,0));
    else if (a!=BUSH) msg(p,"OFFER BERRIES FOR FLEECE");
    else if (grazer_id(target)) grazer_trade(p,target);
    else if (grazer->wait) msg(p,"GRAZER IS RESTING");
    else if (!p->inv[BUSH] || p->inv[WOOL]==999) msg(p,"NEED BERRIES AND FLEECE SPACE");
    else {
      if (s.mode!=2) p->inv[BUSH]--;
      give(p,WOOL,1);
      grazer->wait=900;
      msg(p,"GRAZER GIFT - FLEECE");
    }
    return;
  }
  if(moon_tile(m)) {
    int id=moon_focus(p,h);
    if(id>=0) moon_turn(p,moon_order(id,1+moon_heading(p,id)));
    else msg(p,"STEP INSIDE A ROOM   Y FOR MAP");
    return;
  }
  if(m==RUN_CLOCK) {
    if(design_obscured(p,h)) { msg(p,"CLOCK BLOCKED   MOVE CLOSER");return; }
    if(!keepClock) { clock_press(p,k);return; }
    if(!placeable(a) || a==BUSH) { msg(p,"EQUIP A BLOCK TO BUILD");return; }
  }
  if (landmark(m) && m!=QUAY) { use_landmark(p,k); return; }
  if (rune(m)) { ring_bell(p,k); return; }
  if (raid_part(m) && raid_use(p,k)) return;
  if (under_use(p,k)) return;
  if (m==WICK || m==WICK_LIT) { int i=wick_at(k); if(i>=0) light_wick(p,i); return; }
  if (m==PARCEL) { open_parcel(p,k); return; }
  int vault=vault_at(k);
  if(vault>=0 && (door(m) || m==LIGHT_CACHE || m==EMPTY_CACHE)) { use_vault(p,k,vault);return; }
  if (light_part(m)) { use_light(p,k);return; }
  bool mount=a==BOARD && mounts_sensor(h,pattern);
  if(!mount && (door(m) || m==MUSIC_BOX || m==MUSIC_ON) && light_control(k)) {
    msg(p,"POWERED   TURN THE LIGHT AWAY");
    return;
  }
  if (oven(m)) { bake(p,k); return; }
  if (!mount && door(m)) {
    int base=k-((m-DOOR)&1)*W*W;
    if (base<0 || base+W*W>=SZ || world[base]!=(open_door(m)?OPEN_DOOR:DOOR) ||
        world[base+W*W]!=world[base]+1 || nc+2>LEN(changes)) return;
    if (open_door(m)) {
      for (int i=0;i<2;i++) {
        const char *reason=occupied_by(base%W,base/(W*W)+i,base/W%W);
        if (reason) { msg(p,reason); return; }
      }
    }
    int next=open_door(m) ? DOOR : OPEN_DOOR;
    change(base,next);
    change(base+W*W,next+1);
    return;
  }
  if (!mount && (m==MUSIC_BOX || m==MUSIC_ON)) {
    if (nc==LEN(changes)) return;
    change(k,m==MUSIC_ON ? MUSIC_BOX : MUSIC_ON);
    bool festival=stage_facing(k%W,k/(W*W),k/W%W)>=0;
    msg(p,m==MUSIC_ON ? "MUSIC BOX CLOSED" : festival ? "MOON STAGE   STAY WITHIN 3 BLOCKS" :
          "MUSIC BOX - STAY WITHIN 3 BLOCKS");
    return;
  }
  if (m==CLOCK_BLOCK) {
    char report[44];
    D now=solar_tick()%DAY, start=rain_start(), minutes=(now*1440/DAY+360)%1440;
    snprintf(report,sizeof report,"%02u:%02u  %s  %s",minutes/60,minutes%60,
             (s.far.rules&FAIR_SKIES) ? "FAIR" : now<start ? "RAIN AHEAD" : showers() ? "RAIN NOW" : "CLEAR",
             market_hours() ? "MARKET OPEN" : now<2100 ? "MARKET AT 10:40" : "MARKET CLOSED");
    msg(p,report);
    return;
  }
  if (m==SHELF) {
    static const char *tips[]={"3 SAND + 1 STONE MAKES 6 GLASS",
      "GABLE - AIM AT CENTER OF NEAR EAVE","GRAZERS TRADE FLEECE FOR BERRIES",
      "4 PLANKS + 2 FLEECE MAKES A COT"};
    msg(p,tips[(s.tick/75)%LEN(tips)]);
    return;
  }
  if (m == BED) {
    V spot=v(k%W+.5f,k/(W*W)+1.05f,k/W%W+.5f);
    if (blocked(spot) || get(spot)==SEA || get(add(spot,v(0,1,0)))==SEA) {
      msg(p,"CLEAR TWO DRY BLOCKS ABOVE THE COT");
      return;
    }
    p->homeX = k % W;
    p->homeY = k / (W * W) + 1;
    p->homeZ = k / W % W;
    milestone=true;
    msg(p, "NEW RESPAWN POINT");
    return;
  }
  if (m == HEART) {
    if (s.seals < 3) {
      msg(p, "FIND 3 SEALS AT GOLD SHRINES");
      return;
    }
    if (!p->inv[CORE]) {
      msg(p, "CRAFT A STAR CORE");
      return;
    }
    if (!change(k, BEAM)) { msg(p,"BUSY - USE AGAIN"); return; }
    if (s.mode != 2)
      p->inv[CORE]--;
    s.won = 1;
    milestone=true;
    s.victoryTicks = 120;
    p->score += 500;
    allmsg("THE ISLES ARE SAFE FROM NIGHT WISPS");
    deed(5);
    return;
  }
  if (m == RELIC) {
    int i=court_at(k%W,k/W%W);
    if (locked_court(i)) { msg(p,trials[i]); return; }
    if (!change(k, LAMP)) { msg(p,"BUSY - USE AGAIN"); return; }
    s.seals++;
    milestone=true;
    p->score += 100;
    deed(3);
    char reward[44];
    snprintf(reward,sizeof reward,"SEAL %d/4   %s",s.seals,i<0 ? "RECOVERED" : boons[i]);
    allmsg(reward);
    return;
  }
  if (m == FRUIT) {
    if (nc==LEN(changes)) return;
    bool pollinated=bee_garden(k);
    bool bonus=nourished(p-s.p,BERRY_BUN);
    int yield=3+boon(WEIR)+pollinated+2*bonus;
    bool sow=self_sown(k);
    if (s.mode != 2 && (p->inv[FRUIT] > 999-yield || (!sow && p->inv[BEAN] == 999))) {
      msg(p,sow ? "MAKE ROOM FOR FRUIT" : "MAKE ROOM FOR FRUIT AND SEED");
      return;
    }
    if (!change(k,sow ? SPROUT : AIR)) return;
    give(p,FRUIT,yield);
    if (!sow) give(p,BEAN,1);
    if (sow) {
      char line[44];
      snprintf(line,sizeof line,"MOSS MILL   +%d SUNFRUIT   REPLANTED",yield);
      msg(p,line);
    } else if (bonus) {
      char bonusNote[44];
      snprintf(bonusNote,sizeof bonusNote,"BERRY BUN   +%d SUNFRUIT   +1 SEED",yield);
      msg(p,bonusNote);
    } else msg(p,pollinated ? "BELLBEE HARVEST   +1 SUNFRUIT" : "SUNFRUIT HARVEST");
    deed(1);
    return;
  }
  if (!p->inv[a] && s.mode != 2) {
    msg(p, "EMPTY - OPEN PACK");
    return;
  }
  if (a == FOOD || a == FRUIT || a == BUSH) {
    if (p->hp==10 && p->food==10) { msg(p,"ALREADY FULL"); return; }
    p->food = min(10, p->food + (a == FOOD ? 8 : 3));
    p->hp = min(10, p->hp + (a == FOOD ? 4 : 1));
  } else {
    Plan plan = place_against(p,h,pattern,turns,keepClock);
    if (plan.error) {
      char note[44];
      plan_problem(&plan,note,sizeof note);
      msg(p,note);
      return;
    }
    if (!plan.n || nc + plan.n > LEN(changes))
      return;
#ifndef HEADLESS
    Stamp stamp;
    bool record=builder.on && p==s.p && !training;
    if (record) stamp=before_build(p,h,&plan,turns);
#endif
    apply_blocks(plan.cells,plan.blocks,plan.n);
    for (int i=0;i<plan.n;i++) deed(0);
    if (a == CHEST || plan.shape==INN || plan.shape==WORKSHED) deed(4);
    if (s.mode!=2 && plan.shape>=GARDEN) {
      Blueprint b=blueprint(plan.shape);
      for (int i=1;i<ITEMS;i++) p->inv[i]-=b.cost[i];
    } else if (s.mode!=2) p->inv[a]-=plan.n;
#ifndef HEADLESS
    if (record) placed_build(stamp);
#else
    bool record=false;
#endif
    if (rail_plan(plan.shape))
      msg(p,record ? "SELECT END BUILD   THEN Y ON TRACK" : "STAND ON TRACK   Y RIDE   B LEAVE");
    if(race_plan(plan.shape) && plan.shape!=DECK_TILE) msg(p,plan.shape==JUMP_TILE ? "SPRING MAT   A LEAP   HOLD B TO LAND" :
       plan.shape==CHIME_TILE ? "BELL TILE   PAIR WITH A RUN CLOCK" : clockPlaced);
    if (plan.shape==SUN_ARCH) msg(p,"L2 TURN THE PRISM ON THE LEFT");
    if (light_plan(plan.shape)) msg(p,plan.shape==LIGHT_CATCH ?
      "AIM A LIGHT AT THE RECEIVER" : plan.shape==BEAM_LAMP ?
      "SUN LAMP   AIM WITH L2" : "TURN WITH L2   FOLLOW THE BEAM");
    if (plan.shape==GRAZER_DEN) msg(p,"STAND ON FLEECE   Y AT GRAZER   SET MAT");
    return;
  }
  if (s.mode != 2)
    p->inv[a]--;
}
static void build_or_use(Player *p, Hit h, int pattern,int turns) {
  apply_use(p,h,pattern,turns,false);
}
static void use_pattern(Player *p, Hit h, int pattern) {
  build_or_use(p,h,pattern,0);
}
static void use(Player *p, Hit h) {
  use_pattern(p,h,SINGLE);
}
static int victim(Player *p, float limitD) {
  V o = eyes(p), f = dir(p);
  limitD=clip_shells(o,f,limitD);
  limitD=clip_perch(o,f,clip_dock(o,f,limitD,NULL),NULL);
  int best = -1;
  for (int j = 0; j < M; j++) {
    Mob *m = s.crit + j;
    if (fabsf(m->pos.x-o.x)>limitD+1 || fabsf(m->pos.z-o.z)>limitD+1 || !visible_mob(m)) continue;
    float t=target_range(o,f,m,limitD);
    // At arm's length a level reticle skims over the small hovering
    // body. Allow a narrow vertical margin only on a visible wisp.
    if (t<0 && m->kind==2 && f.y<.15f && f.y>-.85f) {
      V d=add(add(m->pos,v(0,.7f,0)),mul(o,-1));
      float across=f.x*d.z-f.z*d.x,forward=d.x*f.x+d.z*f.z;
      if (forward>0 && forward<limitD && fabsf(across)<.42f &&
          fabsf(d.y)<1.23f && dot(d,d)<5 &&
          trace(o,d,1,BODY_RAY).k<0) t=forward;
    }
    if(t>=0) {
      best = j;
      limitD = t;
    }
  }
  return best;
}
// The strike effect and the authoritative mining rules agree about
// protected foundations, occupied stands and tool requirements.
static const char *dig_limit(Player *p,int k) {
  int a=world[k];
  if (inside_hollow(&s,k)) return "MOONWING HOLLOW   Y PUZZLE";
  if(in_halls(k%W,k/(W*W),k/W%W)) return "PRISM VAULTS   L2 TURN THE CRYSTALS";
  const char *under=under_dig(k);
  if(under) return under;
  if (training && a!=BOARD) return on_watch() ? "R2 BREAKS PLANKS   L2 BUILD COVER" : "RING FLOOR - L2 PLACE PLANKS";
  if (port_of(&s,k%W,k/(W*W),k/W%W)>=0) return "SKY PORT - PROTECTED";
  if (landmark(a)) return a==QUAY ? "FOUNDATION" : "L2 USE LANDMARK";
  if (rune(a)) return "L2 RING THE BELL";
  if (a==PARCEL) return "L2 OPEN LOST PARCEL";
  if (a==WOOL && bed_owner(paw_tile(k%W,k/(W*W)+1,k/W%W))>=0)
    return "Y AT GRAZER   FREE ITS MAT FIRST";
  if (tank_block(k)) return "Y AT GLASS   REMOVE THE FISH FIRST";
  if (post_guard(k)) return "Y AT POST   CLEAR THE SIGN FIRST";
  if (a==ROOT) return "BEDROCK";
  if (a==WATCHFIRE_LIT) return raiding() ? "DEFEND THE FIRE   L2 FEED IT" : "L2 PUT THE FIRE OUT FIRST";
  if (a==MAGMA) return "TOO HOT TO DIG   BUILD OVER IT";
  if (a==WICK || a==WICK_LIT) return "L2 LIGHT THE BEACON";
  if (new_land()) {
    V q=warden_spot(s.land.style);
    if (k%W==fl(q.x) && k/W%W==fl(q.z) && k/(W*W)==fl(q.y)-1) return "THE KEEPER IS STANDING HERE";
  }
  const char *reserved=line_reservation(k%W,k/(W*W),k/W%W);
  if (reserved) return reserved;
  if (rail(a)) for(int id=0;id<N;id++) {
    Cart *c=s.railway.cart+id;
    if(s.p[id].active && c->tie && (tie_index(c->tie,W)==k ||
       in_cell(add(s.p[id].pos,v(0,-.06f,0)),cartBody,k%W,k/(W*W),k/W%W))) return "CART ON TRACK";
  }
  if (a==HEART || a==BEAM || a==RELIC) return "USE THE SHRINE";
  if (a==STAR && !p->inv[PICK]) return "MAKE A DRILL FOR SUNSTONE";
  if (oven(a) && a!=OVEN) return "COLLECT THE PIES FIRST";
  for (int i=0;i<M;i++) {
    Mob *m=s.crit+i;
    // A resident crossing a seam needs both tiles. Removing the
    // trailing one before the feet are clear can strand the walker.
    if ((fern(i) || (m->kind>=TRADER && m->kind!=MOTH)) &&
        k/(W*W)==fl(m->pos.y)-1 &&
        in_cell(add(m->pos,v(0,-.1f,0)),body(m),k%W,k/(W*W),k/W%W))
      return fern(i) ? "FERN IS STANDING HERE" :
             m->kind==TRADER ? "PIP IS STANDING HERE" : "WAIT FOR THE RESIDENT TO PASS";
  }
  return NULL;
}
#include "charms.h"
#include "sunbrace.h"
// A fault pick opens a doorway-high gap with one stroke. It only takes
// matching stone, and never a block the first stroke could not take.
static void split_stone(Player *p,int k,int a,int drop) {
  if (a!=ROCK && a!=CHAR && a!=DIRT && a!=ASH) return;
  int y=k/(W*W),head=fl(eyes(p).y),feet=fl(p->pos.y+.02f);
  int next=y==head ? k-W*W : y==feet ? k+W*W : -1;
  if (next<W*W || next>=SZ || world[next]!=a || dig_limit(p,next) || !change(next,mined_space(next))) return;
  if (s.mode!=2) give(p,drop,1);
}
static void dig_action(Player *p, Hit h, int intent) {
  if (guest_in_view(p,h)>=0) { p->mine=0;msg(p,"Y TALK   LODGE GUEST");return; }
  if (guide_aim(p)>=0) { p->mine=0; msg(p,"Y TALK   CLOUD HARBOR"); return; }
  if (warden_aim(p)) { p->mine=0; msg(p,"Y TALK   LIGHT THE THREE BEACONS"); return; }
  if (delver_aim(p)) { p->mine=0; if (!p->cool) delver_strike(p,strike_period(p-s.p,true)); return; }
  int j=attack_target(p,h);
  if (challenging(p-s.p) && !(intent&DOWN)) intent|=WISP_ONLY;
  if ((intent&WISP_ONLY) && (j<0 || s.crit[j].kind!=2)) { p->mine=0; return; }
  if ((intent&GRAZER_ONLY) && (j<0 || s.crit[j].kind!=1)) { p->mine=0; return; }
  if (companion(j)) { p->mine=0; msg(p,"FRIEND   Y CARE"); return; }
  if (fern(j)) { p->mine=0; msg(p,fern_prompt()); return; }
  if (j>=0 && s.crit[j].kind>=TRADER) {
    p->mine=0;
    msg(p,s.crit[j].kind==MOTH ? "GLOWMOTH - USE L2" : "Y TALK   L2 QUICK TRADE");
    return;
  }
  if (j >= 0) {
    p->mine=0;
    if (!p->cool) spirit_strike(p,j);
    return;
  }
  // Keep the rest of a swing from accidentally mining the surface
  // revealed when the target drops or is knocked out of reach.
  if(clip_shells(eyes(p),dir(p),h.t)<h.t) {
    p->mine=0;msg(p,"TURTLE   AIM BESIDE IT OR PRESS Y");return;
  }
  if (p->cool || h.k < 0 || distant_wisp(p,h)) {
    p->mine = 0;
    return;
  }
  int a = world[h.k];
  const char *reason=dig_limit(p,h.k);
  if (reason) {
    p->mine=0;
    msg(p,reason);
    return;
  }
  if (h.k != p->aim) {
    // Brushing a neighbor keeps half the work, but never enough to take
    // a softer block by surprise.
    p->mine = min(p->mine/2,cost(p,a)/2);
    p->aim = h.k;
  }
  if (++p->mine < cost(p, a))
    return;
  p->mine = 0;
  if (door(a)) {
    int base=h.k-((a-DOOR)&1)*W*W;
    if (base<0 || base+W*W>=SZ || world[base]!=(open_door(a)?OPEN_DOOR:DOOR) ||
        world[base+W*W]!=world[base]+1 || nc+2>LEN(changes)) return;
    if (s.mode!=2 && p->inv[BOARD]>997) { msg(p,"NEED ROOM FOR 2 PLANKS"); return; }
    int top=mined_space(base+W*W);
    change(base,top==SEA ? SEA : mined_space(base));
    change(base+W*W,top);
    if (s.mode!=2) give(p,BOARD,2);
    p->score++;
    return;
  }
  if (nc==LEN(changes)) return;
  if(raid_part(a)) { dismantle_trap(p,h.k);return; }
  if(track_block(a)) { dismantle_track(p,h.k);return; }
  if(light_part(a)) { remove_light(p,h.k);return; }
  if (rail(a)) {
    int other=a==BELL_STOP ? LAMP : a==SUN_RAIL ? STAR : 0;
    if (s.mode!=2 && (p->inv[BOARD]>=999 || (other && p->inv[other]>=999))) {
      msg(p,"FREE PACK SPACE FOR TRACK PARTS");
      return;
    }
    if (!change(h.k,mined_space(h.k))) return;
    if(s.mode!=2) {
      give(p,BOARD,1);
      if(other) give(p,other,1);
      msg(p,other==STAR ? "+1 PLANK   +1 SUNSTONE" : other==LAMP ? "+1 PLANK   +1 LANTERN" : "+1 PLANK");
    }
    p->score++;
    return;
  }
  int drop = a==ASH ? SAND : a==FUMAROLE ? CHAR : a==EMBERSTONE ? LAMP : a==PEAT ? DIRT : a==REEDS ? BEAN : a==GLOWCAP ? BUSH : a==VEIN ? GLASS : bramble(a) ? BUSH : a==MOUND ? DIRT : a==OVEN ? BRICK : a==BLOOM ? BEAN : (a == SHELF || a>=CLOCK_BLOCK) ? BOARD : a == SPROUT ? BEAN : a == GRASS ? DIRT : a;
  int amount = a == BUSH ? 3 : a==EMBERSTONE || a==GLOWCAP ? 2 : 1;
  if (s.mode != 2 && p->inv[drop] > 999 - amount) {
    msg(p, "PACK FULL - FREE SPACE FIRST");
    return;
  }
  if(!change(h.k,mined_space(h.k))) return;
  p->score++;
  if (s.mode != 2) {
    give(p, drop, amount);
    char pickup[44];
    snprintf(pickup,sizeof pickup,"+%d %s   PACK %d",amount,names[drop],p->inv[drop]);
    msg(p,pickup);
    p->ttl=36;
    if (a == LEAF && rnd() % 3 == 0)
      give(p, BUSH, 1);
  }
  if (deep_gear(p-s.p,FAULT_PICK)) split_stone(p,h.k,a,drop);
}
static void mine(Player *p,Hit h) { dig_action(p,h,0); }
static void damage(Player *p, int n,int cause) {
  if (s.mode == 2 || s.mode == 1 || p->hurt || !p->hp || aloft(p-s.p)) return;
  if ((cause==WISP || cause==GUARDIAN_HIT) && repel(p)) return;
  Impact *hit=&s.impact[p-s.p];
  hit->cause=cause;
  hit->hurtTick=s.tick;
  hit->pain=min(p->hp,max(1,n-(p->inv[COAT]>0)));
  p->hurt=34;
  p->hp-=hit->pain;
  if (!p->hp && save_with_briar(p)) return;
  if (!p->hp) {
    p->deaths++;
    s.journey.charm[p-s.p].flight=0;
    s.brace[p-s.p].window=0;
    disembark(p-s.p);
    stow_cart(p-s.p);
    s.lastFall[p-s.p]=(FallSite){fl(p->pos.x),fl(p->pos.y),fl(p->pos.z),cause};
    hit->lost=min(30,p->score);
    p->score-=hit->lost;
    p->mine=0;
    p->vy=0;
    p->fly=0;
    cut_line(p-s.p);
    milestone=true;
  }
}
// Each axis moves less than a voxel in a tick. The first solid face
// crossed is therefore known. Snap to it, leaving the other axes free.
// Only use a bounded search when a moving body is even closer.
static void approach_contact(Player *p,V target,int axis,bool terrain) {
  float *value=axis==0 ? &target.x : axis==1 ? &target.y : &target.z;
  float old=axis==0 ? p->pos.x : axis==1 ? p->pos.y : p->pos.z;
  if (*value==old) return;
  if (terrain) {
    float low=axis==1 ? 0 : person.radius,high=axis==1 ? person.high : person.radius;
    float face=*value>old ? fl(*value+high)-high : fl(*value-low)+1+low;
    face=axis==1 ? limit(face,0,H-1.85f) : limit(face,.3f,W-.3f);
    // Keep the smaller edge margin of the physics body separate from
    // the camera's safety margin at the map boundary.
    if (axis!=1 && (*value<.3f || *value>W-.3f)) face=limit(*value,.3f,W-.3f);
    if (axis==1 && *value>H-1.85f) face=H-1.85f;
    if ((*value-old)*(face-old)<=0 || fabsf(face-old)>fabsf(*value-old)) return;
    *value=face;
    if (blocked(target)) return;
    if (!player_contact(p,target)) { p->pos=target; return; }
  }
  float safe=old,stop=*value;
  for(int n=0;n<11;n++) {
    *value=(safe+stop)*.5f;
    if (player_contact(p,target)) stop=*value;
    else safe=*value;
  }
  *value=safe;
  p->pos=target;
}
// B protects the center of the player's stance. It may be pressed
// after the center has already crossed the edge, while one foot still
// rests on the floor. Permit small steps back that gain solid footing.
static float footing(V q) {
  float l=q.x-person.radius,r=q.x+person.radius;
  float n=q.z-person.radius,f=q.z+person.radius;
  float covered=0;
  for(int z=fl(n);z<=last_cell(f);z++) for(int x=fl(l);x<=last_cell(r);x++) {
    if(!solid(at(x,fl(q.y-.13f),z))) continue;
    covered+=(fminf(r,x+1)-fmaxf(l,x))*(fminf(f,z+1)-fmaxf(n,z));
  }
  return covered;
}
static bool guarded_step(V from,V to) {
  int below=get(add(to,v(0,-.13f,0)));
  if(solid(below) || below==SEA || below==STEPS) return true;
  int now=get(add(from,v(0,-.13f,0)));
  if(solid(now) || now==SEA || now==STEPS) return false;
  return footing(to)>footing(from)+1.e-7f;
}
static void boot_quake(Player *p) {
  int hit=0;
  for (int j=0;j<M;j++) {
    Mob *m=s.crit+j;
    if (m->kind!=2 || guardian_id(j) || !visible_mob(m) || dist(m->pos,p->pos)>3.6f) continue;
    land_blow(p,j,2,7,atan2f(m->pos.x-p->pos.x,p->pos.z-m->pos.z));
    hit++;
  }
  if (hit) msg(p,"QUAKE BOOTS");
}
// A shoulder caught on a corner stops a walk that looks clear. When the
// way ahead is open a little to one side, ease over instead of stopping.
// The caller must be heading mostly into the corner. B still holds still.
enum { ROUND_TRIES=5 };
static bool round_corner(Player *p,int axis,float move) {
  for(int n=1;n<=ROUND_TRIES;n++) for(int side=-1;side<=1;side+=2) {
    V ahead=p->pos,over=p->pos;
    float shift=side*.06f*n,part=side*fminf(.06f,.6f*fabsf(move));
    if(axis) { ahead.x+=shift;ahead.z+=move;over.x+=part; }
    else { ahead.z+=shift;ahead.x+=move;over.z+=part; }
    if(blocked(ahead) || player_contact(p,ahead) || blocked(over) || player_contact(p,over) || !guarded_step(p->pos,over)) continue;
    p->pos=over;
    return true;
  }
  return false;
}
static void vertical_step(Player *p,Cmd c,bool water,bool jumping,JumpWindow *jump) {
  V q=p->pos;
  q.y+=p->vy;
  p->ground=0;
  bool terrain=blocked(q);
  if (!terrain && !player_contact(p,q))
    p->pos=q;
  else {
    float impact=-p->vy;
    approach_contact(p,q,1,terrain);
    p->vy=0;
    if(impact>0) {
      p->ground=1;
      // Resolve the real supporting face first. A floor below a cart,
      // traveler or stair cannot launch or cushion the player through it.
      int k=terrain ? under_boot(p->pos) : -1;
      int floor=k>=0 ? world[k] : AIR;
      if(!water && elastic_floor(p,k)) {
        if(impact>.165f && !(c.bits&DOWN)) {
          bool boost=jumping || jump->press;
          launch_from_pad(p,k,boost ? .429f : fminf(.49f,impact*.82f),boost ? MAT_LEAP : MAT_BOUNCE);
        } else if(impact>.11f) pad_note(p,k,MAT_CATCH);
      } else if(floor==WOOL && impact>.275f) pad_note(p,k,SOFT_STEP);
      else if(impact>.42f && !water && s.under.built && deep_gear(p-s.p,QUAKE_BOOTS)) boot_quake(p);
      else if(impact>.55f && !water && !p->inv[BOOTS] && !boon(FROST) && ports_won()<2)
        damage(p,2,FALL);
    }
  }
}
static void walk_or_swim(Player *p,Cmd c) {
  if (c.bits&FLY) {
    if (free_flight()) {
      p->fly=!p->fly;
      msg(p,p->fly ? "FLIGHT - A UP   B DOWN" : "FLIGHT OFF");
    } else msg(p,"COMPLETE SIX JOURNAL DEEDS TO FLY");
  }
  float speed =
      (p->inv[BOOTS] ? .166f : .131f) * ((c.bits & SPRINT) ? 1.5f : 1);
  bool careful=(c.bits&DOWN) && !(c.bits&JUMP) && !p->fly &&
               p->ground && get(p->pos)!=SEA && get(p->pos)!=STEPS;
  float magnitude=sqrtf(c.dx*c.dx+c.dz*c.dz);
  if (magnitude>1) speed/=magnitude;
  if (careful) speed*=.38f;
  speed*=land_pace(p,get(p->pos)==SEA);
  float f = cosf(p->yaw) * speed, r = sinf(p->yaw) * speed;
  float dx = f * c.dx + r * c.dz, dz = r * c.dx - f * c.dz;
  int water = get(p->pos) == SEA, stair = get(p->pos) == STEPS;
  bool fins=water && (s.fitted[p-s.p]&FINS) && !p->fly && !stair;
  if (fins) { dx*=1.4f; dz*=1.4f; }
  int seat=p-s.p;
  if (water && !p->fly && nourished(seat,REEF_POT)) { dx*=1.22f; dz*=1.22f; }
  if(water && wave_ready(seat)) {
    if((c.bits&WINDSTEP) && !s.reef.rest[seat]) {
      s.reef.glide[seat]=BURST_TICKS;
      s.reef.rest[seat]=wave_delay();
    }
    if(s.reef.glide[seat]) {
      // Follow the stick. A tap at rest sends the diver forward. Keep
      // even a full fins, stew and sprint stack inside a single step.
      float d=sqrtf(dx*dx+dz*dz),speed=fminf(.54f,d+.21f+.017f*s.reef.glide[seat]);
      dx=speed*(d>.025f ? dx/d : sinf(p->yaw));
      dz=speed*(d>.025f ? dz/d : -cosf(p->yaw));
    }
  } else s.reef.glide[seat]=0;
  if (s.cloud.won && !aloft(seat)) {
    if (p->ground || p->fly || water || stair) s.cloud.gust[seat]=0;
    else if ((c.bits&WINDSTEP) && !s.cloud.spent[seat]) {
      s.cloud.gust[seat]=9;
      s.cloud.spent[seat]=65;
      p->vy=fmaxf(.07f,p->vy);
    }
  }
  // Four 30 Hz ticks including the current one. A short tap just before
  // landing or after leaving a ledge still jumps. Consume the grace period
  // on takeoff so holding A cannot add a second jump in mid-air.
  JumpWindow *jump=s.jump+(p-s.p);
  bool jumping=(c.bits&JUMP)!=0;
  Relics *relic=s.hunt.relic+(p-s.p);
  if (p->ground || water || stair || p->fly) relic->leap=0;
  bool airTap=jumping && !jump->held && !relic->leap && relic_on(p-s.p,FROST);
  jump->press=jumping && !jump->held ? 4 : max(0,jump->press-1);
  jump->grace=p->ground ? 4 : max(0,jump->grace-1);
  jump->held=jumping;
  if (p->fly || stair || water) jump->grace=jump->press=0;
  if (p->fly || stair) {
    p->vy = ((!!(c.bits & JUMP)) - (!!(c.bits & DOWN))) * .16f;
    if (stair && c.dz > .25f && !(c.bits&DOWN))
      p->vy = .14f;
  } else if (water)
    p->vy = c.bits & JUMP ? (fins ? .22f : .16f) : c.bits & DOWN ? (fins ? -.20f : -.14f) : -.024f;
  else {
    if (jump->grace && (jumping || jump->press)) {
      int k=s.runs.built ? under_boot(p->pos) : -1;
      if(elastic_floor(p,k)) {
        // Holding both buttons is a catch. A buffered tap must not
        // launch the player again underneath a low ceiling.
        if(!(c.bits&DOWN)) launch_from_pad(p,k,.451f,MAT_LEAP);
      }
      else p->vy = p->inv[BOOTS] ? .318f : .265f;
      jump->press=jump->grace=0;
    } else if (airTap) {
      p->vy=.26f;
      relic->leap=1;
      relic->burst=15;
      jump->press=0;
    }
    p->vy = fmaxf(p->vy - .022f, -.63f);
    if (draught(p)) p->vy=fminf(.34f,p->vy+.075f);
    if (jumping && p->vy < -.075f && can_glide()) {
      p->vy = -.075f;
      dx *= 1.4f;
      dz *= 1.4f;
    }
  }
  if (s.cloud.gust[seat]) {
    // Stay within the normal one-face-per-axis collision budget.
    dx+=sinf(p->yaw)*.29f;
    dz-=cosf(p->yaw)*.29f;
    s.cloud.gust[seat]--;
  }
  // Resolve spring lift before lateral drift. On a fast first stride
  // the player's toe can already reach under the next tier while their
  // head crosses its lower face. Treat the lip as a wall until the feet
  // clear it. Ordinary jumps and landings keep their existing order.
  bool launch=!p->fly && !water && !stair && p->vy>0 && s.runs.pad[seat].kind>=MAT_BOUNCE;
  if(launch) vertical_step(p,c,water,jumping,jump);
  bool stepped=false;
  for (int i=0;i<2;i++) {
    if (!(i ? dz : dx)) continue;
    V a=p->pos;
    if (i) a.z+=dz;
    else a.x+=dx;
    if (careful && !guarded_step(p->pos,a)) continue;
    bool terrain=blocked(a);
    if (!terrain && !player_contact(p,a)) {
      p->pos=a;
      continue;
    }
    if (terrain && !stepped && (p->ground || water)) {
      V up=p->pos,to=a;
      up.y=to.y=fl(a.y+.12f)+1.001f;
      if (!blocked(to) && !blocked(up) && !player_contact(p,to) && !player_contact(p,up)) {
        p->pos=to;
        stepped=true;
        continue;
      }
    }
    if(terrain && !careful && !p->fly && !water && p->ground && fabsf(i ? dz : dx)>1.7f*fabsf(i ? dx : dz) && round_corner(p,i,i ? dz : dx)) continue;
    approach_contact(p,a,i ? 2 : 0,terrain);
  }
  if(!launch) vertical_step(p,c,water,jumping,jump);
}
static void survival(Player *p) {
  land_hazard(p);
  Angler *angler=s.anglers+(p-s.p);
  if (get(eyes(p))!=SEA || relic_on(p-s.p,PEARL) || shelter_air(p)) angler->airUsed=0;
  else if (s.mode==0 || s.mode==3) {
    int interval=(boon(PEARL) ? 2 : 1)*(nourished(p-s.p,REEF_POT) ? 2 : 1);
    if (angler->airUsed<AIR_TICKS) {
      if ((s.tick+1)%interval==0) angler->airUsed++;
    }
    else if (s.tick%60==0) damage(p,1,DROWN);
  }
  if (!p->hp) return;
  if (s.mode == 0 || s.mode == 3) {
    if (storm() && s.tick%300==0 && !p->inv[COAT] && !nourished(p-s.p,MOON_TART) &&
        outdoors(idx(fl(p->pos.x),fl(p->pos.y),fl(p->pos.z)))) {
      p->food=max(0,p->food-1);
      msg(p,"COLD - FIND COVER OR WEAR A CLOAK");
    }
    if (s.tick%1050==0 && (s.tick%2100==0 ||
        !(p->pos.y<13 ? glow_rank()==2 : parcel_count()==4)))
      p->food = max(0, p->food - 1);
    if (s.tick % 135 == 0) {
      if (p->food >= 7 && !p->hurt && angler->airUsed<AIR_TICKS)
        p->hp = min(10, p->hp + 1);
      if (!p->food)
        damage(p,1,HUNGER);
    }
    if (s.tick%135==67 && deep_gear(p-s.p,HEARTSTONE) && p->food>=4 && !p->hurt && angler->airUsed<AIR_TICKS)
      p->hp=min(10,p->hp+1);

  }
}
static void player(Player *p, Cmd c) {
  // Keep movement and swimming responsive during a call. A simultaneous
  // trigger or construction press must not cut into the reef behind it.
  if(c.op==TURTLE_CALL) c.bits&=~SHELL_HANDS;
  if (down(p-s.p)) {
    if (c.op==RESPAWN) {
      spawn(p);
      s.anglers[p-s.p].airUsed=0;
      milestone=true;
      msg(p,"PACK KEPT   SELECT MAP FOR LAST FALL");
    }
    return;
  }
  relic_tick(p);
  charm_tick(p);
  p->hurt = max(0, p->hurt - 1);
  p->ttl = max(0, p->ttl - 1);
  p->cool = max(0, p->cool - 1);
  p->yaw = remainderf(p->yaw + limit(c.yaw, -1, 1), 2 * PI);
  p->pitch = limit(p->pitch + c.pit, -1.54f, 1.54f);
  brace_tick(p,c.op==WEAR_BELT || c.op==WRITE_SONG || c.op==HOST_VISIT || c.op==PREPARE_KIT || c.op==MOON_PLAY ? 0 : c.bits);
  if(c.op==MOON_PLAY) {
    moon_turn(p,c);
    c=(Cmd){.slot=-1};
  } else if(c.op==PREPARE_KIT) {
    prepare_kit(p,c);
    c=(Cmd){.slot=-1};
  } else if(c.op==HOST_VISIT) {
    host_visit(p,c);
    c=(Cmd){.slot=-1};
  } else if(c.op==WRITE_SONG) {
    inscribe(p,c);
    c=(Cmd){.slot=-1};
  } else if (c.op==WEAR_BELT) {
    // A use or mining tap can arrive in the same host tick. Neither
    // the old nor the replacement item should be acted on by surprise.
    c.bits&=~(USE|DIG|ACT|BUILD_MASK|CONTACT_MASK);
    wear_belt(p,c.layout,c.item);
    c.op=0;
  } else if ((unsigned)c.slot < 8)
    p->slot = c.slot;
  if (s.cloud.spent[p-s.p]) s.cloud.spent[p-s.p]--;
  if (riding(p-s.p) && c.op==RECALL) stow_cart(p-s.p);
  else if(riding(p-s.p) || (!aloft(p-s.p) && (c.op==BOARD_CART || c.op==DRIVE_CART))) {
    drive_cart(p,c);
    survival(p);
    return;
  }
  if (c.op==SKY_TRIP) { sail_sky(p,c.item); return; }
  if (aloft(p-s.p)) {
    if (c.op==RECALL) sail_sky(p,0);
    else sky_trial_tick(p,c);
    return;
  }
  command(p, c.op, c.item);
  if (c.bits & PING) {
    s.pinX = fl(p->pos.x);
    s.pinZ = fl(p->pos.z);
    s.pinTime = 900;
    char note[44];
    snprintf(note, sizeof note, "P%d RALLY - ATLAS %d %d", (int)(p - s.p),
             s.pinX, s.pinZ);
    allmsg(note);
  }
  if (!s.far.layout || !drive_skiff(p,&c)) walk_or_swim(p,c);
  if (!p->hp) return;
  if (s.far.layout) discover_shore(p);
  // A duplicate cast while a live line is already out cannot reel
  // the catch or freeze the bite timer.
  bool reel=(c.bits&USE) && (!(c.bits&QUOTED_USE) || (c.surface>>28)==REEL_TAP);
  if (line_tick(p,reel)) c.bits&=~USE;
  Hit h = aim(p);
#ifndef HEADLESS
  if (builder.on && p==s.p && !training) {
    if (builder.request) {
      rewind_build(p,builder.request>0);
      c.bits&=~(DIG | USE | ACT);
    } else if (c.bits&(USE | DIG | ACT) || !builder.held || c.slot>=0 || c.op)
      builder.drag.live=false;
    else if (repeat_build(p,h)) c.bits=(c.bits&~BUILD_MASK)|USE;
  }
#endif
  // A deliberate use edge wins over a held trigger. Resolve only one
  // interaction against this ray, including on the co-op host.
  if ((c.bits & DIG) && !(c.bits & USE))
    dig_action(p,h,c.bits);
  else
    p->mine = 0;
  if (c.bits & USE) {
    if (c.bits & PERSONAL_PLAN) place_design(p,h,&c);
    else if (check_use(p,h,c))
      apply_use(p,h,(c.bits&SHAPE_MASK)>>SHAPE_SHIFT,(c.bits&TURN_MASK)>>TURN_SHIFT,over_clock(c));
  }
  if (c.bits & ACT) {
    int a = p->inv[FOOD] ? FOOD : p->inv[FRUIT] ? FRUIT : BUSH;
    if (p->hp==10 && p->food==10) msg(p,"ALREADY FULL");
    else if (p->inv[a]) {
      if (s.mode != 2)
        p->inv[a]--;
      p->food = min(10, p->food + (a == FOOD ? 8 : 4));
      p->hp = min(10, p->hp + (a==FOOD ? 4 : 2));
      msg(p, "PACK SNACK");
    } else
      msg(p, "GATHER BERRY BUSHES");
  }
  survival(p);
}
// Lanterns keep wandering spirits off. Raiders march past them.
static bool lamp_ward(Player *p) { return !raiding() && nearby(p,LAMP); }
static bool hearth_shelter(V pos) {
  return !raiding() && fabsf(pos.x-64.5f)<3.5f && fabsf(pos.z-64.5f)<3.5f &&
         fabsf(pos.y-18)<3 && at(64,18,64)==HEART;
}
#include "wildlife.h"
#include "darkwilds.h"
#include "raid.h"
#include "watchguard.h"
// A wild grazer outside the player's lane can be the only thing
// preventing another animal from stepping aside. Let it make room by
// taking its own grounded sidestep. Never move a second body during
// someone else's tick or override a companion's orders.
static bool make_room(Mob *m,Player *p,Cmd *c) {
  if (fabsf(c->dx)+fabsf(c->dz)<.05f) return false;
  float sn=sinf(p->yaw),cs=cosf(p->yaw);
  float vx=cs*c->dx+sn*c->dz,vz=sn*c->dx-cs*c->dz;
  bool across=fabsf(vz)>fabsf(vx);
  float d=across ? m->pos.x-p->pos.x : m->pos.z-p->pos.z;
  if (fabsf(d)<=.79f || fabsf(d)>=1.68f) return false;
  for(int i=0;i<HERD;i++) {
    Mob *near=s.crit+i;
    if (m==near || !grazer_id(i) || s.herd[i].order==POINTING) continue;
    float x=near->pos.x-p->pos.x,z=near->pos.z-p->pos.z;
    if (fabsf(across ? x : z)>.79f || x*vx+z*vz<-.01f ||
        (dist(near->pos,p->pos)>=1.55f && !grazer_over_step(near,p))) continue;
    V pass=near->pos;
    if (across) pass.x=p->pos.x+copysignf(.88f,d);
    else pass.z=p->pos.z+copysignf(.88f,d);
    if (!overlaps(pass,body(near),m->pos,body(m))) continue;
    V q=m->pos;
    if (across) q.x+=copysignf(.085f,d);
    else q.z+=copysignf(.085f,d);
    bool edge=!solid(get(add(m->pos,v(0,-.1f,0))));
    if (!lane_support(m,q,edge) || !paw_free(m,q)) return false;
    m->a=atan2f(p->pos.x-q.x,q.z-p->pos.z);
    m->pos=q;
    return true;
  }
  return false;
}
// A stationary player looking at the baker should not prevent them
// from stepping aside for someone approaching from the other side.
// Try the nearest moving traveller first. Both bodies still constrain
// every candidate step, including the one we move away from.
static bool make_lane(Mob *m,int id) {
  int order[N],count=0;
  float nearby[N];
  for(int j=0;j<N;j++) {
    if(!present_player(j) || fabsf(in[j].dx)+fabsf(in[j].dz)<.05f) continue;
    Player *p=s.p+j;
    V offset=add(p->pos,mul(m->pos,-1));
    float d=dot(offset,offset);
    if(d>=1.55f*1.55f || trace(add(m->pos,v(0,.82f,0)),offset,1,BODY_RAY).k>=0) continue;
    int at=count++;
    while(at>0 && nearby[at-1]>d) {
      nearby[at]=nearby[at-1];order[at]=order[at-1];at--;
    }
    nearby[at]=d;order[at]=j;
  }
  for(int i=0;i<count;i++) {
    int j=order[i];
    if(yield_path(m,id,s.p+j,in[j].dx,in[j].dz)) return true;
  }
  return false;
}
static void mobs(void) {
  bool night = sun() < .36f;
  if (harbors()) dock_routine();
  for (int i = 0; i < M; i++) {
    Mob *m = &s.crit[i];
    if (m->kind==MOTH) {
      // Hover near home and turn toward visitors. Never drift through a wall.
      float t=s.tick*.041f+i;
      V q=v(roost_x(i)+.5f+.65f*sinf(t),FLOOR_Y+.3f+.18f*cosf(t*2),
            FORK_Z+.5f+.48f*cosf(t));
      // Rise over a passing explorer, settling again when they leave.
      for(int j=0;j<N;j++) if (present_player(j) && dist(s.p[j].pos,m->pos)<1.65f &&
          (bonded(m) || s.p[j].belt[s.p[j].slot]!=BUSH ||
           fabsf(in[j].dx)+fabsf(in[j].dz)>.12f)) q.y=FLOOR_Y+1.48f;
      q.x=m->pos.x+limit(q.x-m->pos.x,-.08f,.08f);
      q.y=m->pos.y+limit(q.y-m->pos.y,-.08f,.08f);
      q.z=m->pos.z+limit(q.z-m->pos.z,-.08f,.08f);
      // When the horizontal path is blocked the moth can still rise.
      V lift=v(m->pos.x,q.y,m->pos.z);
      if (!mob_blocked(m,lift)) m->pos=lift;
      q.y=m->pos.y;
      if (!mob_blocked(m,q)) m->pos=q;
      float nearest=25;
      m->a=t;
      for (int j=0;j<N;j++) if (present_player(j)) {
        V d=add(s.p[j].pos,mul(m->pos,-1));
        float distance=dot(d,d);
        if (distance<nearest) { nearest=distance; m->a=atan2f(d.x,-d.z); }
      }
      continue;
    }
    if (guardian_id(i)) continue;
    if (m->kind==2 && raiding()) { raid_turn(m,i); continue; }
    if (companion(i)) { grazer_step(i); continue; }
    int bad = m->kind == 2;
    if (bad && s.wild.rules && wild_turn(m,i,night)) continue;
    if (m->hp <= 0) {
      if (training) continue; // A cleared gate stays cleared until retry.
      if (--m->wait<=0) return_wild(m);
      continue;
    }
    if (bad && (!night || s.mode == 1 || s.mode == 2 || spirits_gone()))
      continue;
    if (m->kind<=2 && !fern(i) &&
        (terrain_overlap(m->pos,body(m)) || get(m->pos)==SEA ||
         (bad && solar_tick()%DAY>DAY/2 && actor_collision(m->pos,body(m),NULL,m)))) {
      if (!relocate(m,fl(m->pos.x),fl(m->pos.z))) { m->hp=0; m->wait=60; }
      else if (bad) m->wait=max(16,m->wait);
      continue;
    }
    Player *p = NULL;
    float d = 1000;
    if (bad) p=wisp_prey(m,&d);
    else for (int j = 0; j < N; j++)
      if (present_player(j)) {
        float l = dist(s.p[j].pos, m->pos);
        bool bait = !fern(i) && m->kind==1 && !m->wait && l < 8 &&
                    s.p[j].belt[s.p[j].slot] == BUSH && s.p[j].inv[BUSH];
        bool following = p && !fern(i) && m->kind==1 && !m->wait && d < 8 &&
                         p->belt[p->slot] == BUSH && p->inv[BUSH];
        if ((bait && !following) || (bait == following && l < d)) {
          d = l;
          p = s.p + j;
        }
      }
    if (bad && hearth_shelter(m->pos)) {
      // Drift back out, including wisps already inside a legacy save.
      V escape=m->pos;
      escape.x+=m->pos.x<64.5f ? -.08f : .08f;
      if (!mob_blocked(m,escape)) m->pos=escape;
      continue;
    }
    if (!p)
      continue;
    if (fern(i)) { guide_step(m,p,d); continue; }
    if (m->wait > 0)
      m->wait--;
    if (m->kind==1) {
      // Finish landing before admiring berries or yielding. Neither
      // behaviour should suspend a grazer halfway down a stair.
      paw_land(m,.08f);
      if (!on_paws(m)) continue;
      if (d<3 && make_room(m,p,in+(p-s.p))) continue;
    }
    if (lane_walker(m)) {
      if(d>=1.55f || !make_lane(m,i)) workday(m,i,p,d);
      continue;
    }
    if (m->kind==1 && (d<1.55f || grazer_over_step(m,p)) &&
        yield_path(m,i,p,in[p-s.p].dx,in[p-s.p].dz)) continue;
    if (m->kind==TRADER) {
      m->a=atan2f(p->pos.x-m->pos.x,m->pos.z-p->pos.z);
      continue;
    }
    if (bad && unseen(p,m,d)) continue;
    if (bad && s.tick % 300 == (D)i * 5 && d > 28) {
      float a = (rnd() % 628) * .01f;
      settle_mob(m,fl(p->pos.x+cosf(a)*15),fl(p->pos.z+sinf(a)*15));
      continue;
    }
    bool lure = !bad && !m->wait && d < 8 &&
                p->belt[p->slot] == BUSH && p->inv[BUSH];
    if (lure && d < 1.8f)
      continue;
    if (bad && s.wild.breed[i]) { stalk(m,i,p,d); continue; }
    if (lure || (bad && d < 24))
      m->a = atan2f(p->pos.x - m->pos.x, m->pos.z - p->pos.z);
    else if (rnd() % 77 == 0)
      m->a += rnd() % 61 * .09f;
    if (bad) {
      if (on_watch() && guard_row(i)) watch_approach(m,i,p,d);
      else haunt(m,i,p,d);
      continue;
    }
    float sp=.023f;
    V q = add(m->pos, v(sinf(m->a) * sp, 0, -cosf(m->a) * sp));
    if (q.x < 1 || q.z < 1 || q.x >= W-1 || q.z >= W-1) {
      m->a += PI;
      continue;
    }
    if (get(add(q,v(0,-.1f,0)))==SEA) { m->a+=PI; continue; }
    if (!solid(get(add(q, v(0,-.1f,0)))) &&
        !solid(get(add(q, v(0,-1.1f,0))))) {
      m->a += 1.8f;
      continue;
    }
    Body b=body(m);
    if (terrain_overlap(q,b)) {
      // Step only when grounded and both the vertical rise and the new
      // horizontal position have headroom. Never climb an entire wall.
      V lift=m->pos;
      q.y=lift.y=fl(q.y+.1f)+1.001f;
      // A lantern or berry bush is solid but makes a poor perch.
      // Do not sidestep up onto a narrow prop or tree while grazing.
      bool perch=false;
      for(int x=fl(q.x-b.radius);x<=last_cell(q.x+b.radius);x++)
        for(int z=fl(q.z-b.radius);z<=last_cell(q.z+b.radius);z++) {
          int floor=at(x,fl(q.y)-1,z);
          if (floor==LAMP || floor==BUSH || floor==LEAF || floor==LOG) perch=true;
        }
      // The raised position must still have a landing. Otherwise
      // a shoulder brushing a higher bank can strand the animal
      // two blocks above the floor under its centre.
      if (perch || (!solid(get(add(q,v(0,-.1f,0)))) && !solid(get(add(q,v(0,-1.1f,0))))) ||
          !terrain_overlap(add(m->pos,v(0,-.09f,0)),b) ||
          !paw_free(m,lift) || !paw_free(m,q)) {
        m->a+=1.8f;
        continue;
      }
    }
    if (!paw_free(m,q)) {
      m->a+=1.8f;
      continue;
    }
    m->pos = q;
  }
}
#include "guardian.h"
static void step(void) {
  nc = 0;
  if (s.loss)
    return;
  s.tick++;
  if (s.pinTime > 0)
    s.pinTime--;
  if (s.victoryTicks > 0)
    s.victoryTicks--;
  if (s.tick % (DAY*day_scale()) == 0) {
    s.days++;
    herd_morning();
    if (s.mode == 3 && !s.won && s.days >= 3) {
      if (s.hunt.area) hunt_end();
      s.loss = 1;
      milestone=true;
      dirty = true;
      return;
    }
  }
  for (int j = 0; j < N; j++)
    if (s.p[j].active) {
      Cmd c=in[j];
      c.bits |= (c.bits & TAP_MASK) >> TAP_SHIFT;
      if(s.runs.pad[j].age) fade_pad(j);
      player(s.p + j, c);
      if (s.cook[j].left && !down(j)) cook_tick(j);
      in[j].bits &= ~(USE | ACT | FLY | PING | WINDSTEP | SKATE_KEYS | BRACE_TAP | BUILD_MASK | TAP_MASK);
      if (!(in[j].bits&DIG)) in[j].bits&=~CONTACT_MASK;
      in[j].op = 0;
      in[j].yaw = in[j].pit = 0;
    }
  if (s.hunt.area) hunt_tick();
  mobs();
  if (s.wild.rules || raiding()) spit_tick();
  if (s.raid.phase) raid_tick();
  if (s.under.built) under_tick();
  tend_world();
  drive_receivers();
  if(s.reef.visited) reef_tick();
  if(s.runs.built) for(int j=0;j<N;j++) if(s.runs.run[j].mode) race_tick(j);
  dirty = true;
}
