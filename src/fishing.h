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
// The request names the exact glass and the fish seen in it. A guest
// cannot take whatever happens to be there when the host receives it.
static inline int tank_request(int k,int old,int place) {
  return k | ((place+1)<<TANK_SHIFT) | ((old+1)<<(TANK_SHIFT+4));
}
static bool can_tend(Player *p,Hit h) {
  int id=p-s.p;
  return tank_glass(h.k) && !training && !aloft(id) && !s.far.sailing[id] &&
         !s.anglers[id].timer && !design_obscured(p,h) && guide_aim(p)<0;
}
static void tend_tank(Player *p,int request) {
  int id=p-s.p, k=request&TANK_CELL;
  int place=(int)(((D)request>>TANK_SHIFT)&15)-1,old=(int)((D)request>>(TANK_SHIFT+4))-1;
  Hit h=aim(p);
  if (old>=FISH_KINDS || place>=FISH_KINDS || old==place || h.k!=k ||
      !can_tend(p,h) || tank_fish(k)!=old) { msg(p,"TANK CHANGED   LOOK AGAIN"); return; }
  if (place>=0 && !basket(&s,id,place)) { msg(p,"NO SUCH FISH IN YOUR BASKET"); return; }
  if (place<0 && s.anglers[id].fish>=99) { msg(p,"BASKET FULL   TRY A SWAP"); return; }
  int i=tank_index(k);
  if (i<0) {
    i=0;
    while (i<TANK_LIMIT && s.tides.tank[i]) i++;
    if (i==TANK_LIMIT) { msg(p,"16 TANKS FULL   EMPTY ONE FIRST"); return; }
  }
  if (place>=0) keep_fish(id,place,-1);
  if (old>=0) keep_fish(id,old,1);
  s.tides.tank[i]=place<0 ? 0 : (D)k|((D)(place+1)<<TANK_SHIFT);
#ifndef HEADLESS
  build_changed(k);
  build_changed(k-W*W);
#endif
  char note[44];
  snprintf(note,sizeof note,"%s   %s",shoal[place<0 ? old : place].name,
           place<0 ? "BACK IN BASKET" : old<0 ? "IN TANK" : "FISH SWAPPED");
  msg(p,note);
  milestone=true;
}
// Cook the most plentiful species first so one new catch can be kept.
static int supper(int id) {
  int most=SUNFIN;
  for (int i=1;i<FISH_KINDS;i++) if (basket(&s,id,i)>basket(&s,id,most)) most=i;
  return most;
}
static void land_fish(Player *p) {
  int id=p-s.p, kind=s.tides.bag[id].line;
  Angler a=s.anglers[id];
  const Fish *f=shoal+kind;
  bool gold=great_catch(a.timer);
  int low=shortest_fish(kind,gold);
  int cm=low+hash(s.seed+s.tick+a.cell*31u+id*4099u)%(f->large-low+1);
  bool first=!s.tides.best[kind],best=cm>s.tides.best[kind];
  if (best) s.tides.best[kind]=cm;
  if (s.tides.landed[kind]<UINT16_MAX) s.tides.landed[kind]++;
  if (gold) s.tides.gold|=1<<kind;
  keep_fish(id,kind,1);
  s.tides.bag[id].recent=(kind+1)|(gold ? LAND_GOLD : 0);
  s.tides.bag[id].length=cm;
  p->score+=gold ? 24 : 12;
  char note[44];
  int total=tide_count(&s);
  const char *reward=first ? (total==2 ? "GOLD CORK" : total==3 ? "FREE LURE" :
                      total==4 ? "MARINER COAT" : total==7 ? "FULL CHART" : "NEW SPECIES") :
                      best ? "NEW BEST" : "IN BASKET";
  snprintf(note,sizeof note,"%s%s %d CM   %s",gold ? "GOLD " : "",f->name,cm,reward);
  msg(p,note);
  p->ttl=105;
  milestone=true;
}
static bool fish_action(Player *p,Hit h) {
  int id=p-s.p;
  Angler *a=s.anglers+id;
  if (a->timer) {
    if (a->timer>REEL_TICKS) msg(p,"TOO SOON - FISH ESCAPED");
    else if (a->fish>=99) msg(p,"FISH BASKET FULL");
    else land_fish(p);
    cut_line(id);
    return true;
  }
  if (p->belt[p->slot]!=BEAN) return false;
  if (h.k>=0 && world[h.k]==OVEN && a->fish) {
    int count=pie_yield(h.k);
    if (!room_for_pies(p,count)) return true;
    if (!p->inv[BOARD] && s.mode!=2) msg(p,"NEED A PLANK FOR FUEL");
    else {
      if (s.mode!=2) p->inv[BOARD]--;
      int kind=supper(id);
      keep_fish(id,kind,-1);
      give(p,FOOD,count);
      char note[44];
      snprintf(note,sizeof note,"%s SUPPER - %s TRAIL PIES",shoal[kind].name,count==3 ? "THREE" : "TWO");
      msg(p,note);
      milestone=true;
    }
    return true;
  }
  int k=cast_cell(p,h);
  if (k<0) return false;
  if (a->fish==99) msg(p,"FISH BASKET FULL");
  else if (!p->inv[BEAN] && s.mode!=2 && !lure()) msg(p,"CRAFT SEEDS FROM A BERRY");
  else {
    if (s.mode!=2 && !lure()) p->inv[BEAN]--;
    s.tides.bag[id].line=water_kind(k%W,k/W%W,sun()<.36f);
    a->cell=k;
    a->timer=REEL_TICKS+45+hash(s.seed+s.tick+k)%61;
    msg(p,"LINE OUT - WAIT FOR BITE");
  }
  return true;
}
// Judge L2 against the bite the player just saw, including its last
// tick. If movement cut the line this tick, consume the input too.
static bool line_tick(Player *p,bool reel) {
  int id=p-s.p;
  Angler *a=s.anglers+id;
  if (!a->timer) return false;
  if (p->belt[p->slot]!=BEAN || dist(eyes(p),float_pos(a->cell))>7 ||
      !fishing_water(a->cell) || get(eyes(p))==SEA) {
    cut_line(id);
    msg(p,"LINE CUT");
    return true;
  }
  if (reel) return false;
  if (--a->timer==REEL_TICKS) msg(p,"BITE - L2 REEL NOW");
  else if (!a->timer) { cut_line(id); msg(p,"FISH GOT AWAY"); }
  return false;
}
