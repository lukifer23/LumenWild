#pragma once
// Draw only visible parts of the proposed shape. Interpolate inverse depth
// along screen-space edges, using the same projection as terrain and sprites.
typedef struct { float x, y, z; } Corner;
static void preview_edge(Corner a, Corner b, D color) {
  if (a.z < .25f || b.z < .25f)
    return;
  int n = 1 + (int)fmaxf(fabsf(a.x-b.x),fabsf(a.y-b.y));
  for (int i = 0; i <= n; i++) {
    float t = i / (float)n;
    int x = a.x + (b.x-a.x)*t, y = a.y + (b.y-a.y)*t;
    if ((unsigned)x >= SW || (unsigned)y >= SH)
      continue;
    float z = 1 / ((1-t)/a.z + t/b.z);
    if (z <= depth[y][x] + .045f)
      pixels[y][x] = mix(pixels[y][x],color,196);
  }
}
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
  if (ang.timer) {
    Lens l=lens(cam);
    V start=add(eyes(p),add(mul(dir(p),.55f),v(.19f*cosf(p->yaw),-.19f,.19f*sinf(p->yaw))));
    V end=add(float_pos(ang.cell),v(0,.17f,0));
    Corner prev={0};
    for (int j=0;j<=12;j++) {
      float t=j/12.f;
      V q=add(mul(start,1-t),mul(end,t));
      q.y-=t*(1-t)*(ang.timer<=REEL_TICKS ? .1f : .73f);
      V d=add(q,mul(l.eye,-1));
      float z=dot(d,l.forward);
      Corner c=z<.25f ? (Corner){0} :
        (Corner){160+195*dot(l.right,d)/z,120-195*dot(l.up,d)/z,z};
      preview_edge(prev,c,WHITE);
      prev=c;
    }
    return;
  }
  if (s.mode!=2 && !p->inv[p->belt[p->slot]] && pattern==SINGLE) return;
  if (p->mine || s.loss || p->cool || stroke.intent)
    return;
  Hit h = build_hit(p,aim(p),pattern);
  if (cast_cell(p,h)>=0 || attack_target(p,h)>=0 || (mining && punch)) return;
  if (gate_aim(p,h)>=0) return;
  if (h.k>=0 && (world[h.k]==SPROUT || world[h.k]==BLOOM)) return;
  Plan plan = facing_plan(p,h,pattern,buildTurns);
  if (!plan.n && h.k>=0 && world[h.k]==STEPS && plan.shape>=GARDEN) return;
  if (!plan.n && !plan.error)
    return;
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
  for (int i = 0; i < plan.n; i++) {
    int k = plan.cells[i];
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
          preview_edge(corners[n^bit], corners[n], plan.shape>=GARDEN && !plan.error ? tint[plan.blocks[i]] : color);
    }
  }
  if (plan.error || plan.shape) {
    char label[44];
    if (plan.missing)
      snprintf(label,sizeof label,"NEED %d MORE %s",plan.shortage,names[plan.missing]);
    else if (plan.error)
      snprintf(label,sizeof label,"L2 BUILD   %s",plan.error);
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
    int y=builder.on ? (reserved ? 65 : 34) : training || (reserved && guide && pinnedRecipe>=0) ? 154 :
          reserved ? (guide ? 67 : 50) : 34;
    caption(y,color,label);
  }
}
