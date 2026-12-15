#pragma once
// The list, the confirmation and the host all start with the very same
// block costs as placement. A kit is stock in the ordinary pack. There is
// no second inventory and nothing is reserved by opening or pinning it.
enum { FIRE_GLASS=1, FIRE_BRICK=2, FIRE_TILES=4, FROM_VAULT=8, KIT_MAX=9 };
typedef struct { U shape,material,count,options; } Kit;
typedef struct {
  int direct[ITEMS];   // remains in the pack for placement
  int need[ITEMS];     // direct plus inputs to other recipes
  int take[ITEMS];     // exactly what leaves the vault
  int made[ITEMS];     // includes intermediate goods
  int lack[ITEMS];     // still to gather after every conversion
  int batches[LEN(recipes)];
  int missing,first,crafts,pulls,kiln,overflow,full;
} Bill;
_Static_assert(sizeof(Kit)==4 && ITEMS<64,"kit request");
static int kit_id(Kit k) {
  return k.shape | (k.material<<6) | (k.count<<12) | (k.options<<16);
}
static Kit kit_from(int id) {
  return (Kit){id&63,(id>>6)&63,(id>>12)&15,(id>>16)&15};
}
static bool valid_kit(Kit k) {
  if(k.shape>=PLAN_COUNT || !k.count || k.count>KIT_MAX || k.options>=16 ||
     !k.material || k.material>=ITEMS) return false;
  int fixed=required_material(k.shape);
  if(fixed) return k.material==fixed;
  if(k.shape==SINGLE) return (placeable(k.material) && k.material!=BUSH) || k.material==BEAN;
  return construction(k.material);
}
// A zero material cannot be used for a stock plan. It distinguishes a
// personal drawing without taking an ID from the six-bit plan catalog.
static bool personal_kit(Kit k) {
  return k.shape==SINGLE && !k.material && k.count && k.count<=KIT_MAX && k.options<16;
}
static bool valid_kit_cmd(Cmd c) {
  if(!c.surface || (unsigned)c.item>=1u<<20) return false;
  Kit k=kit_from(c.item);
  Blueprint form;
  return valid_kit(k) || (personal_kit(k) && design_recipe(&c.design,&form));
}
static int kit_recipe(Kit k,int t) {
  if(t==GLASS && (k.options&FIRE_GLASS)) return KILN_GLASS;
  if(t==BRICK && (k.options&FIRE_BRICK)) return KILN_BRICK;
  if(t==TILES && (k.options&FIRE_TILES) && recipe_known(KILN_MOSAIC)) return KILN_MOSAIC;
  for(int i=0;i<LEN(recipes);i++)
    if(recipes[i].out==t && !needs_oven(i)) return i;
  return -1;
}
// Reserve existing supplies before expanding a shortfall. Several parts
// can require the same item. Count previous batches and their leftovers
// before rounding again. The workbench recipes form an acyclic graph.
static void kit_need(Bill *b,Player *p,Kit k,int t,int n) {
  b->need[t]+=n;
  int deficit=b->need[t]-p->inv[t]-b->made[t]-b->take[t];
  if(deficit<=0) return;
  if(k.options&FROM_VAULT) {
    int grab=min(s.vault[t]-b->take[t],deficit);
    b->take[t]+=grab;b->pulls+=grab;
    deficit-=grab;
    if(!deficit) return;
  }
  int i=kit_recipe(k,t);
  if(i<0) {
    if(!b->first) b->first=t;
    b->missing+=deficit-b->lack[t];
    b->lack[t]=deficit;
    return;
  }
  Recipe r=recipes[i];
  int runs=(deficit+r.num-1)/r.num;
  b->batches[i]+=runs;
  b->crafts+=runs;
  b->kiln|=needs_oven(i);
  b->made[t]+=runs*r.num;
  kit_need(b,p,k,r.a,runs*r.na);
  if(r.nb) kit_need(b,p,k,r.b,runs*r.nb);
}
static int kit_delta(const Bill *b,int t) {
  return b->take[t]+b->made[t]-(b->need[t]-b->direct[t]);
}
static Bill kit_bill(Player *p,Kit k,const Design *design) {
  Bill b={0};
  Blueprint form;
  if(personal_kit(k)) {
    if(!design || !design_recipe(design,&form)) return b;
  } else {
    if(!valid_kit(k)) return b;
    form=layout(k.shape,k.material);
  }
  for(int t=1;t<ITEMS;t++) if(form.cost[t]) {
    b.direct[t]=form.cost[t]*k.count;
    if(s.mode!=2) kit_need(&b,p,k,t,b.direct[t]);
  }
  for(int t=1;t<ITEMS;t++) {
    // A rounded batch may cover the whole shortfall. In that case
    // leave the unnecessary portion of the shared stock untouched.
    int spare=p->inv[t]+b.made[t]+b.take[t]-b.need[t];
    int stay=min(b.take[t],max(0,spare));
    b.take[t]-=stay;b.pulls-=stay;
    if(p->inv[t]+kit_delta(&b,t)>999) b.overflow=t;
    if(b.lack[t]>999-p->inv[t]) b.full=t;
  }
  return b;
}
// Ignore unrelated deposits, movement and the passage of time. If even
// one input, craft, output or withdrawal differs, require a fresh review.
static D kit_receipt(Kit k,const Bill *b) {
  D h=hash((D)kit_id(k));
  for(int t=1;t<ITEMS;t++) if(b->need[t])
    h=hash(h^(D)t^(D)b->take[t]<<6^(D)b->made[t]<<16)^hash((D)b->need[t]);
  for(int i=0;i<LEN(recipes);i++) if(b->batches[i]) h=hash(h^(D)i^((D)b->batches[i]<<8));
  return h ? h : 1;
}
static const char *kit_blocked(Player *p,Kit k,const Bill *b) {
  if(s.mode==2) return "CREATIVE   MATERIALS ARE FREE";
  if(!unlocked(k.shape)) return "UNLOCK THE PLAN FIRST";
  if(riding(p-s.p) || aloft(p-s.p)) return "RETURN TO THE ISLAND FIRST";
  if(b->full) return "L1 FEWER BUILDS OR USE SHARED STOCK";
  if(b->missing) return "GATHER THE MISSING SUPPLIES";
  if(b->overflow) return "FREE SOME SPACE IN YOUR PACK";
  if(!b->crafts && !b->pulls) return "ALL MATERIALS READY";
  if(b->pulls && !nearby(p,CHEST)) return "STAND BESIDE A VAULT";
  if(b->kiln && !nearby(p,OVEN)) return "STAND BESIDE AN IDLE OVEN";
  return NULL;
}
static bool prepare_kit(Player *p,Cmd c) {
  if(!valid_kit_cmd(c)) return false;
  Kit k=kit_from(c.item);
  Bill b=kit_bill(p,k,&c.design);
  if(c.surface!=kit_receipt(k,&b)) {
    msg(p,"STOCK CHANGED   CHECK THE LIST AGAIN");return false;
  }
  const char *why=kit_blocked(p,k,&b);
  if(why) {msg(p,why);return false;}
  // Check the complete transfer before mutating either store.
  for(int t=1;t<ITEMS;t++) {
    int n=p->inv[t]+kit_delta(&b,t);
    if(n<b.direct[t] || n>999 || b.take[t]<0 || b.take[t]>s.vault[t]) return false;
  }
  for(int t=1;t<ITEMS;t++) {
    p->inv[t]+=kit_delta(&b,t);
    s.vault[t]-=b.take[t];
  }
  p->score+=5*b.crafts;
  msg(p,"SUPPLIES READY   A TO EQUIP PLAN");
  dirty=true;
  return true;
}
