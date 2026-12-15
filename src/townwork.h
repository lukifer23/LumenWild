#pragma once
// Upgrade the existing village in place, including on an old island.
// No new terrain is written. Rebuilding the working parts restores the
// service. A player-built garden or kitchen can use the same benefits.
static bool town_stage(int town,int rank) {
  int id=6+town*2;
  return s.trust[town]>=rank && s.crit[id].kind==FARMER && s.crit[id+1].kind==BAKER;
}
static bool mill_mount(int town) {
  int x=lane_x(6+2*town);
  return town_stage(town,1) && at(x,20,61)==LAMP &&
         at(x,22,62)==(town ? TILES : BRICK);
}
static bool mill_turns(int town) {
  if (!mill_mount(town)) return false;
  int x=lane_x(6+2*town);
  // Fold the vanes if a build occupies any part of their sweep.
  for(int i=-1;i<=1;i++) for(int y=20;y<=23;y++)
    if (at(x+i,y,63)!=AIR) return false;
  return true;
}
static bool bakery_windows(int town) {
  int x=lane_x(7+2*town);
  return town_stage(town,2) && at(x-1,19,61)==GLASS && at(x+1,19,61)==GLASS;
}
// Each garden has cut stone in the four corners around its water.
// The test works at any height, for a plan or for a hand-built bed.
static bool pumped_water(int x,int y,int z) {
  if (at(x,y,z)!=SEA) return false;
  if (y==17 && z>=65 && z<=70) {
    int town=x>64;
    if (abs(x-village_x(6+2*town))==6 && mill_turns(town)) return true;
  }
  return at(x-1,y,z-1)==BLOCK && at(x-1,y,z+1)==BLOCK &&
         at(x+1,y,z-1)==BLOCK && at(x+1,y,z+1)==BLOCK;
}
#include "homegifts.h"
static bool fast_crop(int k) {
  if (s.mode!=2 && !s.trust[0] && !s.trust[1]) return false;
  int x=k%W,z=k/W%W,y=k/(W*W)-1;
  return pumped_water(x-1,y,z) || pumped_water(x+1,y,z) ||
         pumped_water(x,y,z-1) || pumped_water(x,y,z+1);
}
// A bakery's paired display windows glaze the two ovens on its lane.
// At home hang a straight row of three glass panes over the oven with
// one space for the heat. The Bakehouse plan has that roof in any turn.
static int pie_yield(int k) {
  int x=k%W,z=k/W%W,y=k/(W*W);
  if (y==18 && (z==58 || z==66)) {
    int town=x>64;
    if (x==lane_x(7+2*town)-(z==66) && bakery_windows(town)) return 3;
  }
  if (s.mode!=2 && max(s.trust[0],s.trust[1])<2) return 2;
  if (at(x,y+1,z)!=AIR || at(x,y+2,z)!=GLASS) return 2;
  return (at(x-1,y+2,z)==GLASS && at(x+1,y+2,z)==GLASS) ||
         (at(x,y+2,z-1)==GLASS && at(x,y+2,z+1)==GLASS) ? 3 : 2;
}
static bool room_for_pies(Player *p,int count) {
  if (p->inv[FOOD]<=999-count) return true;
  msg(p,count==3 ? "NEED ROOM FOR THREE PIES" : "NEED ROOM FOR TWO PIES");
  return false;
}
