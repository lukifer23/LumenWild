#pragma once
#include "stamps.h"
// Use the same cell list in the renderer and the authoritative simulation.
enum { SINGLE, ROW, WALL, DECK, STAIRS, GABLE, ENTRY, LIBRARY, KILN, ARCH, BRIDGE,
       CLOCKWORK, CHIMES, GARDEN, BAKEHOUSE, INN, PAVILION, GREENHOUSE, ARBOR,
       TRAIL_POST, LOOKOUT, WHARF, WAYGATE, NURSERY, WORKSHED, BANDSTAND, PORTICO, SPIRAL,
       JAY_ROOST, APIARY, TIDE_HUT, STAR_LOFT, GRAZER_DEN,
       TRAIL_TENT, GLASS_SPIRE, RAIL_TIE, RAIL_RUN, RAIL_BOOST, RAIL_HALT,
       BEAM_LAMP, TURN_GLASS, LIGHT_CATCH, SUN_ARCH,
       MOSS_MILL, PIE_SHOP, REEF_GALLERY, MOON_STAGE,
       TIDE_WELL, SUN_ORGAN, SONGBIRD, HERB_RANGE,
       CLOCK_TILE, CHIME_TILE, JUMP_TILE, BELL_YARD, KITE_JUMP, SKY_CROWN, DECK_TILE,
       FIRE_PLAN, SPIKE_ROW, DART_PLAN, CRUSH_GATE, PLAN_COUNT };
// These four plans are gifts. The same index identifies a recipe,
// the neighbor who likes it and their plan in the builder.
_Static_assert(MOSS_MILL+DISHES==TIDE_WELL,"one plan per recipe");
static bool gift_plan(int shape) { return shape>=MOSS_MILL && shape<TIDE_WELL; }
_Static_assert(TIDE_WELL+LODGERS==CLOCK_TILE,"one plan per visitor");
static bool lodge_plan(int shape) { return shape>=TIDE_WELL && shape<CLOCK_TILE; }
static bool single_track(int shape) { return shape<BELL_YARD || shape==DECK_TILE; }
static bool race_plan(int shape) { return shape>=CLOCK_TILE && shape<=DECK_TILE; }
static bool raid_plan(int shape) { return shape>=FIRE_PLAN && shape<=CRUSH_GATE; }
static bool shared(int d) { return (unsigned)d<DISHES && (s.favors&(1u<<d))!=0; }
static bool gift_known(int d) { return s.mode==2 || shared(d); }
static bool neighbor_on(const State *t,int d) {
  return (unsigned)d<DISHES && t->crit[6+d].kind==(d%2 ? BAKER : FARMER);
}
enum { SHAPE_SHIFT = 8, SHAPE_MASK = 63 << SHAPE_SHIFT,
       TURN_SHIFT = 17, TURN_MASK = 3 << TURN_SHIFT, BUILD_MASK = SHAPE_MASK | TURN_MASK | PERSONAL_PLAN | FLIP_PLAN | QUOTED_USE };
_Static_assert(PLAN_COUNT<=64,"plan id on the wire");
_Static_assert(!(BUILD_MASK & (TAP_MASK|CONTACT_MASK)),"plan and attack bits");
static int plan_bits(int shape,int turns) {
  return (shape<<SHAPE_SHIFT) | ((turns&3)<<TURN_SHIFT);
}
typedef struct {
  int cells[PLAN_CELLS], n, item, shape, missing, shortage;
  U blocks[PLAN_CELLS];
  int obstacle; // One-based, negative for a missing or uneven foundation.
  const char *error;
} Plan;
// Report the first obstructed tile, including empty space needed to walk
// through a doorway. Give protected sites and actors priority over terrain.
static void plan_problem(const Plan *plan,char *out,size_t size) {
  if (plan->missing)
    snprintf(out,size,"NEED %d MORE %s",plan->shortage,names[plan->missing]);
  else if (plan->obstacle) {
    int k=abs(plan->obstacle)-1;
    // Reserve the coordinates even in the 44-byte field message.
    _Static_assert(WIDE_SIDE<=256 && H<=256,"one-byte map coordinates");
    U x=k%W,y=k/(W*W),z=k/W%W;
    if(plan->obstacle>0)
      snprintf(out,size,"OCCUPIED   %.15s   X%d Y%d Z%d",names[world[k]],x,y,z);
    else snprintf(out,size,"%.26s   X%d Y%d Z%d",plan->error,x,y,z);
  } else snprintf(out,size,"%s",plan->error);
}
static bool light_plan(int shape) { return shape>=BEAM_LAMP && shape<=LIGHT_CATCH; }
static bool mounts_sensor(Hit h,int shape) {
  if(shape!=LIGHT_CATCH || h.k<0 || h.prev!=h.k+W*W) return false;
  int a=world[h.k];
  return a==DOOR_TOP || a==OPEN_TOP || a==MUSIC_BOX || a==MUSIC_ON;
}
static bool rail_plan(int shape) { return shape>=RAIL_TIE && shape<=RAIL_HALT; }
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
static const char *site_occupant(int x,int y,int z,int xmax,int ymax,int zmax) {
  const char *shell=shell_site(x,y,z,xmax,ymax,zmax);
  if(shell) return shell;
  for(int i=0;i<LODGERS;i++) if(s.guests[i].desk &&
      in_volume(perch(s.guests[i].desk),perchBody,x,y,z,xmax,ymax,zmax))
    return "LODGE GUEST IN THE WAY";
  for (int j=0;j<N;j++)
    if (present_player(j) && in_volume(s.p[j].pos,traveler(j),x,y,z,xmax,ymax,zmax))
      return "PLAYER IN THE WAY";
  for (int j=0;j<M;j++) {
    Mob *m=&s.crit[j];
    if (!visible_mob(m) || !in_volume(m->pos,body(m),x,y,z,xmax,ymax,zmax)) continue;
    return m->kind==MOTH ? "MOTH IN THE WAY" : fern(j) ? "FERN IN THE WAY" :
           m->kind==1 ? "GRAZER IN THE WAY" : m->kind==2 ? "WISP IN THE WAY" : "TRADER IN THE WAY";
  }
  if (new_land() && in_volume(warden_spot(s.land.style),wardenBody,x,y,z,xmax,ymax,zmax)) return "KEEPER IN THE WAY";
  if (harbors() && y<=17 && ymax>=16)
    for (int i=0;i<LEN(s.cloud.guide);i++) {
      Mob *m=s.cloud.guide+i;
      if (in_volume(m->pos,body(m),x,y,z,xmax,ymax,zmax)) return "PILOT IN THE WAY";
    }
  return NULL;
}
static const char *reserved_site(int x,int y,int z) {
  if(s.hollow.built && inside(x,y,z) && inside_hollow(&s,idx(x,y,z))) return "MOONWING HOLLOW   KEEP CLEAR";
  if(in_halls(x,y,z)) return "PRISM VAULTS   KEEP CLEAR";
  if(in_under(x,y,z)) return "THE UNDERWAY   KEEP CLEAR";
  if (port_of(&s,x,y,z)>=0) return "SKY PORT - KEEP CLEAR";
  if (port_clearance(x,y,z)) return "KEEP DOCK OR TRIAL CLEAR";
  return line_reservation(x,y,z);
}
static const char *occupied_by(int x,int y,int z) {
  const char *reason=reserved_site(x,y,z);
  return reason ? reason : site_occupant(x,y,z,x,y,z);
}
// A single layout supplies the preview, bill of materials and server edits.
// Positions are relative to the middle of the near edge, looking forward.
typedef struct {
  int n;
  U cost[ITEMS];
  struct { int x,y,z,block; } parts[PLAN_CELLS];
} Blueprint;
static void component(Blueprint *b,int x,int y,int z,int block) {
  if (b->n>=PLAN_CELLS) abort(); // Invalid developer-authored blueprint.
  int i=b->n++;
  b->parts[i].x=x;
  b->parts[i].y=y;
  b->parts[i].z=z;
  b->parts[i].block=block;
  if(raid_part(block)) {
    for(int j=0;j<3;j++) b->cost[trap_parts(block)[j].item]+=trap_parts(block)[j].n;
    return;
  }
  if(track_block(block)) { b->cost[BOARD]++;if(block!=TIDAL_PLANK) b->cost[track_stock(block)]++;return; }
  if (light_part(block)) {
    b->cost[BOARD]++;
    b->cost[light_core(block)]++;
    return;
  }
  if (rail(block)) {
    b->cost[BOARD]++;
    if (block!=RAIL) b->cost[block==BELL_STOP ? LAMP : STAR]++;
    return;
  }
  int item=block==OVEN ? BRICK : bramble(block) ? BUSH : block==SPROUT ? BEAN :
           block==TRELLIS || door(block) || block==SHELF || block==CLOCK_BLOCK || block==MUSIC_BOX ? BOARD : block;
  if (item!=SEA && (unsigned)item<ITEMS) b->cost[item]++;
}
static Blueprint blueprint(int shape) {
  Blueprint b={0};
  if(raid_plan(shape)) {
    if(shape==FIRE_PLAN) component(&b,0,0,0,WATCHFIRE);
    else if(shape==DART_PLAN) component(&b,0,0,0,DART_N);
    else for(int x=-1;x<=1;x++) {
      if(shape==SPIKE_ROW) { component(&b,x,0,0,SPIKES);continue; }
      if(x) for(int y=0;y<3;y++) component(&b,x,y,0,BOARD);
      component(&b,x,3,0,x ? BOARD : CRUSHER);
    }
    return b;
  }
  if(race_plan(shape)) {
    if(single_track(shape)) {
      component(&b,0,0,0,shape==DECK_TILE ? TIDAL_PLANK : shape==CLOCK_TILE ? RUN_CLOCK : shape==CHIME_TILE ? RUN_BELL : SPRING_MAT);
      return b;
    }
    int dx=shape==SKY_CROWN ? 2 : 1;
    for(int z=0;z<5;z++) for(int x=-dx;x<=dx;x++) {
      int a=TIDAL_PLANK;
      if(!z && !x) a=RUN_CLOCK;
      if(shape==BELL_YARD && ((x && z==2) || (!x && z==4))) a=RUN_BELL;
      if(shape==KITE_JUMP) {
        if(x && z==1) a=RUN_BELL;
        if(!x && z==2) a=SPRING_MAT;
      }
      if(shape==SKY_CROWN) {
        if(!z && x==-2) a=RUN_BELL;
        if(x==-2 && z==2) a=SPRING_MAT;
      }
      component(&b,x,0,z,a);
    }
    if(shape==KITE_JUMP) {
      // A player's heel or shoulder may cross the pad boundary.
      // Leave the first tier one tile back, even at diagonal takeoffs.
      for(int x=-1;x<=1;x++) {
        component(&b,x,3,4,x ? RUN_BELL : TIDAL_PLANK);
        if(!x) for(int y=1;y<=2;y++) component(&b,x,y,4,TIDAL_PLANK);
      }
      for(int x=-1;x<=1;x+=2) for(int y=1;y<=2;y++) component(&b,x,y,4,BOARD);
    } else if(shape==SKY_CROWN) {
      // Two rising corners. Leave a full launch shaft above each mat.
      for(int x=-2;x<=0;x++)
        component(&b,x,3,4,x==0 ? SPRING_MAT : x==-2 ? RUN_BELL : TIDAL_PLANK);
      component(&b,0,3,3,TIDAL_PLANK);
      for(int z=0;z<5;z++) for(int x=z<3 ? 1 : 2;x<=2;x++)
        component(&b,x,6,z,x==2 && !(z&1) ? RUN_BELL : TIDAL_PLANK);
      for(int y=1;y<=2;y++) {
        component(&b,-2,y,4,BOARD);
        component(&b,0,y,4,BOARD);
        component(&b,2,y,4,TIDAL_PLANK);
      }
      for(int y=1;y<=5;y++) for(int z=0;z<5;z+=3) component(&b,2,y,z,BOARD);
    }
  } else if(shape==TIDE_WELL) {
    // Two deep, with a step up to cast over either lip. The lanterns
    // under the rear windows also accept real fish from the Tide Log.
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      if(!x && z==1) {
        component(&b,x,0,z,SEA);
        component(&b,x,1,z,SEA);
      } else {
        bool tank=x && z==2;
        component(&b,x,0,z,tank ? LAMP : BOARD);
        if(x || z) component(&b,x,1,z,GLASS);
      }
    }
    component(&b,0,2,2,LAMP);
  } else if(shape==SUN_ORGAN) {
    // A complete optical circuit, with a window onto the beam and a
    // score on a glass foundation. Turn the lamp to release the box.
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      component(&b,x,0,z,z==2 ? GLASS : BOARD);
      if(x && z==2) {
        component(&b,x,1,z,BOARD);
        component(&b,x,2,z,GLASS);
        component(&b,x,3,z,LAMP);
      }
    }
    component(&b,0,1,0,BOARD);
    component(&b,0,2,0,SUN_N);
    component(&b,0,1,2,MUSIC_BOX);
    component(&b,0,2,2,SENSOR);
  } else if(shape==SONGBIRD) {
    // Guest-ready with a clear passage through both sides.
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      component(&b,x,3,z,x && z==1 ? LAMP : x ? WOOL : BOARD);
      if(x && z!=1) for(int y=0;y<3;y++) component(&b,x,y,z,y==1 ? WOOL : BOARD);
    }
    component(&b,-1,0,1,BED);
    component(&b,1,0,1,SHELF);
  } else if(shape==HERB_RANGE) {
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      if(z==1 && !x) component(&b,x,0,z,SEA);
      else if(!x || z==1) {
        component(&b,x,0,z,DIRT);
        component(&b,x,1,z,SPROUT);
      } else {
        component(&b,x,0,z,BOARD);
        if(!z) component(&b,x,1,z,OVEN);
        else {
          component(&b,x,1,z,TRELLIS);
          component(&b,x,2,z,BOARD);
        }
      }
    }
    component(&b,0,2,2,CLOCK_BLOCK);
  } else if (shape==MOSS_MILL) {
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      int soil=x && z!=1 ? BLOCK : x || z!=1 ? DIRT : SEA;
      component(&b,x,0,z,soil);
      if(soil==DIRT) component(&b,x,1,z,SPROUT);
    }
    for(int i=-1;i<=1;i+=2)
      for(int y=1;y<=3;y++) component(&b,i,y,2,BOARD);
    component(&b,0,3,2,CLOCK_BLOCK);
  } else if (shape==PIE_SHOP) {
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      component(&b,x,2,z,GLASS);
      if(x && z==2) for(int y=0;y<2;y++) component(&b,x,y,z,BOARD);
      if(x && z==1) component(&b,x,0,z,OVEN);
    }
    component(&b,0,0,2,CHEST);
    component(&b,0,1,2,SHELF);
  } else if (shape==REEF_GALLERY) {
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      component(&b,x,0,z,BOARD);
      // Leave a gap on each side. A continuous U hides the rear
      // corners behind other tanks when viewed from the middle.
      if(x && z==1) component(&b,x,3,z,BOARD);
      if(z!=2 && (!x || z!=0)) continue;
      component(&b,x,1,z,LAMP);
      component(&b,x,2,z,GLASS);
      component(&b,x,3,z,TILES);
    }
  } else if (shape==MOON_STAGE) {
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      component(&b,x,0,z,x && z!=1 ? BOARD : TILES);
      if (x && z!=1) {
        component(&b,x,1,z,BOARD);
        component(&b,x,2,z,TILES);
        component(&b,x,3,z,LAMP);
      }
    }
    component(&b,0,1,2,GLASS);
    component(&b,0,2,2,MUSIC_BOX);
    component(&b,0,3,2,TILES);
    for(int i=-1;i<=1;i+=2) component(&b,i,3,1,GLASS);
  } else if (light_plan(shape)) {
    component(&b,0,0,0,shape==BEAM_LAMP ? SUN_N : shape==TURN_GLASS ? BEND_N : SENSOR);
  } else if (shape==SUN_ARCH) {
    // Looking through the passage, the switch on the near end of
    // the left beam is one clockwise turn away from the receiver.
    for(int x=-2;x<=2;x++) {
      component(&b,x,3,0,x ? BOARD : GLASS);
      if(!x) continue;
      component(&b,x,0,0,BOARD);
      component(&b,x,1,0,abs(x)==1 ? GLASS : BOARD);
    }
    for(int x=-2;x<=2;x+=4) {
      component(&b,x,0,2,BOARD);
      component(&b,x,1,2,BOARD);
      component(&b,x,3,2,BOARD);
      component(&b,x,3,1,BOARD);
    }
    component(&b,-2,2,2,SUN_S);
    component(&b, 2,2,2,LAMP);
    component(&b,-2,2,0,BEND_N);
    component(&b, 2,2,0,BOARD);
    component(&b, 0,0,0,DOOR);
    component(&b, 0,1,0,DOOR_TOP);
    component(&b, 0,2,0,SENSOR);
  } else if (rail_plan(shape)) {
    int a=shape==RAIL_BOOST ? SUN_RAIL : shape==RAIL_HALT ? BELL_STOP : RAIL;
    for(int i=0;i<(shape==RAIL_RUN ? 5 : 1);i++) component(&b,0,0,i,a);
  } else if (shape==TRAIL_TENT) {
    // A fleece ridge marks the cot from a distance. Keep the entrance
    // high to see out when standing on the cot. A bookcase and a side
    // window sit at eye level on either side of the pillow.
    for (int z=0;z<4;z++) {
      for(int x=-1;x<=1;x+=2) {
        component(&b,x,0,z,BOARD);
        component(&b,x,1,z,BOARD);
        if (z!=2) component(&b,x,2,z,BOARD);
        else if (x<0) component(&b,x,2,z,SHELF);
      }
      component(&b,0,3,z,z ? WOOL : LAMP);
    }
    for (int y=0;y<3;y++) component(&b,0,y,3,y==2 ? WOOL : BOARD);
    component(&b,0,0,2,BED);
  } else if (shape==GLASS_SPIRE) {
    // Keep the near edge open to climb through. Slits in the glazing
    // leave a clear view at eye height on either side of the clock.
    for (int z=0;z<4;z++) {
      for(int x=-1;x<=1;x+=2) {
        bool post=z==0 || z==3;
        if (post) for(int y=0;y<4;y++) component(&b,x,y,z,BOARD);
        component(&b,x,4,z,BOARD);
        for(int y=5;y<=7;y++) if (y!=6 || post) component(&b,x,y,z,GLASS);
      }
      if (z) component(&b,0,4,z,BOARD);
      component(&b,0,8,z,GLASS);
    }
    for(int y=0;y<=4;y++) component(&b,0,y,0,STEPS);
    component(&b,0,5,3,CLOCK_BLOCK);
    component(&b,0,7,3,LAMP);
  } else if (shape==GRAZER_DEN) {
    // Low eaves on four legs. Both ends stay open. The ridge has a
    // full two blocks of headroom above the raised fleece mat.
    for(int x=-1;x<=1;x+=2) {
      for(int z=0;z<=2;z+=2)
        for(int y=0;y<2;y++) component(&b,x,y,z,BOARD);
      for(int z=0;z<3;z++) component(&b,x,2,z,BOARD);
    }
    for(int z=0;z<3;z++) component(&b,0,3,z,z ? BOARD : LAMP);
    component(&b,0,0,1,WOOL);
  } else if (shape==WAYGATE) {
    component(&b,0,0,0,STAR);
    for (int i=-1;i<=1;i+=2) {
      component(&b,i,0,0,BLOCK);
      for(int j=1;j<=2;j++) component(&b,i,j,0,BOARD);
      component(&b,i,3,0,LAMP);
    }
    component(&b,0,3,0,BLOCK);
  } else if (shape==NURSERY) {
    for (int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      int block=x && z!=1 ? BLOCK : x || z!=1 ? DIRT : SEA;
      component(&b,x,0,z,block);
      if (block==DIRT) component(&b,x,1,z,SPROUT);
    }
  } else if (shape==WORKSHED) {
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      if (x && z!=1) for(int y=0;y<=1;y++) component(&b,x,y,z,BOARD);
      component(&b,x,2,z,GLASS);
    }
    component(&b,0,0,2,OVEN);
    component(&b,0,1,2,CLOCK_BLOCK);
    component(&b,1,0,1,CHEST);
    component(&b,-1,0,1,SHELF);
  } else if (shape==BANDSTAND) {
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      component(&b,x,0,z,x && z!=1 ? BOARD : TILES);
      if (x && z!=1) {
        for (int y=1;y<3;y++) component(&b,x,y,z,BOARD);
        component(&b,x,3,z,LAMP);
      }
    }
    component(&b,0,1,2,MUSIC_BOX);
    component(&b,0,3,2,TILES);
  } else if (shape==PORTICO) {
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      if (x && z!=1) for(int y=0;y<3;y++) component(&b,x,y,z,BOARD);
      component(&b,x,3,z,x && z==1 ? LAMP : BRICK);
    }
    component(&b,0,0,0,DOOR);
    component(&b,0,1,0,DOOR_TOP);
    component(&b,0,2,0,GLASS);
  } else if (shape==JAY_ROOST) {
    // The leaf cap on a timber post is a perch, even if built by hand.
    for(int i=-1;i<=1;i+=2) {
      component(&b,i,0,1,BOARD);
      component(&b,i,1,1,BOARD);
      component(&b,i,2,1,LEAF);
    }
    component(&b,0,1,1,BOARD);
    component(&b,0,0,2,CANE);
    component(&b,0,1,2,TRELLIS);
  } else if (shape==APIARY) {
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      if (!x && z==1) { component(&b,x,0,z,SEA); continue; }
      bool post=x && z!=1;
      component(&b,x,0,z,post ? BOARD : DIRT);
      if (!post) component(&b,x,1,z,SPROUT);
      else if (z==2) {
        component(&b,x,1,z,BOARD);
        component(&b,x,2,z,LEAF);
      }
    }
  } else if (shape==TIDE_HUT) {
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      component(&b,x,0,z,x==0 && z==1 ? GLASS : BOARD);
      if (x && z!=1) for(int y=1;y<=2;y++) component(&b,x,y,z,BOARD);
      if (!x || z==1) component(&b,x,3,z,GLASS);
    }
    component(&b,0,1,2,OVEN);
    component(&b,-1,1,1,BED);
  } else if (shape==STAR_LOFT) {
    for(int x=-1;x<=1;x++) for(int z=0;z<3;z++) {
      if (x && z==2) for(int y=0;y<4;y++) component(&b,x,y,z,BOARD);
      if (!x && !z) continue;
      component(&b,x,4,z,x && !z ? LAMP : BOARD);
    }
    for(int y=0;y<=4;y++) component(&b,0,y,0,STEPS);
    component(&b,0,0,2,MUSIC_BOX);
    component(&b,0,1,2,CLOCK_BLOCK);
    component(&b,-1,5,2,LEAF);
    component(&b,1,5,2,LEAF);
  } else if (shape==SPIRAL) {
    const int ring[][2]={{0,0},{1,0},{1,1},{1,2},{0,2},{-1,2},{-1,1},{-1,0}};
    for(int i=0;i<8;i++) {
      component(&b,ring[i][0],i,ring[i][1],BOARD);
      component(&b,0,i,1,BLOCK);
    }
    component(&b,0,8,1,LAMP);
  } else if (shape==TRAIL_POST) {
    component(&b,0,0,0,BOARD);
    component(&b,0,1,0,BOARD);
    component(&b,0,2,0,LAMP);
  } else if (shape==LOOKOUT) {
    // Climb through the opening in the near edge, then step off onto
    // the top floor. The ladder includes the height of the platform.
    for (int x=-1;x<=1;x++) for (int z=0;z<=2;z++) {
      if (x && z!=1) for (int y=0;y<3;y++) component(&b,x,y,z,BOARD);
      if (x || z) component(&b,x,3,z,BOARD);
    }
    for (int y=0;y<4;y++) component(&b,0,y,0,STEPS);
    component(&b,0,4,2,LAMP);
  } else if (shape==WHARF) {
    for (int x=-1;x<=1;x++) for (int z=0;z<5;z++) {
      component(&b,x,0,z,BOARD);
      if (x && (z==0 || z==4)) component(&b,x,1,z,LOG);
      if (x && z==4) component(&b,x,2,z,LAMP);
    }
  } else if (shape==PAVILION || shape==GREENHOUSE || shape==ARBOR) {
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
  } else if (shape==BAKEHOUSE || shape==INN) {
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
static int required_material(int shape) {
  if (shape==GARDEN || shape==NURSERY || shape==APIARY) return DIRT;
  if (shape==KILN) return BRICK;
  if (shape==FIRE_PLAN) return LOG;
  if (shape==DART_PLAN) return BLOCK;
  return shape>=GARDEN || shape==ENTRY || shape==LIBRARY || shape==CLOCKWORK || shape==CHIMES ? BOARD : 0;
}
// The menu, world outline and actual construction all consume this list.
static Blueprint layout(int shape,int item) {
  if (shape>=GARDEN) return blueprint(shape);
  Blueprint b={0};
  int half=shape==GABLE || shape==ARCH ? 2 : shape==BRIDGE ? 1 : (shape==ROW || shape==WALL || shape==DECK);
  int height=shape==ARCH ? 3 : shape==BRIDGE ? 1 : shape==STAIRS ? 2 : (shape==WALL || shape==ENTRY);
  int length=shape==GABLE || shape==BRIDGE ? 4 : shape==STAIRS ? 2 : shape==DECK;
  for (int up=0;up<=height;up++)
    for (int across=-half;across<=half;across++)
      for (int step=shape==DECK ? -1 : shape==STAIRS ? up : 0;step<=length;step++) {
        if (shape==ARCH && up<3 && abs(across)<2 && !(up==2 && abs(across)==1)) continue;
        if (shape==BRIDGE && up && !across) continue;
        int block=shape==CLOCKWORK ? CLOCK_BLOCK : shape==CHIMES ? MUSIC_BOX :
                  shape==KILN ? OVEN : shape==ENTRY ? DOOR+up : shape==LIBRARY ? SHELF :
                  item==BEAN ? SPROUT : item;
        component(&b,across,up+(shape==GABLE ? 2-abs(2-step) : 0),step,block);
      }
  return b;
}
static void turn_plan(int *dx,int *dz,int turns) {
  for (int j=0;j<(turns&3);j++) {
    int t=*dx;
    *dx=-*dz;
    *dz=t;
  }
}
// The pier sits above the surface, preserving the water below the deck.
// Other shapes still let a diver select blocks on the seabed.
static bool floats(int shape) { return shape==WHARF || shape==TIDE_HUT || shape==REEF_GALLERY || rail_plan(shape); }
// The whole post is a handle. Use the crystal for both the prompt and
// the network receipt, keeping the distance of the actual visible face.
static int prism_handle(int k) {
  if(vault_at(k)<0 || k/(W*W)<HALL_Y || k/(W*W)>=HALL_BEAM) return k;
  int top=k%(W*W)+HALL_BEAM*W*W;
  return prism(world[top]) || projector(world[top]) ? top : k;
}
static Hit vault_hit(Player *p,Hit h) {
  int j=vault_at(h.k);
  if(j<0) return h;
  if(room_clear(&s,j) && (open_door(world[h.k]) || world[h.k]==GLASS)) {
    // An open gate has no latch. Finished glass posts need no more
    // turns. Only a visible face of the reward is a valid target.
    // Frame edges are opaque even if the body could fit through.
    Hit through=trace(eyes(p),dir(p),6,VISUAL_RAY);
    if(through.k==vault_prize(j,W)) return through;
  }
  h.k=prism_handle(h.k);
  return h;
}
static Hit build_hit(Player *p,Hit h,int shape) {
  h=vault_hit(p,h);
  if(vault_at(h.k)>=0) return h;
  if (floats(shape) && construction(p->belt[p->slot]) && get(eyes(p))!=SEA) {
    Hit surface=trace(eyes(p),dir(p),6,false);
    if (surface.k>=0 && surface.t<h.t && surface.side==1 && world[surface.k]==SEA) return surface;
  }
  return h;
}
static bool dive_well(int x,int z) {
  return abs(x-px[PEARL])<=2 && abs(z-pz[PEARL]-6)<=2 && locked_court(PEARL);
}
static int research_cost(int shape) { return 2*(shape-JAY_ROOST+1); }
static int stamp_cost(int shape) { return shape==TRAIL_TENT ? 3 : shape==GLASS_SPIRE ? 6 : 0; }
static bool unlocked(int shape) {
  if (race_plan(shape)) return true;
  if (raid_plan(shape)) return s.raid.ready && (shape!=CRUSH_GATE || s.mode==2 || s.raid.held>=HELD_GATE);
  if (lodge_plan(shape)) return s.mode==2 || s.guests[shape-TIDE_WELL].orders>=HOME_ORDERS;
  if (gift_plan(shape)) return gift_known(shape-MOSS_MILL);
  if (stamp_cost(shape)) return s.mode==2 || stamp_count()>=stamp_cost(shape);
  if (shape==GRAZER_DEN || rail_plan(shape) || light_plan(shape) || shape==SUN_ARCH) return true;
  if (shape>=JAY_ROOST) return shape<PLAN_COUNT && (s.mode==2 || studied(&s.book)>=research_cost(shape));
  return shape<GARDEN || shape>INN || s.mode==2 || max(s.trust[0],s.trust[1])>=shape-GARDEN+1;
}
static Plan plan_site(Player *p,Hit h,int shape,int turns) {
  Plan plan={.item=required_material(shape),.shape=shape};
  if (!unlocked(shape)) { plan.error=raid_plan(shape) ? s.raid.ready ? "HOLD ONE RAID FIRST" : "RAIDS ARE NOT ON THIS ISLAND" : lodge_plan(shape) ? "Y AT A COT   FINISH GUEST WISHES" : gift_plan(shape) ? "SHARE A FAVORITE DISH FIRST" : stamp_cost(shape) ? "START RIGHT   EARN OUTING STAMPS" : shape>=JAY_ROOST ? "FILL THE FIELD JOURNAL" : "COMPLETE VILLAGE REQUESTS"; return plan; }
  if (p->belt[p->slot]!=plan.item) {
    plan.error=plan.item==DIRT ? "SELECT EARTH" : "SELECT PLANKS";
    return plan;
  }
  bool track=rail_plan(shape);
  bool extend=track && rail(world[h.k]) && h.side!=1;
  if (h.prev!=h.k+W*W && !extend) { plan.error="AIM AT GROUND"; return plan; }
  int cx=h.prev%W,cy=h.prev/(W*W),cz=h.prev/W%W;
  bool south=fabsf(cosf(p->yaw))>=fabsf(sinf(p->yaw));
  int sign=(south ? -cosf(p->yaw) : sinf(p->yaw))<0 ? -1 : 1;
  int dx=south ? 0 : sign,dz=south ? sign : 0;
  if (extend) {
    dx=cx-h.k%W;
    dz=cz-h.k/W%W;
  }
  turn_plan(&dx,&dz,turns);
  int high=light_plan(shape) ? 0 : shape==SUN_ARCH ? 3 : shape==TRAIL_TENT ? 3 : shape==GLASS_SPIRE ? 8 : shape==GARDEN || shape==NURSERY ? 1 : shape==STAR_LOFT ? 6 : shape==LOOKOUT ? 5 : shape==SPIRAL ? 9 :
           (shape==GRAZER_DEN || shape==INN || shape==TIDE_HUT || shape==GREENHOUSE || shape==WAYGATE || shape==BANDSTAND || shape==PORTICO ||
            shape==MOSS_MILL || shape==REEF_GALLERY || shape==MOON_STAGE || shape==SUN_ORGAN || shape==SONGBIRD) ? 3 : 2;
  int half=shape==TRAIL_POST || track || light_plan(shape) ? 0 : shape==SUN_ARCH ? 2 : 1;
  int length=light_plan(shape) ? 1 : track ? (shape==RAIL_RUN ? 5 : 1) : (shape==TRAIL_POST || shape==WAYGATE) ? 1 : shape==WHARF ? 5 :
             shape==TRAIL_TENT || shape==GLASS_SPIRE ? 4 : 3;
  if(race_plan(shape)) {
    half=single_track(shape) ? 0 : shape==SKY_CROWN ? 2 : 1;
    length=single_track(shape) ? 1 : 5;
    high=single_track(shape) ? 0 : shape==BELL_YARD ? 2 : shape==KITE_JUMP ? 7 : 10;
  }
  if(raid_plan(shape)) {
    half=shape==SPIKE_ROW || shape==CRUSH_GATE;
    length=1;
    high=shape==CRUSH_GATE ? 3 : shape==FIRE_PLAN ? 2 : 0;
  }
  // A quarter-turn never skews a rectangular site. Test each actor
  // against that whole box once, including the ladder and deck clearance.
  int ex=cx+(length-1)*dx,ez=cz+(length-1)*dz;
  int x0=min(cx,ex)-half*abs(dz),x1=max(cx,ex)+half*abs(dz);
  int z0=min(cz,ez)-half*abs(dx),z1=max(cz,ez)+half*abs(dx);
  if (!inside(x0,cy,z0) || !inside(x1,cy,z1) || cy<1 || cy+high>=H-2) {
    plan.error="OUTSIDE BUILD AREA";
    return plan;
  }
  plan.error=site_occupant(x0,cy,z0,x1,cy+high,z1);
  int obstacle=0;
  bool shore=x1>=HOME_SIDE || z1>=HOME_SIDE || has_halls(&s) || s.under.built;
  for (int i=-half;i<=half;i++) for (int j=0;j<length;j++) {
    int x=cx+j*dx-i*dz,z=cz+j*dz+i*dx;
    int floor=at(x,cy-1,z);
    if (!obstacle && !mounts_sensor(h,shape) && !(track && (j || extend)) && ((!solid(floor) && !(floats(shape) && floor==SEA)) || door(floor)))
      obstacle=-1-idx(x,cy-1,z);
    if (floats(shape) && floor==SEA && dive_well(x,z)) plan.error="RING THE DIVE BELL FIRST";
    for (int y=cy;y<=cy+high;y++) {
      if (!obstacle && at(x,y,z)!=AIR) obstacle=1+idx(x,y,z);
      if ((shore || has_line(&s)) && !plan.error) plan.error=reserved_site(x,y,z);
    }
  }
  if (obstacle && !plan.error) {
    plan.obstacle=obstacle;
    plan.error=obstacle>0 ? "CLEAR THE SITE" : floats(shape) ? "NEED LEVEL SHORE OR WATER" : "NEED LEVEL GROUND";
  }
  Blueprint b=blueprint(shape);
  for (int i=0;i<b.n;i++) {
    int across=b.parts[i].x,forward=b.parts[i].z;
    plan.cells[i]=idx(cx+forward*dx-across*dz,cy+b.parts[i].y,cz+forward*dz+across*dx);
    plan.blocks[i]=b.parts[i].block==DART_N ? DART_N+facing_axis(dx,dz) : face_light(b.parts[i].block,facing_axis(dx,dz));
  }
  plan.n=b.n;
  if(!plan.error && !light_space(plan.blocks,plan.n)) plan.error="LIGHTWORKS FULL   REMOVE A PART";
  if (s.mode!=2 && !plan.error)
    for (int i=1;i<ITEMS;i++)
      if (p->inv[i]<b.cost[i]) {
        plan.error="CHECK MATERIALS IN PLANS";
        plan.missing=i;
        plan.shortage=b.cost[i]-p->inv[i];
        break;
      }
  return plan;
}
static bool build_surface(int face) {
  return !(moon_tile(face) || face==WATCHFIRE || face==WATCHFIRE_LIT || face==SPIKES || face==RUN_CLOCK || face==LIGHT_CACHE || face==EMPTY_CACHE || light_part(face) || (landmark(face) && face!=QUAY) || rune(face) || face==PARCEL || (face>=CLOCK_BLOCK && face<=RIPE) || oven(face) || door(face) || face == SHELF || face == BED || face == HEART || face == RELIC || face == FRUIT);
}
static Plan plan_against(Player *p, Hit h, int pattern,int turns,bool overClock) {
  int a = p->belt[p->slot];
  Plan plan = {.item = a == BEAN ? SPROUT : a,
               .shape = construction(a) ? pattern : SINGLE};
  if (h.prev < 0 || h.k < 0 || a == BUSH || !(placeable(a) || a == BEAN))
    return plan;
  int face = world[h.k];
  if (!(overClock && face==RUN_CLOCK) && !build_surface(face) && !(a==BOARD && mounts_sensor(h,pattern)))
    return plan;
  int cx = h.prev % W, cy = h.prev / (W*W), cz = h.prev / W % W;
  // On a vertical surface, follow the wall. On a floor, span across the view.
  bool alongX = h.side == 2 || (h.side == 1 && fabsf(cosf(p->yaw)) >= fabsf(sinf(p->yaw)));
  int shape=plan.shape;
  if (shape>=GARDEN && shape<PLAN_COUNT) return plan_site(p,h,shape,turns);
  if (shape>CHIMES) { plan.error="UNKNOWN PATTERN"; return plan; }
  if (shape==KILN && a!=BRICK) plan.error="SELECT BRICK";
  if (shape==ENTRY || shape==LIBRARY || shape==CLOCKWORK || shape==CHIMES) {
    if (a!=BOARD) plan.error="SELECT PLANKS";
    if (shape==ENTRY && (cy<1 || !solid(at(cx,cy-1,cz)) || door(at(cx,cy-1,cz))))
      plan.error="DOOR NEEDS SOLID GROUND";
  }
  if (shape==GABLE || shape==STAIRS || shape==BRIDGE)
    alongX=fabsf(cosf(p->yaw))>=fabsf(sinf(p->yaw));
  int sign=(alongX ? -cosf(p->yaw) : sinf(p->yaw))<0 ? -1 : 1;
  Blueprint b=layout(shape,a);
  int obstacle=0;
  for (int i=0;i<b.n;i++) {
    int across=b.parts[i].x,forward=b.parts[i].z*sign;
    int dx=alongX ? across : forward, dz=alongX ? forward : across;
    turn_plan(&dx,&dz,turns);
    int x=cx+dx,y=cy+b.parts[i].y,z=cz+dz;
    if (!inside(x,y,z) || y<1 || y>=H-2) {
      plan.error="OUTSIDE BUILD AREA";
      continue;
    }
    if (training && y>RING_Y+2) { plan.error="COVER LIMIT 3 HIGH"; continue; }
    if (on_watch() && ((x==RING_X && z==RING_Z) ||
        gate_reserved(x-RING_X,z-RING_Z) || abs(x-RING_X)>=WATCH_WALL || abs(z-RING_Z)>=WATCH_WALL)) {
      plan.error="KEEP GATES AND BEACON CLEAR";
      continue;
    }
    int k=idx(x,y,z);
    plan.cells[plan.n]=k;
    plan.blocks[plan.n++]=b.parts[i].block;
    if (world[k]==SEA && dive_well(x,z) && y>=s.court[PEARL]-6 && y<s.court[PEARL])
      plan.error="RING THE DIVE BELL FIRST";
    if (!obstacle && world[k]!=AIR && world[k]!=SEA) obstacle=k+1;
    if (solid(b.parts[i].block)) {
      const char *reason=occupied_by(x,y,z);
      if (reason) plan.error=reason;
    } else if (!plan.error) {
      plan.error=in_halls(x,y,z) ? "PRISM VAULTS   KEEP CLEAR" : in_under(x,y,z) ? "THE UNDERWAY   KEEP CLEAR" : line_reservation(x,y,z);
      if(!plan.error) plan.error=shell_site(x,y,z,x,y,z);
    }
  }
  if (a == BEAN && ((face != GRASS && face != DIRT) || h.prev != h.k + W * W))
    plan.error = "PLANT ON EARTH OR MEADOW";
  if (!plan.error && obstacle) { plan.obstacle=obstacle; plan.error="SPACE OCCUPIED"; }
  if (!plan.error && s.mode != 2 && p->inv[a] < plan.n) {
    plan.error = "NOT ENOUGH IN PACK";
    plan.missing=a;
    plan.shortage=plan.n-p->inv[a];
  }
  return plan;
}
// A gap left by raiders can be patched with any single block. That block
// goes to the vault when the old one returns, so it has to be one that
// stands alone.
static const char *gap_problem(const Plan *plan) {
  if(s.raid.phase<RAID_ON || !s.raid.wreck[0]) return NULL;
  for(int i=0;i<plan->n;i++) if(wreck_at(plan->cells[i])>=0 && (plan->shape>=ENTRY || !placeable(plan->blocks[i])))
    return "PATCH THIS GAP WITH A PLAIN BLOCK";
  return NULL;
}
static Plan place_against(Player *p,Hit h,int pattern,int turns,bool overClock) {
  Plan plan=plan_against(p,h,pattern,turns,overClock);
  if(!plan.error && (plan.error=gap_problem(&plan))) plan.obstacle=plan.missing=0;
  return plan;
}
static Plan facing_plan(Player *p,Hit h,int pattern,int turns) {
  return place_against(p,h,pattern,turns,false);
}
static Plan plan_build(Player *p,Hit h,int shape) {
  return facing_plan(p,build_hit(p,h,shape),shape,0);
}
