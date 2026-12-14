#pragma once
// Use the same cell list in the renderer and the authoritative simulation.
enum { SINGLE, ROW, WALL, DECK, STAIRS, GABLE, ENTRY, LIBRARY, KILN, ARCH, BRIDGE, CLOCKWORK, CHIMES, GARDEN, BAKEHOUSE, INN, PAVILION, GREENHOUSE, ARBOR };
enum { SHAPE_SHIFT = 8, SHAPE_MASK = 31 << SHAPE_SHIFT };
typedef struct {
  int cells[PLAN_CELLS], n, item, shape;
  U blocks[PLAN_CELLS];
  const char *error;
} Plan;
static bool construction(int item) {
  switch (item) {
  case DIRT: case GRASS: case ROCK: case LOG: case LEAF: case SAND:
  case SNOW: case ICE: case BOARD: case BLOCK: case GLASS: case BRICK:
  case JADE: case CHAR: case TILES:
    return true;
  default:
    return false;
  }
}
static bool intersects_player(V pos, int x, int y, int z) {
  return in_cell(pos,person,x,y,z);
}
static const char *occupied_by(int x,int y,int z) {
  for (int j=0;j<N;j++)
    if (present_player(j) && intersects_player(s.p[j].pos,x,y,z))
      return "PLAYER IN THE WAY";
  for (int j=0;j<M;j++) {
    Mob *m=&s.crit[j];
    if (!visible_mob(m) || !in_cell(m->pos,body(m),x,y,z)) continue;
    return m->kind==MOTH ? "MOTH IN THE WAY" : fern(j) ? "FERN IN THE WAY" :
           m->kind==1 ? "GRAZER IN THE WAY" : m->kind==2 ? "WISP IN THE WAY" : "TRADER IN THE WAY";
  }
  return NULL;
}
// A single layout supplies the preview, bill of materials and server edits.
// Positions are relative to the middle of the near edge, looking forward.
typedef struct {
  int n;
  U cost[ITEMS];
  struct { int x,y,z,block; } parts[PLAN_CELLS];
} Blueprint;
static void component(Blueprint *b,int x,int y,int z,int block) {
  int i=b->n++;
  b->parts[i].x=x;
  b->parts[i].y=y;
  b->parts[i].z=z;
  b->parts[i].block=block;
  if (block!=SEA) b->cost[block==OVEN ? BRICK : bramble(block) ? BUSH : block==TRELLIS ? BOARD : block]++;
}
static Blueprint blueprint(int shape) {
  Blueprint b={0};
  if (shape==PAVILION || shape==GREENHOUSE || shape==ARBOR) {
    bool glass=shape==GREENHOUSE;
    int roof=glass ? 3 : 2;
    for (int x=-1;x<=1;x++) for (int z=0;z<=2;z++) {
      if (x && z!=1)
        for (int y=0;y<roof;y++) component(&b,x,y,z,shape==ARBOR ? TRELLIS : BOARD);
      int tile=shape==ARBOR ? (!x && z==1 ? LAMP : TRELLIS) :
               glass ? GLASS : x && z==1 ? LAMP : TILES;
      component(&b,x,roof,z,tile);
      if (shape==ARBOR && x && z==1) component(&b,x,0,z,CANE);
    }
    if (glass) {
      component(&b,0,0,1,SEA);
      for (int x=-1;x<=1;x+=2) component(&b,x,0,1,DIRT);
    }
  } else if (shape==GARDEN) {
    for (int x=-1;x<=1;x++) for (int z=0;z<=2;z++)
      component(&b,x,0,z,x && z!=1 ? BLOCK : x || z!=1 ? DIRT : SEA);
  } else {
    for (int x=-1;x<=1;x++) for (int z=0;z<=2;z++) {
      if (x && z!=1) {
        component(&b,x,0,z,BOARD);
        component(&b,x,1,z,BOARD);
        if (shape==INN) component(&b,x,2,z,BOARD);
      }
      component(&b,x,shape==INN ? 3 : 2,z,shape==BAKEHOUSE ? GLASS : x && z==1 ? LAMP : BOARD);
    }
    if (shape==BAKEHOUSE) component(&b,0,0,2,OVEN);
    else {
      component(&b,-1,0,1,BED);
      component(&b,1,0,1,CHEST);
    }
  }
  return b;
}
static bool unlocked(int shape) {
  return shape<GARDEN || shape>INN || s.mode==2 || max(s.trust[0],s.trust[1])>=shape-GARDEN+1;
}
static int lead_item(int shape) { return shape==GARDEN ? DIRT : BOARD; }
static Plan plan_site(Player *p,Hit h,int shape) {
  Plan plan={.item=lead_item(shape),.shape=shape};
  if (!unlocked(shape)) { plan.error="COMPLETE VILLAGE REQUESTS"; return plan; }
  if (p->belt[p->slot]!=plan.item) {
    plan.error=shape==GARDEN ? "SELECT EARTH" : "SELECT PLANKS";
    return plan;
  }
  if (h.prev!=h.k+W*W) { plan.error="AIM AT GROUND"; return plan; }
  int cx=h.prev%W,cy=h.prev/(W*W),cz=h.prev/W%W;
  bool south=fabsf(cosf(p->yaw))>=fabsf(sinf(p->yaw));
  int sign=(south ? -cosf(p->yaw) : sinf(p->yaw))<0 ? -1 : 1;
  int dx=south ? 0 : sign,dz=south ? sign : 0;
  int high=shape==GARDEN ? 1 : (shape==INN || shape==GREENHOUSE) ? 3 : 2;
  // Require a level lot, including the empty space inside the building.
  for (int i=-1;i<=1;i++) for (int j=0;j<=2;j++) {
    int x=cx+j*dx-i*dz,z=cz+j*dz+i*dx;
    if (!inside(x,cy,z) || cy<1 || cy+high>=H-2) {
      plan.error="OUTSIDE BUILD AREA";
      return plan;
    }
    int floor=at(x,cy-1,z);
    if (!solid(floor) || door(floor)) plan.error="NEED LEVEL GROUND";
    for (int y=cy;y<=cy+high;y++) {
      if (at(x,y,z)!=AIR) plan.error="CLEAR THE SITE";
      const char *reason=occupied_by(x,y,z);
      if (reason) plan.error=reason;
    }
  }
  Blueprint b=blueprint(shape);
  for (int i=0;i<b.n;i++) {
    int across=b.parts[i].x,forward=b.parts[i].z;
    plan.cells[i]=idx(cx+forward*dx-across*dz,cy+b.parts[i].y,cz+forward*dz+across*dx);
    plan.blocks[i]=b.parts[i].block;
  }
  plan.n=b.n;
  if (s.mode!=2 && !plan.error)
    for (int i=1;i<ITEMS;i++)
      if (p->inv[i]<b.cost[i]) { plan.error="CHECK MATERIALS IN PLANS"; break; }
  return plan;
}
static Plan plan_build(Player *p, Hit h, int pattern) {
  int a = p->belt[p->slot];
  Plan plan = {.item = a == BEAN ? SPROUT : a,
               .shape = construction(a) ? pattern : SINGLE};
  if (h.prev < 0 || h.k < 0 || a == BUSH || !(placeable(a) || a == BEAN))
    return plan;
  int face = world[h.k];
  if (rune(face) || face==PARCEL || (face>=CLOCK_BLOCK && face<=RIPE) || oven(face) || door(face) || face == SHELF || face == BED || face == HEART || face == RELIC || face == FRUIT)
    return plan;
  int cx = h.prev % W, cy = h.prev / (W*W), cz = h.prev / W % W;
  // On a vertical surface, follow the wall. On a floor, span across the view.
  bool alongX = h.side == 2 || (h.side == 1 && fabsf(cosf(p->yaw)) >= fabsf(sinf(p->yaw)));
  int shape=plan.shape;
  if (shape>=GARDEN && shape<=ARBOR) return plan_site(p,h,shape);
  if (shape>CHIMES) { plan.error="UNKNOWN PATTERN"; return plan; }
  if (shape==KILN && a!=BRICK) plan.error="SELECT BRICK";
  if (shape==ENTRY || shape==LIBRARY || shape==CLOCKWORK || shape==CHIMES) {
    if (a!=BOARD) plan.error="SELECT PLANKS";
    if (shape==ENTRY && (cy<1 || !solid(at(cx,cy-1,cz)) || door(at(cx,cy-1,cz))))
      plan.error="DOOR NEEDS SOLID GROUND";
  }
  int half=shape==GABLE || shape==ARCH ? 2 : shape==BRIDGE ? 1 : (shape==ROW || shape==WALL || shape==DECK);
  int height=shape==ARCH ? 3 : shape==BRIDGE ? 1 : shape==STAIRS ? 2 : (shape==WALL || shape==ENTRY);
  int length=shape==GABLE || shape==BRIDGE ? 4 : shape==STAIRS ? 2 : shape==DECK;
  if (shape==GABLE || shape==STAIRS || shape==BRIDGE)
    alongX=fabsf(cosf(p->yaw))>=fabsf(sinf(p->yaw));
  int sign=(alongX ? -cosf(p->yaw) : sinf(p->yaw))<0 ? -1 : 1;
  for (int up=0;up<=height;up++)
    for (int across=-half;across<=half;across++)
      for (int step=shape==DECK ? -1 : shape==STAIRS ? up : 0;step<=length;step++) {
        if (shape==ARCH && up<3 && abs(across)<2 && !(up==2 && abs(across)==1)) continue;
        if (shape==BRIDGE && up && !across) continue;
        int forward=step*sign;
        int x=cx+(alongX ? across : forward), z=cz+(alongX ? forward : across);
        int y=cy+up+(shape==GABLE ? 2-abs(2-step) : 0);
        if (!inside(x,y,z) || y < 1 || y >= H - 2) {
          plan.error = "OUTSIDE BUILD AREA";
          continue;
        }
        if (training && y>RING_Y+2) { plan.error="COVER LIMIT 3 HIGH"; continue; }
        int k = idx(x,y,z);
        plan.cells[plan.n++] = k;
        // Water is static. Filling this well before its dive would make
        // it impossible to ring the bell, even after mining the fill.
        if (world[k]==SEA && abs(x-px[PEARL])<=2 && abs(z-pz[PEARL]-6)<=2 &&
            y>=s.court[PEARL]-6 && y<s.court[PEARL] && locked_court(PEARL))
          plan.error="RING THE DIVE BELL FIRST";
        if (world[k] != AIR && world[k] != SEA)
          plan.error = "SPACE OCCUPIED";
        if (!solid(plan.item))
          continue;
        const char *reason=occupied_by(x,y,z);
        if (reason) plan.error=reason;
      }
  if (a == BEAN && ((face != GRASS && face != DIRT) || h.prev != h.k + W * W))
    plan.error = "PLANT ON EARTH OR MEADOW";
  if (!plan.error && s.mode != 2 && p->inv[a] < plan.n)
    plan.error = "NOT ENOUGH IN PACK";
  return plan;
}
