#pragma once
// No scarce ingredient is reserved while browsing. Online, the world
// carries on and the host may have changed the oven before A serves it.
enum { MENU_CARD, AT_STOVE, TASTE, TOSS_MS=430 };
typedef struct {
  Serving order;
  int screen,step,fish;
  D start,shown;
  bool slow,inBand,visible;
} Kitchen;
static Kitchen kitchen;
static void start_cooking(int oven) {
  openpage(COOKBOOK);
  Kitchen *p=&kitchen;
  *p=(Kitchen){.order={.oven=oven,.number=s.cook[me].served},.fish=supper(me)};
  // Start with an untried recipe that can be made from this pack.
  int chosen=-1;
  for(int d=0;d<DISHES;d++) {
    Serving a={.oven=oven,.number=p->order.number,.dish=d,.fish=d==REEF_POT ? p->fish : 0};
    if (order_problem(self(),&a)) continue;
    if (chosen<0) chosen=d;
    if (!s.cook[me].best[d]) { chosen=d;break; }
  }
  // Keep a pinned supper first even if the pack is still short.
  int visit=tracking-VISIT_ROUTE;
  if (visit_open(visit)) chosen=visit;
  p->order.dish=max(0,chosen);
  if (chosen==REEF_POT) p->order.fish=p->fish;
  freeze=1;
  chime(CHIME_SPOON,.54f,.95f,0);
  chime(CHIME_DROP,.37f,1.15f,105);
}
static int pan_span(int step) { return (1350-140*step)*(kitchen.slow ? 2 : 1); }
static int pan_mark(D now) {
  int n=kitchen.step,span=pan_span(n);
  D ms=now-kitchen.start;
  if (n && ms<TOSS_MS) return 0;
  int part=(ms-(n ? TOSS_MS : 0))%(2*span);
  return (min(part,2*span-part)*PAN_WIDTH+span/2)/span;
}
static bool pan_in_band(D now) {
  return abs(pan_mark(now)-flip_target(&kitchen.order,kitchen.step))<=flip_margin(kitchen.step);
}
static void pan_sound(D now) {
  if (page!=COOKBOOK || kitchen.screen!=AT_STOVE) return;
  bool inside=pan_in_band(now);
  if (inside && !kitchen.inBand) chime(CHIME_DROP,.41f,1+.12f*kitchen.step,0);
  kitchen.inBand=inside;
}
static void pan_present(D now) {
  if (kitchen.screen!=AT_STOVE) return;
  kitchen.shown=now;
  kitchen.visible=true;
  pan_sound(now);
}
static void choose_fish(void) {
  for(int j=1;j<FISH_KINDS;j++) {
    int next=(kitchen.fish+j)%FISH_KINDS;
    if (basket(&s,me,next)>0 || (s.mode==2 && fish_on_chart(&s,next))) {
      kitchen.order.fish=kitchen.fish=next;
      cue(FXWater,.48f,1.17f,0);
      return;
    }
  }
  warn("NO OTHER SPECIES IN YOUR BASKET");
}
static void confirm_dish(void) {
  Serving *a=&kitchen.order;
  const char *issue=order_problem(self(),a);
  if (issue) { warn(issue);return; }
  if (client) {
    if (!joined) { warn("WAIT FOR THE HOST");return; }
    memcpy(packet+16,a,sizeof *a);
    enqueue(peers,wrap(SERVE_PACKET,sizeof *a));
  } else if (!serve_meal(self(),a)) {
    warn(self()->note);return;
  }
  openpage(PLAY);
  freeze=1;
}
static void cook_button(int b,D now) {
  Kitchen *p=&kitchen;
  Serving *a=&p->order;
  notice[0]=0;
  if (b==6) { openpage(PAUSED);freeze=1;return; }
  if (b==1) {
    if (p->screen==MENU_CARD) { openpage(PLAY);freeze=1; }
    else { p->screen=MENU_CARD;p->step=0;memset(a->mark,0,sizeof a->mark); }
    cue(FXTurn,.39f,.89f,0);
    return;
  }
  if (p->screen==MENU_CARD) {
    int move=(b==10 || b==12 || b==14)-(b==9 || b==11 || b==13);
    if (move) {
      a->dish=(a->dish+move+DISHES)%DISHES;
      a->fish=a->dish==REEF_POT ? p->fish : 0;
      cue(FXTurn,.42f,1,0);
    } else if (b==2 && a->dish==REEF_POT) choose_fish();
    else if (b==3) {
      p->slow=!p->slow;
      chime(CHIME_SPOON,.53f,p->slow ? .8f : 1.18f,0);
    } else if (b==0) {
      const char *issue=order_problem(self(),a);
      if (issue) { warn(issue);return; }
      p->screen=AT_STOVE;
      p->start=now;p->step=0;p->inBand=p->visible=false;
      chime(CHIME_STEAM,.59f,.98f,0);
    }
    return;
  }
  if (p->step && now-p->start<TOSS_MS) return;
  if (p->screen==TASTE) {
    bool visit=b==2 && visit_open(a->dish);
    if (b && !visit) return;
    confirm_dish();
    if (visit && page==PLAY) tracking=VISIT_ROUTE+a->dish;
    return;
  }
  if (b) return;
  int step=p->step;
  // Score the mark the player saw on the last frame, even at the end
  // of a gold window. Discard a stale frame after a long suspension.
  D shown=p->visible && now-p->shown<=100 ? p->shown : now;
  a->mark[step]=pan_mark(shown);
  bool good=flip_star(a,step);
  p->inBand=p->visible=false;
  p->start=now;
  chime(CHIME_SPOON,.5f,.85f+step*.17f,0);
  if (good) chime(CHIME_OVEN,.52f,1+step*.25f,83);
  else cue(FXRustle,.56f,.8f,130);
  if (++p->step==FLIPS) {
    p->screen=TASTE;
    chime(CHIME_STEAM,.52f,1.12f,181);
    if (flip_count(a)==FLIPS) chime(CHIME_GLINT,.55f,1.31f,328);
  }
}
