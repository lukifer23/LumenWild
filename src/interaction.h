#pragma once
// A single decision for the Y legend and the actual button. Explicit
// targets take precedence over the ground beneath the player's feet.
// The host still validates the action when its command arrives.
enum { Y_NONE, Y_SNACK, Y_PILOT, Y_TRADE, Y_GRAZER, Y_TANK, Y_ALTAR, Y_BOARD, Y_LOG, Y_COOK, Y_MUSIC, Y_ROOM, Y_COURSE, Y_SHELL, Y_POST, Y_MOON, Y_KEEPER };
typedef struct { int action, target; } Interaction;
static Interaction interaction(Player *p,Hit h,int target,int water) {
  if (sky.active || builder.on || draftMode || down(me) || s.loss ||
      riding(me) || aloft(me)) return (Interaction){0};
  if (training || s.far.time[me] || s.anglers[me].timer) return (Interaction){Y_SNACK,0};
  int k=lodge_target(p,h);
  if(k>=0) return (Interaction){Y_ROOM,k};
  if(warden_aim(p)) return (Interaction){Y_KEEPER,0};
  int pilot=pilot_talk(p);
  if (pilot>=0) return (Interaction){Y_PILOT,pilot};
  if (target>=0) {
    int kind=s.crit[target].kind;
    if (kind>=TRADER && kind!=MOTH) return (Interaction){Y_TRADE,target};
    if (grazer_id(target) && !s.far.sailing[me]) return (Interaction){Y_GRAZER,target};
  } else {
    int moon=near_moon(p->pos);
    if(moon>=0) return (Interaction){Y_MOON,moon};
    // A passable doorway can be nearer than the speaker beyond it.
    if (h.t>4 || (h.k>=0 && !solid(world[h.k]))) {
      int id=resident_contact(p,h);
      if (id>=0) return (Interaction){Y_TRADE,id};
    }
    if ((water<0 || s.anglers[me].fish) && can_cook(p,h)) return (Interaction){Y_COOK,h.k};
    if(water<0 && can_compose(p,h)) return (Interaction){Y_MUSIC,h.k};
    if(water<0 && valid_cell(h.k) && world[h.k]==RUN_CLOCK && !design_obscured(p,h) &&
       guide_aim(p)<0 && !s.far.sailing[me] && !challenging(me)) return (Interaction){Y_COURSE,h.k};
    if (can_tend(p,h)) return (Interaction){Y_TANK,h.k};
    int i=altar_focus(h);
    if (i>=0 && !challenging(me) && aimed_mob(p,h)<0) return (Interaction){Y_ALTAR,i};
    int j=turtle_focus(p);
    if (j>=0) return (Interaction){Y_SHELL,j};
    D base=letter_target(p,h);
    if(base) return (Interaction){Y_POST,(int)base};
  }
  if (!s.far.sailing[me] && !challenging(me) && track_under(p))
    return (Interaction){Y_BOARD,0};
  if (water>=0 && target<0 && aimed_mob(p,h)<0 && guide_aim(p)<0)
    return (Interaction){Y_LOG,water};
  return (Interaction){Y_SNACK,0};
}
// Use the rendered camera, including its shoulder offset and wall
// fallback. When looking at a hat put the prompt above the face.
// When looking at the torso leave the top of the character clear.
static int speaker_row(Player *cam,V pos,int upper) {
  Lens l=lens(cam);
  V d=add(add(pos,v(0,1.46f,0)),mul(l.eye,-1));
  float z=dot(l.forward,d);
  return z>.12f && focal*dot(l.up,d)>z*(120-(upper+13+151)/2) ? 151 : upper;
}
// Camera convergence and the simulation use different origins in
// shoulder view. Project the real contact point back onto the picture.
typedef struct { int x,y; } AimPixel;
static const AimPixel centerPixel={SW/2,SH/2};
static V aim_spot(Player *p,Hit h,Mob *actor,bool cast) {
  V o=eyes(p),f=dir(p);
  float depth=cast ? trace(o,f,6,false).t : h.t;
  if (actor) {
    Body b=body(actor);
    V middle=add(actor->pos,v(0,(b.low+b.high)*.5f,0));
    float entry=target_range(o,f,actor,16);
    if (entry<0) return middle; // Close-range wisp assist.
    float exit=16-target_range(add(o,mul(f,16)),mul(f,-1),actor,16);
    depth=limit(dot(add(middle,mul(o,-1)),f),entry,fmaxf(entry,exit));
  }
  return add(o,mul(f,depth));
}
static AimPixel aim_pixel(Player *cam,Player *p,Hit h,Mob *actor,bool cast) {
  if (!cam || (!actor && !cast && h.k<0)) return centerPixel;
  Lens l=lens(cam);
  if (actor && target_range(l.eye,l.forward,actor,20)>=0) return centerPixel;
  V pt=aim_spot(p,h,actor,cast);
  V d=add(pt,mul(l.eye,-1));
  float z=dot(l.forward,d);
  if (z<.1f) return centerPixel;
  int x=SW/2+(int)roundf(focal*dot(l.right,d)/z);
  int y=SH/2-(int)roundf(focal*dot(l.up,d)/z);
  return (AimPixel){max(10,min(SW-11,x)),max(10,min(SH-11,y))};
}
