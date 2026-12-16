#pragma once
// An L2 edge can arrive several ticks after a guest saw a sale or a
// ready tray. Remember both what was aimed at and what the tap costs.
// A stale action must not fall through to a new trade, building, or
// consuming a second batch of ingredients. The host re-aims after moving.
// 0..7 are material receipts, 8 is a trade, 9 a creature, A a
// cast, B a reel, C an oven, D a harvest, E a placement, F a clock build. The pressed
// frame's empty cell and held block must still match after the physics
// step, including falling off a ledge in solo play.
_Static_assert(MATERIALS<=128 && MAX_CELLS<=(1<<22) && FISH_KINDS<=15,"tap fields");
enum { CAST_TAP=10, REEL_TAP=11, PLACE_TAP=14, CLOCK_BUILD_TAP=15 };
_Static_assert(ITEMS<=64,"six-bit item for a placement tap");
static D use_quote(Player *p,Hit h) {
  int seat=p-s.p;
  Angler *line=s.anglers+seat;
  if (line->timer) return (D)REEL_TAP<<28 | (D)line->cell;
  int id=aimed_mob(p,h);
  if (id>=0) {
    Mob *m=s.crit+id;
    int held=p->belt[p->slot];
    if (m->kind>=TRADER && m->kind!=MOTH) {
      Trade t=offer(m,held);
      if (t.pay!=held) t=(Trade){.pay=held};
      return 0x80000000u | (D)deal_id(id,t);
    }
    // Feeding, finding a cache, and starting a placement are distinct
    // actions even when an animal steps across the view for one tick.
    bool cache=companion(id) && s.herd[id].order==POINTING;
    return 0x90000000u | (D)id | (D)m->kind<<5 | (D)(held==BUSH)<<8 | (D)cache<<9;
  }
  int a=h.k>=0 ? world[h.k] : AIR;
  bool cook=a==OVEN && p->belt[p->slot]==BEAN && line->fish;
  if (!cook) {
    int lake=cast_cell(p,h);
    if (lake>=0) return (D)CAST_TAP<<28 | (D)lake | (D)lure()<<22;
  }
  if (h.k<0) return 0;
  if (build_surface(a)) {
    int held=p->belt[p->slot];
    if (h.prev>=0 && held!=BUSH && (placeable(held) || held==BEAN))
      return (D)PLACE_TAP<<28 | (D)held<<22 | (D)h.prev;
    return 0;
  }
  if (moon_tile(a)) {
    int id=moon_focus(p,h);
    // A floor tap addresses the stone rather than a particular square.
    // Bit 23 is above the largest cell. The revision covers over 14
    // hours of continuous rolls, even at the maximum input rate.
    if(id>=0) return (D)MOON_PATH<<24 | (1u<<23) | (D)moon_heading(p,id)<<21 |
                     (D)id<<17 | (s.hollow.game[id].revision&0x1ffff);
  }
  if (a==FRUIT) return 0xd0000000u | (D)h.k | (D)self_sown(h.k)<<22;
  if(prism(a) && vault_at(h.k)==2) {
    VaultMap m=vault_map(s.seed,2);
    int i=vault_mirror(m,h.k);
    if(gold_turn(2,i)) {
      int mate=crystal_cell(m.mirror[i+1],W);
      return design_surface(h) | (D)optic_face(world[mate])<<22;
    }
  }
  if (!oven(a)) return design_surface(h);
  // The oven's exact phase, glazing and species fit above its 22-bit
  // cell. Bit 30 separates oven receipts from other surface materials.
  int kind=cook ? supper(seat)+1 : 0;
  return 0xc0000000u | (D)h.k | (D)(a-OVEN)<<22 |
         (D)(pie_yield(h.k)==3)<<24 | (D)kind<<25;
}
// The modifier belongs to the L2 press, not the held state a tick
// later. A short B chord can be released in the same guest packet batch.
// Quote the exact empty placement cell as well as the held item.
static D press_quote(Player *p,Hit h,bool overClock) {
  D q=use_quote(p,h);
  if(overClock && valid_cell(h.k) && world[h.k]==RUN_CLOCK && q==design_surface(h)) {
    if(!valid_cell(h.prev)) return q;
    return (D)CLOCK_BUILD_TAP<<28 | (D)p->belt[p->slot]<<22 | (D)h.prev;
  }
  return q;
}
static bool over_clock(Cmd c) {
  return c.bits&QUOTED_USE ? c.surface>>28==CLOCK_BUILD_TAP : !!(c.bits&DOWN);
}
static inline void quote_use(Player *p,Cmd *c) {
  if (!(c->bits&USE) || (c->bits&PERSONAL_PLAN)) return;
  Hit h=build_hit(p,aim(p),(c->bits&SHAPE_MASK)>>SHAPE_SHIFT);
  c->bits|=QUOTED_USE;
  c->surface=press_quote(p,h,!!(c->bits&DOWN));
}
static bool check_use(Player *p,Hit h,Cmd c) {
  if (!(c.bits&QUOTED_USE)) return true;
  h=build_hit(p,h,(c.bits&SHAPE_MASK)>>SHAPE_SHIFT);
  if (c.surface!=press_quote(p,h,over_clock(c))) {
    msg(p,"TARGET CHANGED   LOOK AGAIN");
    return false;
  }
  if (!c.surface || (c.surface>>28)==REEL_TAP) return true;
  int id=aimed_mob(p,h);
  float reach=id>=0 ? 4 : (c.surface>>28)==CAST_TAP ? trace(eyes(p),dir(p),6,false).t : h.t;
  float stop=clip_friends(p-s.p,eyes(p),dir(p),reach);
  if (stop<reach && (id<0 || in_sight(p,h,stop)!=id)) {
    msg(p,"SOMEONE IS IN THE WAY");
    return false;
  }
  return true;
}
