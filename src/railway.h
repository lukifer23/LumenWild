#pragma once
// The Lantern Line is a pair of linked circuits with a southern spur.
// Coordinates here are in the original 128-wide part of any island.
enum { LINE_X=70, LINE_Y=4, LINE_Z=36, LINE_BEAM=LINE_Y+4, LINE_GATES=3, ALL_MAIL=7,
       CART_STEP=1024, CART_CENTER=CART_STEP/2, CART_TOP=420, CART_CHARGE=42,
       CART_GRACE=26, CART_BELL=18, CART_WHISTLE=28, CART_GLOW=45,
       LINE_LIMIT=30*300, CART_SPIN=64 };
enum { POOLS, BELFRY, SMELTER };
static const float DRIVER_PITCH=-.13f;
typedef struct { int west,east,north,fork,gate[LINE_GATES]; } RailMap;
static RailMap line_map(D seed) {
  D a=hash(seed+2279),b=hash(seed+6581);
  RailMap r={.west=42+(int)(a%9),.east=85+(int)((a>>8)%6),
             .north=10+(int)((a>>16)%5),.fork=28+(int)((a>>24)%4)};
  for (int i=0;i<LINE_GATES;i++)
    r.gate[i]=(r.north+r.fork)/2+(int)((b>>(8*i))%3)-1;
  return r;
}
static int line_x(RailMap m,int i) { return i==POOLS ? m.west : i==SMELTER ? m.east : LINE_X; }
static bool line_point(RailMap m,int x,int z) {
  return x>=m.west && x<=m.east && z>=m.north &&
    ((z<=m.fork && (x==m.west || x==m.east || z==m.north || z==m.fork)) ||
     (x==LINE_X && z<=LINE_Z));
}
static int signal_at(RailMap m,int x,int z) {
  for(int i=0;i<LINE_GATES;i++) if (x==line_x(m,i) && z==m.gate[i]) return i;
  return -1;
}
static int line_rail(RailMap m,int x,int z) {
  if (x==LINE_X && z==LINE_Z) return BELL_STOP;
  if ((z==m.north || z==m.fork) && (x==(m.west+LINE_X)/2 || x==(m.east+LINE_X)/2))
    return SUN_RAIL;
  return RAIL;
}
static bool has_line(const State *t) { return t->railway.kind==LANTERN_LINE; }
static bool on_line(int x,int y,int z) {
  return y==LINE_Y && z<=LINE_Z && has_line(&s) && line_point(line_map(s.seed),x,z);
}
static const char *line_reservation(int x,int y,int z) {
  if (!has_line(&s) || z>41 || y<LINE_Y-1 || y>FLOOR_Y+1) return NULL;
  if (z>LINE_Z) {
    int h=LINE_Y+max(0,z-38);
    if(x==LINE_X && y>=h-1 && y<h+2) return "KEEP DEPOT STEPS CLEAR";
  } else if (y<LINE_Y+2 && line_point(line_map(s.seed),x,z)) return "LANTERN LINE   KEEP CLEAR";
  return NULL;
}
static const int railX[4]={0,1,0,-1},railZ[4]={-1,0,1,0};
// A curve enters at one edge midpoint and leaves at another. The
// control point is the tile center. Straight segments use the same
// coordinates, including after a reversal or a switch of map width.
static V cart_pos(const Cart *c) {
  float t=c->phase*(1.f/CART_STEP);
  float a=-.5f*(1-t)*(1-t),b=.5f*t*t;
  V q=paw_center(c->tie);
  q.x+=a*railX[c->enter]+b*railX[c->exit];
  q.z+=a*railZ[c->enter]+b*railZ[c->exit];
  return q;
}
// A no-reversal route across all three drops crosses the central
// section twice. The goals scale with that length on this seed.
static int mail_target(D seed,int rank) {
  RailMap m=line_map(seed);
  int blocks=2*(m.east-m.west+LINE_Z-m.north+m.fork-m.north);
  return rank==3 ? blocks*3+132 : rank==2 ? blocks*4+150 : LINE_LIMIT;
}
static int line_rating(D ticks,D seed) {
  return !ticks ? 0 : ticks<=(D)mail_target(seed,3) ? 3 : ticks<=(D)mail_target(seed,2) ? 2 : 1;
}
static bool valid_railway(const State *t) {
  const Railway *r=&t->railway;
  static const Railway empty;
  static const Cart off;
  static const RailLog none;
  if(!r->kind) return !memcmp(r,&empty,sizeof empty);
  if(r->kind>LANTERN_LINE) return false;
  for(int i=0;i<N;i++) {
    const Cart *c=r->cart+i;
    const RailLog *h=r->log+i;
    const Player *p=t->p+i;
    if(!has_line(t) && memcmp(h,&none,sizeof none)) return false;
    if (h->best>LINE_LIMIT || !!h->best!=!!h->trips || h->medals>3 || h->medals!=line_rating(h->best,t->seed) ||
        !!h->medals!=!!h->trips || h->dispatches>ALL_MAIL ||
        (h->trips && h->dispatches!=ALL_MAIL)) return false;
    if(!c->tie) {
      if(memcmp(c,&off,sizeof off)) return false;
      continue;
    }
    if(c->clock && ((c->tie>>16)!=LINE_Y ||
       !line_point(line_map(t->seed),c->tie&255,(c->tie>>8)&255))) return false;
    if (!paw_inside(c->tie,side_of(t)) || c->clock>LINE_LIMIT ||
        (c->clock && !has_line(t)) || (!c->clock && c->mail) || c->mail>ALL_MAIL || (c->mail&~h->dispatches) ||
        c->phase>CART_STEP || c->speed>CART_TOP || c->enter>3 || c->exit>3 ||
        ((c->enter+2)&3)==c->exit || c->turn>3 || c->cruise>1 ||
        c->charge>CART_CHARGE || c->look>CART_GRACE || c->stuck>3 ||
        c->bell>CART_BELL || c->whistle>CART_WHISTLE || c->spin>=CART_SPIN || c->flash>CART_GLOW ||
        p->fly || !p->hp || (t->hunt.party&(1<<i)) || t->far.sailing[i] || t->anglers[i].timer || t->cloud.run[i].isle ||
        p->vy || p->pos.y!=(float)(c->tie>>16) || dist(p->pos,cart_pos(c))>.001f) return false;
  }
  return true;
}
static int tie_index(D tie,int side) {
  return (tie&255)+((tie>>8)&255)*side+((tie>>16)-1)*side*side;
}
// During a guest update, examine the final value without touching the
// world. Multiple edits to the same cell apply in wire order.
typedef struct {
  const U *blocks;
  const D *index;
  const U *edits;
  int count;
} BlockRead;
static int final_block(BlockRead map,int k) {
  for(int i=map.count-1;i>=0;i--) if(map.index[i]==(D)k) return map.edits[5*i+4];
  return map.blocks[k];
}
// A moving carriage can straddle a tile edge or clip the inside corner
// of a bend. Use the same exclusive faces in play, saves and co-op.
static bool cart_clear(V q,int w,BlockRead map) {
  float r=cartBody.radius;
  if(q.x<r || q.z<r || q.x+r>w || q.z+r>w || q.y<0 || q.y+cartBody.high>H) return false;
  int x1=last_cell(q.x+r),z1=last_cell(q.z+r),y1=last_cell(q.y+cartBody.high);
  for(int y=(int)q.y;y<=y1;y++) for(int z=(int)(q.z-r);z<=z1;z++)
    for(int x=(int)(q.x-r);x<=x1;x++) {
      int m=final_block(map,x+(z+y*w)*w);
      if(solid(m) || m==SEA) return false;
    }
  return true;
}
static bool valid_carriages(const State *t,BlockRead map) {
  int w=side_of(t);
  for(int i=0;i<N;i++) {
    D tie=t->railway.cart[i].tie;
    if(tie && (!paw_inside(tie,w) || !rail(final_block(map,tie_index(tie,w))) ||
        !cart_clear(t->p[i].pos,w,map))) return false;
  }
  return true;
}
// Check complete saves separately from state-only updates. This code
// runs on slot previews too, so never consult the active map here.
static bool valid_line_blocks(const State *t,const U *blocks) {
  if(!t->railway.kind) return true;
  int w=side_of(t),plane=w*w;
  if(!valid_carriages(t,(BlockRead){.blocks=blocks})) return false;
  if(has_line(t)) {
    RailMap m=line_map(t->seed);
    for(int z=m.north;z<=LINE_Z;z++) for(int x=m.west;x<=m.east;x++) if(line_point(m,x,z)) {
      int k=x+z*w+(LINE_Y-1)*plane;
      if(blocks[k]!=line_rail(m,x,z) || blocks[k+plane] || blocks[k+2*plane]) return false;
    }
    for(int z=LINE_Z+1;z<=41;z++) {
      int k=LINE_X+z*w+(LINE_Y-1+max(0,z-38))*plane;
      if(blocks[k]!=TILES || blocks[k+plane] || blocks[k+2*plane]) return false;
    }
  }
  return true;
}
