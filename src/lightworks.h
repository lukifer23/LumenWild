#pragma once
// A lit prism sends the beam in the direction of its arrow. Every
// sender is visited at most once. Two lamps can feed one prism, and a
// disconnected loop cannot light itself. All machines derive the path
// from blocks alone, with no save timers or per-frame actor queries.
static bool passes_light(int k) {
  int a=world[k];
  if(a==AIR || a==GLASS || a==STEPS || a==SEA || a==SPROUT || a==BLOOM) return true;
  if(!open_door(a)) return false;
  // A controlled door's brass grille absorbs light in both positions.
  // This keeps a gate from feeding back through its own opening.
  int head=k+(a==OPEN_TOP ? 1 : 2)*W*W;
  return !valid_cell(head) || !receiver(world[head]);
}
static void trace_lights(void) {
  if(lightGrid.current && lightGrid.revision==terrainRevision) return;
  lightGrid.revision=terrainRevision;
  lightGrid.current=true;
  int queue[LIGHT_LIMIT],n=0;
  memset(lightGrid.distance,0,lightGrid.count);
  for(int i=0;i<lightGrid.count;i++) {
    lightGrid.lit[i]=projector(world[lightGrid.cells[i]]);
    if(lightGrid.lit[i]) queue[n++]=i;
  }
  for(int j=0;j<n;j++) {
    int i=queue[j],k=lightGrid.cells[i],d=optic_face(world[k]);
    int x=k%W,z=k/W%W;
    for(int step=1;step<=LIGHT_SPAN;step++) {
      x+=glowX[d];z+=glowZ[d];
      if((unsigned)x>=(unsigned)W || (unsigned)z>=(unsigned)W) break;
      k+=glowX[d]+W*glowZ[d];
      if(passes_light(k)) { lightGrid.distance[i]=2*step+1;continue; }
      lightGrid.distance[i]=2*step-1; // Stop on the near face, never inside.
      if(prism(world[k]) || receiver(world[k])) {
        int to=light_slot(k);
        if(to<lightGrid.count && lightGrid.cells[to]==k && !lightGrid.lit[to]) {
          lightGrid.lit[to]=1;
          if(prism(world[k])) queue[n++]=to;
        }
      }
      break;
    }
  }
}
static bool lit_part(int k) {
  int i=light_slot(k);
  if(i==lightGrid.count || lightGrid.cells[i]!=k) return false;
  trace_lights();
  return lightGrid.lit[i]!=0;
}
static bool light_control(int k) {
  int a=world[k];
  int head=k+(a==DOOR || a==OPEN_DOOR ? 2 : 1)*W*W;
  return valid_cell(head) && world[head]==SENSOR_ON && lit_part(head);
}
#include "vaultplay.h"
static void use_light(Player *p,int k) {
  int j=vault_at(k);
  if(j>=0) { turn_crystal(p,k,j);return; }
  int a=world[k];
  if(receiver(a)) {
    msg(p,a==SENSOR_WAIT ? "CLEAR THE DOORWAY" : lit_part(k) ?
        "LIT   ABOVE A DOOR OR MUSIC BOX" : "AIM A BEAM INTO THIS RECEIVER");
    return;
  }
  int next=face_light(a,1);
  if(!change(k,next)) { msg(p,"BUSY   TRY AGAIN");return; }
  char note[44];
  snprintf(note,sizeof note,"%s   %s   %s",names[a],bearing_name[optic_face(next)],
           lit_part(k) ? "L2 TURN" : "NEEDS A BEAM");
  msg(p,note);
  p->ttl=31;
}
static void remove_light(Player *p,int k) {
  int stash=light_core(world[k]);
  if(s.mode!=2 && (p->inv[BOARD]>=999 || p->inv[stash]>=999)) {
    msg(p,"FREE PACK SPACE FOR BOTH PARTS");
    return;
  }
  if(!change(k,mined_space(k))) return;
  if(s.mode!=2) {
    give(p,BOARD,1);
    give(p,stash,1);
    char note[44];
    snprintf(note,sizeof note,"+1 PLANK   +1 %s",names[stash]);
    msg(p,note);
  }
  p->score++;
}
// All three changes to a receiver and its door belong in the same
// authoritative update. If the edit budget runs out, retry next tick.
// A cut beam never shuts a door through a body. Remember a pending
// close in the block so quitting in the doorway is safe too.
static void drive_receivers(void) {
  if(!lightGrid.count) return;
  static D settledAt;
  static bool waiting;
  if(!waiting && lightGrid.current && settledAt==terrainRevision) return;
  trace_lights();
  waiting=!drive_halls();
  for(int i=0;i<lightGrid.count;i++) {
    int k=lightGrid.cells[i],a=world[k];
    if(!receiver(a) || vault_at(k)>=0) continue;
    int out=lightGrid.lit[i] ? SENSOR_ON : SENSOR;
    if(a==SENSOR && out==SENSOR) continue;
    int under=k-W*W,base=under-W*W;
    bool pair=base>=0 && (world[base]==DOOR || world[base]==OPEN_DOOR) &&
              world[under]==world[base]+1;
    bool playerBox=under>=0 && (world[under]==MUSIC_BOX || world[under]==MUSIC_ON);
    int want=out==SENSOR_ON ? OPEN_DOOR : DOOR;
    int music=out==SENSOR_ON ? MUSIC_ON : MUSIC_BOX;
    bool move=pair && world[base]!=want;
    bool play=playerBox && world[under]!=music;
    if(move && want==DOOR) {
      int x=k%W,y=base/(W*W),z=k/W%W;
      if(site_occupant(x,y,z,x,y+1,z)) {
        move=false;
        out=SENSOR_WAIT;
        waiting=true;
      }
    }
    if(nc+(out!=a)+2*move+play>LEN(changes)) { waiting=true;continue; }
    if(move) {
      edit_cell(base,want,true);
      edit_cell(under,want+1,true);
    }
    if(play) edit_cell(under,music,true);
    if(a!=out) edit_cell(k,out,true);
  }
  settledAt=terrainRevision;
}
