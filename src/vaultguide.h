#pragma once
// Use height-aware footpaths all the way from the west roost. Both the
// surface above it and the cell inside an open gate share an X/Z with
// other possible destinations. The destination must be on the right floor.
static int vault_target(int j) {
  if(room_clear(&s,j)) return vault_prize(j,W);
  VaultMap map=vault_map(s.seed,j);
  int next=next_crystal(map);
  return next==map.count ? vault_door(j,W) : crystal_cell(map.mirror[next],W);
}
static bool vault_bearing(Player *p) {
  if(!has_halls(&s) || s.loss) return false;
  bool below=below_roost(p);
  if(vault_route(tracking)) {
    int j=next_vault(tracking-VAULT_ROUTE);
    tracking=j<0 ? TRACK_PLACE+CAVES : VAULT_ROUTE+j;
  }
  bool tracked=vault_route(tracking);
  if(below && !tracked && tracking && tracking!=3) {
    WalkCue cue=walk_toward(p,v(55.5f,FLOOR_Y,FORK_Z+.5f),0);
    route_line(TEAL,"WEST ROOST   WAY OUT   %dM",cue.steps);
    return true;
  }
  if(!tracked) {
    int current=nearest_hall(p);
    if(current>=0) {
      if(room_taken(&s,current)) route_line(TEAL,"%s   CACHE CLAIMED",vaultName[current]);
      else if(room_clear(&s,current)) route_line(TEAL,"%s   GATE OPEN",vaultName[current]);
      else route_line(GOLD,"%s   SELECT MAP AND HINT",vaultName[current]);
      return true;
    }
    if(below) {
      route_line(GOLD,"PRISM VAULTS   SELECT MAP");
      return true;
    }
    if(!tracking && mine_here(p)>=0 && p->pos.x<61) {
      route_line(GOLD,"PRISM VAULTS   SELECT THEN R2");
      return true;
    }
    return false;
  }
  int j=tracking-VAULT_ROUTE;
  // The footpath can use a natural side passage for a few steps at
  // the fork. Keep the underground destination through those steps even
  // when the player leaves the footprint of the drawn Glowdeep map.
  bool near=below || mine_here(p)>=0 || p->pos.y<13;
  int k=vault_target(j);
  V goal=near ? v(k%W+.5f,HALL_Y,k/W%W+.5f) : v(MOUTH+.5f,18,59.5f);
  WalkCue cue=walk_toward(p,goal,near);
  const char *turn=fabsf(cue.turn)<.20f ? "AHEAD" : cue.turn<0 ? "LEFT" : "RIGHT";
  if(!near || (!below && p->pos.x>=55)) {
    route_line(GOLD,"%s   %s   %dM",near ? "PRISM VAULTS" : "GLOWDEEP",turn,cue.steps);
    return true;
  }
  D color=room_clear(&s,j) ? TEAL : GOLD;
  if(!hideLights && cue.steps<=9 && fabsf(p->pos.y-HALL_Y)<2.5f) needle.focus=k+1;
  if(cue.steps>5) {
    route_line(color,"%s   %s   %dM",vaultName[j],turn,cue.steps);
  } else if(room_clear(&s,j)) {
    route_line(TEAL,"%s   %s",vaultName[j],prize_name(j));
  } else {
    VaultMap map=vault_map(s.seed,j);
    int i=next_crystal(map);
    if(i==map.count) route_line(TEAL,"LIGHT REACHING THE GATE");
    else if(gold_turn(j,i)) route_line(GOLD,"GOLD TURNS TWO   SELECT FOR HINT");
    else route_line(GOLD,"%s   PRISM %d/%d   %s",vaultName[j],i+1,map.count,turn);
  }
  return true;
}
