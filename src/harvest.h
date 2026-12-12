#pragma once
// A resident gives one quoted exchange at a time. All costs and capacity
// checks use the authoritative pack, including when two guests act together.
typedef struct { int pay, cost, product, count; const char *label; } Trade;
static Trade quote(int role,int item) {
  if (role==FARMER) {
    if (item==FRUIT) return (Trade){FRUIT,2,BOARD,5,"MOSS  2 SUNFRUIT FOR 5 PLANKS"};
    return (Trade){BUSH,1,BEAN,6,"MOSS  1 BERRY FOR 6 SEEDS"};
  }
  if (role==BAKER) {
    if (item==FOOD) return (Trade){FOOD,3,COPPER,2,"SOL  3 PIES FOR 2 COPPER"};
    return (Trade){ROCK,2,BRICK,3,"SOL  2 STONE FOR 3 BRICKS"};
  }
  if (item==STAR && glow_rank()==2)
    return (Trade){STAR,1,FOOD,4,"PIP  1 SUNSTONE FOR 4 PIES"};
  if (item==BUSH) return (Trade){BUSH,2,SAND,3,"PIP  2 BERRIES FOR 3 SAND"};
  if (item==ROCK) return (Trade){ROCK,3,COPPER,1,"PIP  3 STONE FOR 1 COPPER"};
  if (item==FRUIT) return (Trade){FRUIT,2,WOOL,1,"PIP  2 SUNFRUIT FOR 1 FLEECE"};
  if (glowdeep()) return (Trade){0,0,0,0,glow_rank()==2 ?
    "PIP - BRING SUNSTONE FOR PIES" : "PIP - FEED MOTHS AT CAVE 68 58"};
  return (Trade){0,0,0,0,"PIP - OFFER BERRIES STONE OR SUNFRUIT"};
}
typedef struct {
  int role;
  const char *name;
  Trade deal;
} Project;
static const Project projects[] = {
  {FARMER,"REPAIR THE CANAL",{BLOCK,4,FRUIT,6,"MOSS  4 CUT STONE FOR 6 SUNFRUIT"}},
  {BAKER,"GLAZE THE BAKERY",{GLASS,3,WOOL,2,"SOL  3 GLASS FOR 2 FLEECE"}},
  {FARMER,"FEED THE HARVEST CREW",{FOOD,2,LAMP,5,"MOSS  2 PIES FOR 5 LANTERNS"}},
  {BAKER,"LIGHT THE NIGHT MARKET",{TILES,8,COPPER,4,"SOL  8 MOSAIC FOR 4 COPPER"}}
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
      return (Trade){TILES,2,WOOL,2,"MOSS  2 MOSAIC FOR 2 FLEECE"};
    if (m->kind==BAKER && item!=ROCK && item!=FOOD)
      return (Trade){GLASS,1,LAMP,2,"SOL  1 GLASS FOR 2 LANTERNS"};
  }
  if (market_hours()) {
    if (m->kind==FARMER && item==LOG)
      return (Trade){LOG,3,WOOL,2,"MOSS  3 CEDAR FOR 2 FLEECE"};
    if (m->kind==BAKER && item==BRICK)
      return (Trade){BRICK,4,COPPER,2,"SOL  4 BRICKS FOR 2 COPPER"};
  }
  Trade t=quote(m->kind,item);
  if (m->kind>TRADER && s.trust[town_id(m)]>=FRIENDS) {
    if (t.pay==BUSH) return (Trade){BUSH,1,BEAN,9,"FRIEND  1 BERRY FOR 9 SEEDS"};
    if (t.pay==FOOD) return (Trade){FOOD,3,COPPER,3,"FRIEND  3 PIES FOR 3 COPPER"};
  }
  return t;
}
static bool market_hours(void) {
  D time=s.tick%DAY;
  return time>=2100 && time<2900 && !showers();
}
static void exchange(Player *p,Mob *m,int item) {
  const Project *job=request(m);
  Trade t=offer(m,item);
  if (!t.pay || item!=t.pay || p->inv[t.pay]<t.cost) msg(p,t.label);
  else if (p->inv[t.product]+t.count>999) msg(p,"PACK FULL");
  else {
    if (s.mode!=2) p->inv[t.pay]-=t.cost;
    give(p,t.product,t.count);
    m->wait=45;
    if (job && item==job->deal.pay) {
      int town=town_id(m);
      int rank=++s.trust[town];
      char news[44];
      snprintf(news,sizeof news,"%s  %s  %d/%d",town ? "EAST" : "WEST",
               rank==FRIENDS ? "FRIENDS" : job->name,rank,LEN(projects));
      allmsg(news);
      msg(p,rank==1 ? "GARDEN PLAN - PAUSE THEN L1" :
            rank==2 ? "BAKEHOUSE PLAN - PAUSE THEN L1" :
            rank==FRIENDS ? "FRIENDS - LODGE AND OVEN MOSAIC" :
            "NIGHT MARKET - RETURN AFTER DARK");
      return;
    }
    char note[44];
    snprintf(note,sizeof note,"RECEIVED %d %s",t.count,names[t.product]);
    msg(p,note);
  }
}
static void bake(Player *p,int k) {
  if (nc==LEN(changes)) return;
  if (world[k]==READY) {
    if (p->inv[FOOD]>997) { msg(p,"NEED ROOM FOR TWO PIES"); return; }
    change(k,OVEN);
    give(p,FOOD,2);
    msg(p,"BAKED TWO TRAIL PIES");
  } else if (world[k]!=OVEN) msg(p,"PIES STILL BAKING");
  else if (s.mode!=2 && (!p->inv[BOARD] || !p->inv[FRUIT]))
    msg(p,"NEED 1 SUNFRUIT AND 1 PLANK");
  else {
    if (s.mode!=2) { p->inv[BOARD]--; p->inv[FRUIT]--; }
    change(k,BAKING);
    msg(p,"BAKING - RETURN WHEN GOLD");
  }
}
static bool watered(int k) {
  int x=k%W,z=k/W%W,y=k/(W*W)-1;
  return at(x-1,y,z)==SEA || at(x+1,y,z)==SEA ||
         at(x,y,z-1)==SEA || at(x,y,z+1)==SEA;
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
// checked every other sweep, with each phase encoded in the world save.
static void tend_world(void) {
  int band=(SZ+179)/180, start=(s.tick%180)*band;
  for(int k=start;k<min(SZ,start+band) && nc<LEN(changes);k++) {
    int a=world[k];
    if (a==BAKING || a==BROWNING) change(k,a+1);
    if ((a==CANE || a==BUD) && (s.tick/180)%3==0) change(k,a+1);
    if ((a==SPROUT || a==BLOOM) && (s.tick/180)%2==0 &&
        (watered(k) || (showers() && outdoors(k)) || rnd()%3==0))
      grow(k);
  }
}
// Replan on the current terrain so edits and reloaded saves need no cached path.
// Search only the five columns around this cottage, from porch to garden.
static bool worker_tile(int x,int z) {
  return solid(at(x,17,z)) && !door(at(x,17,z)) &&
         at(x,18,z)==AIR && at(x,19,z)==AIR;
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
      if (!worker_tile(left+k%WIDTH,62+k/WIDTH)) continue;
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
  if (blocked(q)) return;
  for (int i=-1;i<=1;i+=2) for (int j=-1;j<=1;j+=2)
    if (!worker_tile(fl(q.x+i*.28f),fl(q.z+j*.28f))) return;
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
