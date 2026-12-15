#pragma once
// A resident gives one quoted exchange at a time. All costs and capacity
// checks use the authoritative pack, including when two guests act together.
static const char *resident(int i) {
  if (s.crit[i].kind==TRADER) return "PIP";
  return s.crit[i].kind==FARMER ? (i<8 ? "MOSS" : "IVY") : (i<8 ? "SOL" : "KIO");
}
// Conversation reaches across the low altar at spawn. Only Y and the
// resulting quote use this reach. Tools, feeding, and quick trades stay
// at arm's length. Recheck terrain and crew between opening and accepting.
static int speaker_in_view(Player *p,Hit h,int id) {
  const float reach=5.25f;
  float stop=clip_players(id,eyes(p),dir(p),reach);
  int j=in_sight(p,h,stop);
  if(j<0 || s.crit[j].kind<TRADER || s.crit[j].kind==MOTH) return -1;
  return j;
}
static int resident_contact(Player *p,Hit h) { return speaker_in_view(p,h,p-s.p); }
typedef struct { int pay, cost, product, count; } Trade;
static Trade quote(int role,int item) {
  if (role==FARMER) {
    if (item==FRUIT) return (Trade){FRUIT,2,BOARD,5};
    return (Trade){BUSH,1,BEAN,6};
  }
  if (role==BAKER) {
    if (item==FOOD) return (Trade){FOOD,3,COPPER,2};
    return (Trade){ROCK,2,BRICK,3};
  }
  if (item==STAR && glow_rank()==2)
    return (Trade){STAR,1,FOOD,4};
  if (item==BUSH) return (Trade){BUSH,2,SAND,3};
  if (item==ROCK) return (Trade){ROCK,3,COPPER,1};
  if (item==FRUIT) return (Trade){FRUIT,2,WOOL,1};
  return (Trade){0};
}
typedef struct {
  int role;
  const char *name;
  Trade deal;
} Project;
static const Project projects[] = {
  {FARMER,"REPAIR THE CANAL",{BLOCK,4,FRUIT,6}},
  {BAKER,"GLAZE THE BAKERY",{GLASS,3,WOOL,2}},
  {FARMER,"FEED THE HARVEST CREW",{FOOD,2,LAMP,5}},
  {BAKER,"LIGHT THE NIGHT MARKET",{TILES,8,COPPER,4}}
};
static int town_id(const Mob *m) { return m-s.crit>=8; }
static const Project *request(const Mob *m) {
  if (m->kind<=TRADER) return NULL;
  int stage=s.trust[town_id(m)];
  return stage<LEN(projects) && projects[stage].role==m->kind ? &projects[stage] : NULL;
}
static bool market_hours(void);
static bool night_market(int town) {
  return s.trust[town]==LEN(projects) && sun()<.36f && !showers();
}
static Trade offer(const Mob *m,int item) {
  const Project *job=request(m);
  if (job && item==job->deal.pay) return job->deal;
  if (m->kind>TRADER && night_market(town_id(m))) {
    if (m->kind==FARMER && item!=BUSH && item!=FRUIT)
      return (Trade){TILES,2,WOOL,2};
    if (m->kind==BAKER && item!=ROCK && item!=FOOD)
      return (Trade){GLASS,1,LAMP,2};
  }
  if (m==s.crit+8 && m->kind==FARMER && item==LEAF)
    return (Trade){LEAF,4,LOG,2};
  if (m==s.crit+9 && m->kind==BAKER && item==SAND)
    return (Trade){SAND,3,GLASS,4};
  if (market_hours()) {
    if (m->kind==FARMER && item==LOG)
      return (Trade){LOG,3,WOOL,2};
    if (m->kind==BAKER && item==BRICK)
      return (Trade){BRICK,4,COPPER,2};
  }
  Trade t=quote(m->kind,item);
  if (m->kind>TRADER && s.trust[town_id(m)]>=FRIENDS) {
    if (t.pay==BUSH) return (Trade){BUSH,1,BEAN,9};
    if (t.pay==FOOD) return (Trade){FOOD,3,COPPER,3};
  }
  return t;
}
static bool market_hours(void) {
  D time=solar_tick()%DAY;
  return time>=2100 && time<2900 && !showers();
}
static void exchange(Player *p,Mob *m,int item) {
  const Project *job=request(m);
  Trade t=offer(m,item);
  if (!t.pay || item!=t.pay) msg(p,"Y TALK TO SEE ALL TRADES");
  else if (p->inv[t.pay]<t.cost) {
    char note[44];
    snprintf(note,sizeof note,"%s NEEDS %d %s",resident(m-s.crit),t.cost,names[t.pay]);
    msg(p,note);
  }
  else if (p->inv[t.product]+t.count>999) msg(p,"PACK FULL");
  else {
    if (s.mode!=2) p->inv[t.pay]-=t.cost;
    give(p,t.product,t.count);
    m->wait=45;
    if (job && item==job->deal.pay) {
      int town=town_id(m);
      int rank=++s.trust[town];
      milestone=true;
      char news[44];
      snprintf(news,sizeof news,"%s  %s  %d/%d",town ? "EAST" : "WEST",
               rank==FRIENDS ? "FRIENDS" : job->name,rank,LEN(projects));
      allmsg(news);
      msg(p,rank==1 ? "GARDEN   2X GROWTH   START THEN L1" :
            rank==2 ? "GLAZED OVEN   Y COOK   L2 THREE PIES" :
            rank==FRIENDS ? "FRIENDS - LODGE AND OVEN MOSAIC" :
            "NIGHT MARKET - RETURN AFTER DARK");
      return;
    }
    char note[44];
    snprintf(note,sizeof note,"RECEIVED %d %s",t.count,names[t.product]);
    msg(p,note);
  }
}
// Confirm the exact displayed payment and reward against the current
// offer on the host. A market closing or a second buyer cannot silently
// substitute another deal for the same item.
static int deal_id(int id,Trade t) {
  return id | t.pay<<5 | t.cost<<11 | t.product<<15 | t.count<<21;
}
static void barter(Player *p,int code) {
  int id=code&31,pay=(code>>5)&63;
  if (id>=M || !pay || pay>=ITEMS || s.crit[id].kind<TRADER || s.crit[id].kind==MOTH) return;
  Mob *m=s.crit+id;
  if (resident_contact(p,aim(p))!=id) { msg(p,"MOVE CLOSER AND FACE THE TRADER"); return; }
  Trade t=offer(m,pay);
  if (t.pay!=pay || deal_id(id,t)!=code) { msg(p,"OFFER CHANGED - CHECK THE LIST"); return; }
  if (p->inv[pay]<t.cost) { msg(p,"NOT ENOUGH IN YOUR PACK"); return; }
  exchange(p,m,pay);
}
#include "townwork.h"
static void bake(Player *p,int k) {
  if (nc==LEN(changes)) return;
  if (world[k]==READY) {
    int count=pie_yield(k);
    if (!room_for_pies(p,count) || !change(k,OVEN)) return;
    give(p,FOOD,count);
    msg(p,count==3 ? "GLAZED OVEN   THREE TRAIL PIES" : "BAKED TWO TRAIL PIES");
  } else if (world[k]!=OVEN) msg(p,"PIES STILL BAKING");
  else if (s.mode!=2 && (!p->inv[BOARD] || !p->inv[FRUIT]))
    msg(p,"NEED 1 SUNFRUIT AND 1 PLANK");
  else {
    if (!change(k,BAKING)) return;
    if (s.mode!=2) { p->inv[BOARD]--; p->inv[FRUIT]--; }
    msg(p,pie_yield(k)==3 ? "GLAZED OVEN   BAKING THREE PIES" : "BAKING - RETURN WHEN GOLD");
  }
}
static bool watered(int k) {
  int x=k%W,z=k/W%W,y=k/(W*W)-1;
  return at(x-1,y,z)==SEA || at(x+1,y,z)==SEA ||
         at(x,y,z-1)==SEA || at(x,y,z+1)==SEA;
}
// Open-air fruit gets an extra yield from daylight visitors. Any
// leaf-capped plank within two tiles works, including hand-built ones.
static bool bee_garden(int k) {
  if (sun()<.36f || storm() || !watered(k) || !outdoors(k)) return false;
  int x=k%W,z=k/W%W,y=k/(W*W);
  for(int dz=-2;dz<=2;dz++) for(int dx=-2;dx<=2;dx++) {
    int a=x+dx,b=z+dz;
    if (abs(dx)+abs(dz)>2 || !inside(a,y+1,b)) continue;
    if (skyline[a+b*W]==y+2 && at(a,y+1,b)==LEAF && at(a,y,b)==BOARD) return true;
  }
  return false;
}
static void grow(int k) {
  if (nc==LEN(changes)) return;
  int x=k%W,y=k/(W*W),z=k/W%W;
  if (world[k]==BLOOM) {
    if (occupied_by(x,y,z)) return;
    change(k,FRUIT);
  } else if (world[k]==SPROUT) change(k,BLOOM);
}
// Slice the world into 180 bands. Oven stages last one sweep. Crops are
// checked every other sweep, or every sweep in a pumped garden.
static void tend_world(void) {
  int band=(SZ+179)/180, start=(s.tick%180)*band;
  for(int k=start;k<min(SZ,start+band) && nc<LEN(changes);k++) {
    int a=world[k];
    if (a==BAKING || a==BROWNING) change(k,a+1);
    if ((a==CANE || a==BUD) && (s.tick/180)%3==0) change(k,a+1);
    if ((a==SPROUT || a==BLOOM) && ((s.tick/180)%2==0 || fast_crop(k)) &&
        (watered(k) || (showers() && outdoors(k)) || rnd()%3==0))
      grow(k);
  }
}
// Replan on the current terrain so edits and reloaded saves need no cached path.
// Search only the five columns around this cottage, from porch to garden.
static bool worker_tile(int x,int z) {
  return solid(at(x,17,z)) && !door(at(x,17,z)) &&
         (at(x,18,z)==AIR || open_door(at(x,18,z))) &&
         (at(x,19,z)==AIR || open_door(at(x,19,z)));
}
static void walk_lane(Mob *m,int lane,int dest) {
  enum { WIDTH=5, ROWS=10, SIZE=WIDTH*ROWS };
  int x=fl(m->pos.x),z=fl(m->pos.z),left=lane-2;
  if (x<left || x>=left+WIDTH || z<62 || z>=62+ROWS) return;
  int start=(z-62)*WIDTH+x-left,end=(dest-62)*WIDTH+2;
  int parent[SIZE]={0},queue[SIZE]={start};
  parent[start]=start+1;
  for (int i=0,n=1;i<n && !parent[end];i++) {
    int cell=queue[i],col=cell%WIDTH,row=cell/WIDTH;
    const int offset[]={-WIDTH,WIDTH,-1,1};
    for (int j=0;j<4;j++) {
      int k=cell+offset[j];
      if ((unsigned)k>=SIZE || parent[k] ||
          (k/WIDTH!=row && k%WIDTH!=col)) continue;
      int u=left+k%WIDTH,vz=62+k/WIDTH;
      if (!worker_tile(u,vz)) continue;
      // A stopped grazer can occupy the direct lane for several seconds.
      // Route around its actual body and wait if no safe path remains.
      V tile=v(u+.5f,m->pos.y,vz+.5f);
      if (actor_collision(tile,body(m),NULL,m)) continue;
      parent[k]=cell+1;
      queue[n++]=k;
    }
  }
  if (!parent[end]) return;
  int next=end;
  while (next!=start && parent[next]!=start+1) next=parent[next]-1;
  // Reach the lane centre before turning to keep shoulders clear of corners.
  float dx=x+.5f-m->pos.x,dz=z+.5f-m->pos.z;
  if (next%WIDTH!=start%WIDTH)
    dx=fabsf(dz)<.001f ? dx+next-start : 0;
  if (next/WIDTH!=start/WIDTH)
    dz=fabsf(dx)<.001f ? dz+(next-start)/WIDTH : 0;
  V q=add(m->pos,v(limit(dx,-.043f,.043f),0,limit(dz,-.043f,.043f)));
  if (mob_blocked(m,q)) return;
  for (int i=-1;i<=1;i+=2) for (int j=-1;j<=1;j+=2)
    if (!worker_tile(fl(q.x+i*body(m).radius),fl(q.z+j*body(m).radius))) return;
  m->a=atan2f(dx,-dz);
  m->pos=q;
}
static void workday(Mob *m,int id,Player *p,float distance) {
  int lane=lane_x(id);
  bool farmer=m->kind==FARMER;
  bool fair=night_market(id>=8);
  bool home=!fair && (showers() || sun()<.36f);
  int bed=65+(s.tick/180)%6;
  bool market=market_hours() || fair;
  float dest=home ? 62.5f : market ? 64.5f : farmer ? bed+.5f : 66.5f;
  float dz=dest-m->pos.z;
  if (distance<2.6f || m->wait>0) {
    m->a=atan2f(p->pos.x-m->pos.x,m->pos.z-p->pos.z);
    return;
  }
  if (fabsf(dz)>.001f || fabsf(m->pos.x-lane-.5f)>.001f) {
    walk_lane(m,lane,fl(dest));
  } else {
    if (market) { m->a=farmer ? PI*.5f : -PI*.5f; return; }
    m->a=home ? PI : -PI*.5f;
    if (!home && farmer && s.tick%90==0)
      grow(idx(lane-1,18,bed));
    if (!home && !farmer && s.tick%90==0) {
      int k=idx(lane-1,18,66);
      if (world[k]==BAKING || world[k]==BROWNING) change(k,world[k]+1);
    }
  }
}
