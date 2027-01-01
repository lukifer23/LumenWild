#pragma once
// Saved plans contain geometry only. Terrain positions, crop maturity,
// cooking, switch state, stock and player identity stay in the world.
enum { DESIGN_VOLUME=DESIGN_SIDE*DESIGN_SIDE*DESIGN_SIDE };
static bool building_part(int a) {
  return track_block(a) || projector(a) || prism(a) || a==SENSOR || rail(a) || (placeable(a) && a!=BUSH) || a==SPROUT || a==DOOR || a==DOOR_TOP ||
         a==SHELF || a==OVEN || a==CLOCK_BLOCK || a==MUSIC_BOX || a==CANE || a==TRELLIS;
}
static int tile_offset(int x,int y,int z) { return x+8*z+64*y; }
// Validate the canonical, tight box at every trust boundary, including
// independently on the host. Duplicate cells must never earn two refunds.
static bool design_recipe(const Design *d,Blueprint *b) {
  if (!d->n || d->n>PLAN_CELLS || d->width>8 || d->height>8 || d->length>8) return false;
  int last=-1,edges=0;
  U cells[DESIGN_VOLUME]={0};
  *b=(Blueprint){0};
  for(int i=0;i<d->n;i++) {
    int k=d->blocks[i]&511,a=d->blocks[i]>>9;
    int x=k%8,z=k/8%8,y=k/64;
    if (k<=last || x>=d->width || y>=d->height || z>=d->length || !building_part(a)) return false;
    last=k;
    cells[k]=a;
    edges|=(!x?1:0)|(!y?2:0)|(!z?4:0)|(x+1==d->width?8:0)|
           (y+1==d->height?16:0)|(z+1==d->length?32:0);
    component(b,x,y,z,a);
  }
  if (edges!=63) return false;
  for(int i=d->n;i<PLAN_CELLS;i++) if (d->blocks[i]) return false;
  for(int i=0;i<d->n;i++) {
    int k=d->blocks[i]&511;
    if ((cells[k]==DOOR && (k>=448 || cells[k+64]!=DOOR_TOP)) ||
        (cells[k]==DOOR_TOP && (k<64 || cells[k-64]!=DOOR))) return false;
  }
  return true;
}
#ifndef HEADLESS
static int building_material(int a) {
  if (receiver(a)) return SENSOR;
  if (oven(a)) return OVEN;
  if (a==BLOOM || a==FRUIT) return SPROUT;
  if (bramble(a)) return CANE;
  if (a==MUSIC_ON) return MUSIC_BOX;
  if (open_door(a)) return a==OPEN_DOOR ? DOOR : DOOR_TOP;
  return a;
}
static const char *copy_design(V one,V two,Design *out) {
  *out=(Design){0};
  int x0=fl(fminf(one.x,two.x)),x1=fl(fmaxf(one.x,two.x));
  int y0=fl(fminf(one.y,two.y)),y1=fl(fmaxf(one.y,two.y));
  int z0=fl(fminf(one.z,two.z)),z1=fl(fmaxf(one.z,two.z));
  if (!inside(x0,y0,z0) || !inside(x1,y1,z1)) return "STAY INSIDE THE MAP";
  if (x1-x0>=8 || y1-y0>=8 || z1-z0>=8) return "MAXIMUM   8 X 8 X 8";
  int mx=x1,my=y1,mz=z1;
  for(int y=y0;y<=y1;y++) for(int z=z0;z<=z1;z++) for(int x=x0;x<=x1;x++) {
    int a=building_material(at(x,y,z));
    if (a==AIR || a==SEA) continue;
    if (!building_part(a) || port_of(&s,x,y,z)>=0) return "LEAVE WILD OR SPECIAL BLOCKS OUT";
    if (out->n>=PLAN_CELLS) return "OVER 60 BLOCKS   SELECT A SMALLER PART";
    mx=min(mx,x); my=min(my,y); mz=min(mz,z);
    out->blocks[out->n++]=tile_offset(x-x0,y-y0,z-z0)|(a<<9);
  }
  if(!out->n) return "NO BLOCKS IN THE BOX";
  int shift=tile_offset(mx-x0,my-y0,mz-z0);
  for(int i=0;i<out->n;i++) {
    out->blocks[i]-=shift;
    int k=out->blocks[i]&511;
    out->width=max(out->width,1+k%8);
    out->height=max(out->height,1+k/64);
    out->length=max(out->length,1+k/8%8);
  }
  Blueprint b;
  if (!design_recipe(out,&b)) return "INCLUDE BOTH HALVES OF THE DOOR";
  return NULL;
}
#endif
static D design_surface(Hit h) {
  return valid_cell(h.k) ? (D)(h.k+1) | ((D)world[h.k]<<24) : 0;
}
static int design_anchor(const Blueprint *b,int width) {
  // Nearest bottom-row support to the center. This lets a bridge use
  // one bank as its reference even when the middle crosses open water.
  int index=0,best=1000;
  for(int i=0;i<b->n;i++) if(!b->parts[i].y) {
    int distance=b->parts[i].z*16+abs(2*b->parts[i].x-(width-1));
    if(distance<best) { best=distance; index=i; }
  }
  return index;
}
static int designed_floor(const Plan *plan,int k) {
  for(int i=0;i<plan->n;i++) if (plan->cells[i]==k) return plan->blocks[i];
  return world[k];
}
static Plan design_site(Player *p,Hit h,const Design *d,int facing,Blueprint *b) {
  Plan r={.shape=PLAN_COUNT};
  if (!design_recipe(d,b)) { r.error="INVALID PLAN"; return r; }
  if (!design_surface(h) || h.prev!=h.k+W*W || h.side!=1 ||
      !solid(world[h.k]) || !build_surface(world[h.k])) {
    r.error="AIM AT THE TOP OF A SOLID BLOCK";
    return r;
  }
  int cx=h.k%W,cy=h.k/(W*W)+1,cz=h.k/W%W;
  int x0=cx,x1=cx,y1=cy,z0=cz,z1=cz;
  int anchor=design_anchor(b,d->width),obstacle=0;
  for(int j=0;j<b->n;j++) {
    int dx=b->parts[j].x-b->parts[anchor].x;
    int dz=b->parts[j].z-b->parts[anchor].z;
    if(facing&4) dx=-dx;
    turn_plan(&dx,&dz,facing);
    int x=cx+dx,y=cy+b->parts[j].y,z=cz+dz;
    if (!inside(x,y,z) || y<1 || y>=H-2) { r.error="OUTSIDE BUILD AREA"; continue; }
    x0=min(x,x0); x1=max(x,x1); y1=max(y,y1); z0=min(z,z0); z1=max(z,z1);
    int k=idx(x,y,z),a=b->parts[j].block;
    if (!obstacle && world[k]!=AIR && world[k]!=SEA) obstacle=k+1;
    if (world[k]==SEA && dive_well(x,z) && y>=s.court[PEARL]-6 && y<s.court[PEARL])
      r.error="RING THE DIVE BELL FIRST";
    if (!r.error) r.error=reserved_site(x,y,z);
    if (a==DOOR || a==SPROUT || a==CANE) {
      int floor=designed_floor(&r,k-W*W);
      if (a==DOOR && (!solid(floor) || door(floor))) r.error="DOOR NEEDS SOLID GROUND";
      if (a!=DOOR && floor!=GRASS && floor!=DIRT) r.error="PLANT ON EARTH OR MEADOW";
    }
    r.cells[r.n]=k;
    r.blocks[r.n++]=face_light(a,facing);
  }
  // Keep people and creatures out of the whole box, even a hollow
  // room whose walls do not actually touch their bodies.
  if(!r.error && !light_space(r.blocks,r.n)) r.error="LIGHTWORKS FULL   REMOVE A PART";
  if (!r.error) r.error=site_occupant(x0,cy,z0,x1,y1,z1);
  if (!r.error) r.error=gap_problem(&r);
  if (!r.error && obstacle) { r.error="SPACE OCCUPIED"; r.obstacle=obstacle; }
  if (s.mode!=2 && !r.error) for (int i=1;i<ITEMS;i++) if(p->inv[i]<b->cost[i]) {
    r.missing=i;
    r.shortage=b->cost[i]-p->inv[i];
    r.error="SHORT OF MATERIALS";
    break;
  }
  return r;
}
