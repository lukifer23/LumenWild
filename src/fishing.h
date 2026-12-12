#pragma once
static bool fishing_water(int k) {
  return k>=W*W && k<SZ && world[k]==SEA && world[k-W*W]==SEA &&
         at(k%W,k/(W*W)+1,k/W%W)==AIR;
}
static V float_pos(int k) {
  return v(k%W+.5f,k/(W*W)+1.06f,k/W%W+.5f);
}
// The normal aim ray passes through water for planting and mining. Cast
// only onto an exposed surface before that ray's first obstruction.
static int cast_cell(Player *p,Hit h) {
  if (p->belt[p->slot]!=BEAN || get(eyes(p))==SEA) return -1;
  Hit water=trace(eyes(p),dir(p),6,false);
  return water.t<h.t && water.side==1 && fishing_water(water.k) ? water.k : -1;
}
static bool fish_action(Player *p,Hit h) {
  Angler *a=s.anglers+(p-s.p);
  if (a->timer) {
    if (a->timer>REEL_TICKS) msg(p,"TOO SOON - FISH ESCAPED");
    else if (a->fish>=99) msg(p,"FISH BASKET FULL");
    else {
      a->fish++;
      p->score+=12;
      msg(p,"CAUGHT A SUNFIN - SEEDS AT OVEN");
    }
    a->timer=0;
    return true;
  }
  if (p->belt[p->slot]!=BEAN) return false;
  if (h.k>=0 && world[h.k]==OVEN && a->fish) {
    if (p->inv[FOOD]>997) msg(p,"MAKE ROOM FOR TWO PIES");
    else if (!p->inv[BOARD] && s.mode!=2) msg(p,"NEED A PLANK FOR FUEL");
    else {
      if (s.mode!=2) p->inv[BOARD]--;
      a->fish--;
      give(p,FOOD,2);
      msg(p,"SUNFIN SUPPER - TWO TRAIL PIES");
    }
    return true;
  }
  int k=cast_cell(p,h);
  if (k<0) return false;
  if (a->fish==99) msg(p,"FISH BASKET FULL");
  else if (!p->inv[BEAN] && s.mode!=2) msg(p,"NEED 1 SEED FOR BAIT");
  else {
    if (s.mode!=2) p->inv[BEAN]--;
    a->cell=k;
    a->timer=REEL_TICKS+45+hash(s.seed+s.tick+k)%61;
    msg(p,"LINE OUT - WAIT FOR BITE");
  }
  return true;
}
static void line_tick(Player *p) {
  Angler *a=s.anglers+(p-s.p);
  if (!a->timer) return;
  if (p->belt[p->slot]!=BEAN || dist(eyes(p),float_pos(a->cell))>7 ||
      !fishing_water(a->cell) || get(eyes(p))==SEA) {
    a->timer=0;
    msg(p,"LINE CUT");
  } else if (--a->timer==REEL_TICKS) msg(p,"BITE - L2 REEL NOW");
  else if (!a->timer) msg(p,"FISH GOT AWAY");
}
