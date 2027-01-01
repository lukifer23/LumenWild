#pragma once
// Sweep a thin line over the actual footprint. Existing walls, other
// players and terrain clip the light just like a placement outline.
static void raise_light(Player *cam) {
  D age=s.tick-raising.tick;
  if (age>=14 || raising.n<7 || raising.width!=W || raising.seed!=s.seed) return;
  float t=(age+limit(renderFraction,0,1))/14.f;
  float y=raising.low+(raising.high-raising.low+1)*(raising.reverse ? 1-t : t);
  Lens l=lens(cam);
  D col=raising.reverse ? 0xffad78 : mix(GOLD,TEAL,(int)(255*t));
  for(int i=0;i<raising.n;i++) {
    int k=raising.cells[i];
    if (k/(W*W)!=fl(y)) continue;
    Corner points[4];
    for(int j=0;j<4;j++) {
      V p=v(k%W+(j&1),y,k/W%W+(j>>1));
      V d=add(p,mul(l.eye,-1));
      float z=dot(d,l.forward);
      points[j]=z<.25f ? (Corner){0} :
          (Corner){160+focal*dot(l.right,d)/z,120-focal*dot(l.up,d)/z,z};
      if(j&1) preview_edge(points[j^1],points[j],col);
      if(j&2) preview_edge(points[j^2],points[j],col);
    }
  }
}
#include "fracture.h"
static void preview(Player *cam) {
  Player *p = self();
  Angler ang=s.anglers[me];
  if (p->mine && !s.loss) { fractures(cam,p,aim(p)); return; }
  if (ang.timer) return;
  if (s.mode!=2 && !p->inv[p->belt[p->slot]] && (!builder.on || pattern==SINGLE)) return;
  if (p->mine || s.loss || p->cool || stroke.intent)
    return;
  Hit h = build_hit(p,aim(p),pattern);
  if(!builder.on && inside_hollow(&s,h.k)) return;
  if(!builder.on && h.k>=0 && (in_halls(h.k%W,h.k/(W*W),h.k/W%W) || in_under(h.k%W,h.k/(W*W),h.k/W%W))) return;
  if(delver_aim(p)) return;
  if (!builder.on && h.k>=0 && line_reservation(h.k%W,h.k/(W*W),h.k/W%W)) return;
  if (cast_cell(p,h)>=0 || attack_target(p,h)>=0 || (mining && punch)) return;
  if (gate_aim(p,h)>=0 || (!builder.on && turtle_focus(p)>=0) || clip_shells(eyes(p),dir(p),h.t)<h.t) return;
  if (h.k>=0 && (world[h.k]==SPROUT || world[h.k]==BLOOM)) return;
  Plan plan = place_against(p,h,pattern,buildTurns,clockModifier);
  // On a finished post the sign prompt is more useful than a warning
  // that the same spot cannot hold a second plan.
  if(!builder.on && plan.error && letter_target(p,h)) return;
  // Racing always owns the foreground. During a result banner, leave
  // valid builds available but keep rejected footprints off the finish.
  if(!builder.on && s.runs.run[me].mode && (running_course(me) || plan.error)) return;
  if (!plan.n && h.k>=0 && world[h.k]==STEPS && plan.shape>=GARDEN) return;
  if (!plan.n && !plan.error)
    return;
  // After a plan lands, the same aim often sees the ground through
  // its doorway. A completed footprint is not a new failed placement.
  if (plan.error && plan.n && plan.shape>=GARDEN) {
    int same=0;
    while(same<plan.n && world[plan.cells[same]]==plan.blocks[same]) same++;
    if (same==plan.n) return;
  }
  // A close wall is still a valid mining target. A red preview of
  // a block inside our own body would suggest that R2 is blocked too.
  // L2 still checks the plan and reports the obstruction on use.
  if (plan.error && plan.shape==SINGLE && plan.n==1) {
    int k=plan.cells[0];
    if (intersects_player(p->pos,k%W,k/(W*W),k/W%W)) return;
  }
  D color = plan.error ? PINK : TEAL;
  V o = eyes(cam), f = dir(cam), r = v(cosf(cam->yaw),0,sinf(cam->yaw)),
    up = v(-r.z*sinf(cam->pitch),cosf(cam->pitch),r.x*sinf(cam->pitch));
  for (int i = 0; i < plan.n+(plan.obstacle!=0); i++) {
    // The blocked cell may be a low branch in a hollow room, outside
    // the actual material list. Mark it last, clipped by normal depth.
    int k=i==plan.n ? abs(plan.obstacle)-1 : plan.cells[i];
    D edge=i==plan.n ? (s.tick%30<15 ? GOLD : WHITE) :
           plan.shape>=GARDEN && !plan.error ? tint[plan.blocks[i]] : color;
    V base = v(k%W, k/(W*W), k/W%W);
    Corner corners[8];
    for (int n = 0; n < 8; n++) {
      V offset = v(n&1, (n>>1)&1, (n>>2)&1);
      V d = add(add(base,offset),mul(o,-1));
      float z = dot(f,d);
      corners[n] = z < .25f ? (Corner){0} :
          (Corner){160+195*dot(r,d)/z,120-195*dot(up,d)/z,z};
      for (int bit = 1; bit <= 4; bit *= 2)
        if (n & bit)
          preview_edge(corners[n^bit], corners[n], edge);
    }
  }
  if (plan.error || plan.shape) {
    char label[44];
    if (plan.error) plan_problem(&plan,label,sizeof label);
    else if(plan.shape==TURN_GLASS || plan.shape==BEAM_LAMP)
      snprintf(label,sizeof label,"L2 %s   %s",shapes[plan.shape],bearing_name[optic_face(plan.blocks[0])]);
    else if(plan.shape==LIGHT_CATCH) snprintf(label,sizeof label,"L2 MOUNT RECEIVER");
    else if (plan.shape>=GARDEN)
      snprintf(label,sizeof label,"L2 %s  %d BLOCKS",shapes[plan.shape],plan.n);
    else
      snprintf(label,sizeof label,"L2 %s  %d %s",shapes[plan.shape],plan.n,names[plan.item]);
    int w = 14 + 6 * strlen(label);
    // Save status, food, air and bait share the first row. Do not
    // draw a building error under one of them or a route / wave banner.
    bool reserved=ang.airUsed || p->belt[p->slot]==BEAN || diskFault || writer.thread ||
                  (w>=170 && (showfps || client || listenfd>=0)) || (w>=252 && sprintOn) ||
                  (p->food<=2 && (s.mode==0 || s.mode==3));
    bool guide=tracking || court_at(fl(p->pos.x),fl(p->pos.z))>=0;
    int y=builder.on ? (reserved ? 65 : 34) : training || (reserved && guide && has_pin()) ? 154 :
          reserved ? (guide ? 67 : 50) : 34;
    caption(y,color,label);
  }
}
