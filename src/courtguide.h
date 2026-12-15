#pragma once
// The plank goes in the empty cube above the blue tile. Either the
// top of the tile or the end of an existing plank is a valid support.
static const char *weir_prompt(Player *p,Hit h) {
  if(h.k<0 || builder.on || !locked_court(WEIR) || p->mine ||
     abs(h.k%W-px[WEIR])>1 || abs(h.k/W%W-pz[WEIR]-5)>2) return NULL;
  for(int z=4;z<=6;z++) {
    int k=court_cell(WEIR,0,-1,z);
    if(h.prev==k && build_surface(world[h.k])) {
      if(!p->inv[BOARD]) return "DOWN   CRAFT PLANKS";
      if(p->belt[p->slot]!=BOARD) return "X PACK   EQUIP PLANKS";
      if(pattern!=SINGLE) return "START L1   CHOOSE SINGLE";
      Plan site=facing_plan(p,h,SINGLE,0);
      if(site.error || site.n!=1 || site.cells[0]!=k) return "CLEAR THE BLUE TILE";
      return "L2 SET BRIDGE PLANK";
    }
  }
  for(int z=4;z<=6;z++) {
    int k=court_cell(WEIR,0,-1,z);
    if(h.k==k-W*W && world[h.k]==TILES) return "AIM DOWN AT THE BLUE TILE";
    if(h.k==k && world[k]==BOARD)
      return deck_count()<3 ? "PLANK SET   AIM AT NEXT BLUE TILE" : "LOOK UP TO THE BELL";
  }
  return NULL;
}
// Keep the selected goal in charge. Walking past a different court on
// the way to a parcel or an outing should leave that compass intact.
static bool court_guide(Player *p,int i) {
  if(i<0 || s.loss || boon(i)) return false;
  if(tracking && tracking!=3 && chart_destination()!=i) return false;
  bool active=tracking && !hideLights && !p->fly && !s.far.sailing[me];
  bool locked=locked_court(i),bridge=locked && i==WEIR && deck_count()<3;
  bool wet=get(p->pos)==SEA || get(eyes(p))==SEA;
  int number=locked && i==ECHO ? bells_lit(i)+1 : 1;
  int k=locked ? bell(i,number) : court_cell(i,0,0,0);
  int h=s.court[i];
  bool plugged=false;
  if(bridge) {
    // Build away from the player first. The last board can otherwise
    // cover the far tile when looking down from the bank.
    for(int z=6;z>=4;z--) {
      int hole=court_cell(i,0,-1,z);
      if(world[hole]==BOARD) continue;
      plugged=world[hole]!=AIR;
      k=plugged ? hole : court_cell(i,0,-2,z);
      break;
    }
  }
  V q=trail_point(k);
  bool canRing=(i!=FROST || p->pos.y>=h+6) && (i!=PEARL || get(eyes(p))==SEA);
  bool possible=(!locked || canRing) && (!bridge || p->ground) &&
                dist(eyes(p),q)<5.95f && trace(eyes(p),add(q,mul(eyes(p),-1)),1.01f,USE_RAY).k==k;
  if(active) {
    needle.focus=k+1;
    if(possible || (i==PEARL && wet)) {
      walk_toward(p,q,-1);
      needle.arriving=possible;
    } else if(locked && (bridge || i==ECHO || i==PEARL)) {
      V bank=v(px[i]+.5f,h,pz[i]+.5f+outward(i)*3);
      if(hypotf(bank.x-p->pos.x,bank.z-p->pos.z)<.18f) walk_toward(p,q,-1);
      else walk_toward(p,bank,0);
    } else walk_toward(p,q,1);
  }
  if(!locked) {
    if(i==PEARL && wet) route_line(TEAL,"BELL LIT   HOLD A TO SURFACE");
    else route_line(TEAL,"%s   L2 TAKE GOLD SEAL",courts[i]);
  } else if(i==ECHO) route_line(GOLD,"ECHO HALL   L2 RING %d OF 3",number);
  else if(bridge) {
    int count=deck_count();
    if(plugged) route_line(GOLD,"R2 CLEAR THE CHANNEL   PLANKS %d/3",count);
    else if(!p->inv[BOARD]) route_line(GOLD,"DOWN CRAFT PLANKS   CEDAR WEIR %d/3",count);
    else if(p->belt[p->slot]!=BOARD) route_line(GOLD,"EQUIP PLANKS   CEDAR WEIR %d/3",count);
    else if(pattern!=SINGLE) route_line(GOLD,"START L1   USE SINGLE   PLANKS %d/3",count);
    else route_line(GOLD,"L2 PLANK THE BLUE TILES   %d/3",count);
  } else if(possible || i==WEIR) route_line(GOLD,"%s   L2 RING THE BELL",courts[i]);
  else if(i==PEARL && wet) route_line(GOLD,"HOLD B TO DIVE   L2 RING   A SURFACE");
  else route_line(GOLD,"%s   %s",courts[i],trials[i]);
  return true;
}
