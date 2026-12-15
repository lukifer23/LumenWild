#pragma once
// The stovetop is a local, unhurried timing game. Only the final three
// marker positions cross the link. The host scores them and rechecks
// the exact oven, ingredients and meal number before it spends anything.
enum { SERVE_PACKET=6, FLIPS=3, PAN_WIDTH=100 };
typedef struct {
  const char *name,*effect,*step[FLIPS];
  int rank,a,na,b,nb;
  D color;
} Dish;
static const Dish dishes[DISHES]={
  [BERRY_BUN]={"BERRY BUN","+2 FRUIT AND +1 BERRY PER HARVEST",{"KNEAD","FILL","BAKE"},2,BUSH,2,BEAN,1,0xff768f},
  [SUN_TOAST]={"SUN TOAST","BREAK BLOCKS WITH FEWER HITS",{"SLICE","TOAST","GLAZE"},2,FRUIT,1,FOOD,1,0xffca51},
  [REEF_POT]={"REEF POT","SWIM FASTER AND HOLD MORE AIR",{"CHOP","SEAR","SIMMER"},3,BEAN,1,0,1,0x45efd2},
  [MOON_TART]={"MOON TART","CARRY LIGHT AND STAY WARM IN RAIN",{"PRESS","FILL","CARAMELIZE"},4,FRUIT,2,BUSH,2,0xdba2ff}
};
typedef struct {
  D oven,number;
  U dish,fish,mark[FLIPS],reserved[3];
} Serving;
_Static_assert(sizeof(Serving)==16,"serving message");
static bool cook_ready(const State *t,int d) {
  return t->mode==2 || max(t->trust[0],t->trust[1])>=dishes[d].rank;
}
static int meal_seconds(int stars) { return 120+30*stars; }
static bool valid_cooking(const State *t) {
  if (t->favors>>DISHES) return false;
  for(int d=0;d<DISHES;d++) if (t->favors&(1u<<d)) {
    bool made=false;
    for(int i=0;i<N;i++) if(t->cook[i].best[d]) made=true;
    if (!made || !neighbor_on(t,d)) return false;
  }
  for(int i=0;i<N;i++) {
    const Cook *c=t->cook+i;
    int count=0;
    for(int d=0;d<DISHES;d++) if (c->best[d]) {
      count++;
      if (!cook_ready(t,d) || c->best[d]>FLIPS+1) return false;
    }
    if ((!count)!=(!c->served) || (D)count>c->served || c->meal>DISHES || c->stars>FLIPS) return false;
    if (c->meal) {
      if (!c->left || c->left>30*meal_seconds(c->stars) || c->best[c->meal-1]<=c->stars) return false;
    } else if (c->left || c->stars) return false;
  }
  return true;
}
static bool order_valid(const Serving *a) {
  if (a->oven>=(D)SZ || a->dish>=DISHES || a->fish>=FISH_KINDS ||
      (a->dish!=REEF_POT && a->fish)) return false;
  for(int j=0;j<FLIPS;j++) if (a->mark[j]>PAN_WIDTH || a->reserved[j]) return false;
  return true;
}
static int flip_target(const Serving *a,int step) {
  // Alternating sides, with a little variety on successive servings.
  D code=hash(s.seed+a->number*7919u+a->dish*181u);
  int x=22+hash(code+step)%19;
  return ((code>>8)^step)&1 ? x : PAN_WIDTH-x;
}
static int flip_margin(int step) { return 13-step*2; }
static bool flip_star(const Serving *a,int step) {
  return abs(a->mark[step]-flip_target(a,step))<=flip_margin(step);
}
static int flip_count(const Serving *a) {
  int count=0;
  for(int j=0;j<FLIPS;j++) count+=flip_star(a,j);
  return count;
}
static bool can_cook(Player *p,Hit h) {
  int id=p-s.p;
  return h.k>=0 && world[h.k]==OVEN && pie_yield(h.k)==3 &&
         !s.anglers[id].timer && !s.far.sailing[id] && !riding(id) &&
         !aloft(id) && !challenging(id) && !design_obscured(p,h);
}
static const char *order_problem(Player *p,const Serving *a) {
  int id=p-s.p;
  if (!order_valid(a) || !p->active || !p->hp || s.loss) return "CANNOT COOK NOW";
  if (s.cook[id].served!=a->number || a->number==UINT32_MAX) return "MEAL ALREADY SERVED";
  int d=a->dish;
  const Dish *dish=dishes+d;
  if (!cook_ready(&s,d)) return d==MOON_TART ? "LIGHT THE NIGHT MARKET FIRST" :
                                d==REEF_POT ? "FEED THE HARVEST CREW FIRST" : "GLAZE THE BAKERY FIRST";
  Hit h=aim(p);
  if ((D)h.k!=a->oven || !can_cook(p,h)) return "FACE AN IDLE GLAZED OVEN";
  if (s.mode==2) return NULL;
  if (d==REEF_POT && basket(&s,id,a->fish)<1) return "CATCH OR SELECT A FISH";
  if (!p->inv[BOARD]) return "NEED A PLANK FOR FUEL";
  if (p->inv[dish->a]<dish->na || (dish->b && p->inv[dish->b]<dish->nb)) return "GATHER THE MISSING INGREDIENTS";
  return NULL;
}
static bool serve_meal(Player *p,const Serving *a) {
  const char *error=order_problem(p,a);
  if (error) { msg(p,error);return false; }
  int id=p-s.p,d=a->dish,stars=flip_count(a);
  const Dish *dish=dishes+d;
  Cook *c=s.cook+id;
  bool unlock=!outfit_ready(PASTRY_CHEF);
  if (s.mode!=2) {
    p->inv[BOARD]--;
    p->inv[dish->a]-=dish->na;
    if (d==REEF_POT) keep_fish(id,a->fish,-1);
    else p->inv[dish->b]-=dish->nb;
  }
  p->food=min(10,p->food+5);
  p->hp=min(10,p->hp+2);
  c->served++;
  c->best[d]=max(c->best[d],stars+1);
  c->meal=d+1;
  c->stars=stars;
  c->left=30*meal_seconds(stars);
  dirty=milestone=true;
  char line[44];
  snprintf(line,sizeof line,"%s   %d/3   %d:%02d",dish->name,stars,c->left/1800,c->left/30%60);
  if (unlock && outfit_ready(PASTRY_CHEF)) allmsg("PASTRY CHEF UNLOCKED   X X Y");
  else msg(p,line);
  return true;
}
// Each recipe leaves a taste for the resident who taught their trade.
// Their first visit earns a permanent plan for the island. No second
// charge, and a second seat making the same visit cannot earn it twice.
static void share_meal(Player *p,int d) {
  int id=p-s.p;
  if ((unsigned)d>=DISHES || !neighbor_on(&s,d) || !p->active || !p->hp || s.loss) return;
  if (s.anglers[id].timer || s.far.sailing[id] || challenging(id) || aloft(id) || riding(id)) {
    msg(p,"FINISH YOUR ACTIVITY TO SHARE");return;
  }
  if (shared(d)) { msg(p,"ALREADY SHARED   START L1 FOR PLANS");return; }
  if (!nourished(id,d)) { msg(p,"EAT THEIR FAVORITE DISH FIRST");return; }
  int who=6+d;
  if (resident_contact(p,aim(p))!=who) { msg(p,"FACE YOUR FRIEND AND MOVE CLOSER");return; }
  s.favors|=1u<<d;
  s.crit[who].wait=65;
  milestone=dirty=true;
  char line[44];
  static const char *gift[DISHES]={"MOSS MILL","PIE SHOP","REEF GALLERY","MOON STAGE"};
  snprintf(line,sizeof line,"%s TAUGHT %s   START L1",resident(who),gift[d]);
  allmsg(line);
}
static void cook_tick(int id) {
  Cook *c=s.cook+id;
  if (c->left && !--c->left) {
    c->meal=c->stars=0;
    if (!s.p[id].ttl) msg(s.p+id,"MEAL EFFECT ENDED");
  }
}
