#pragma once
// Visiting a neighbor never takes over an existing route unless the
// player chooses Track. Keep the chosen dish through a save, a change
// of meal, dismantling a kitchen or a longer trip across the islands.
enum { VISIT_JOB, VISIT_KITCHEN, VISIT_REPAIR, VISIT_TABLE };
typedef struct { V q; int kind,speaker,oven; } Visit;
static bool visit_route(int n) { return (unsigned)(n-VISIT_ROUTE)<DISHES; }
static bool visit_open(int d) {
  return (unsigned)d<DISHES && neighbor_on(&s,d) && !shared(d);
}
static bool can_share(int id) {
  int d=id-6;
  return visit_open(d) && nourished(me,d);
}
static Visit supper_stop(int d) {
  Player *p=self();
  if (nourished(me,d)) return (Visit){s.crit[6+d].pos,VISIT_TABLE,6+d,-1};
  int town=s.trust[0]==s.trust[1] ? p->pos.x>64.5f : s.trust[1]>s.trust[0];
  if(!cook_ready(&s,d)) {
    int who=6+2*town+(projects[s.trust[town]].role==BAKER);
    return (Visit){s.crit[who].pos,VISIT_JOB,who,-1};
  }
  Visit stop={v(lane_x(7+2*town)+.5f,18,61.5f),VISIT_REPAIR,-1,-1};
  float best=1e6f;
  // Start with the four known ovens, then consider active kitchens
  // around the camera. Never scan an entire island for a home oven.
  int local=yards.revision==terrainRevision && yards.width==W ? yards.stoves : 0;
  for(int i=0;i<4+local;i++) {
    int k=i>=4 ? yards.ovens[i-4] : idx(lane_x(7+2*(i/2))-(i&1),18,i%2 ? 66 : 58);
    if (!oven(world[k]) || pie_yield(k)!=3) continue;
    V q=v(k%W+.5f,k/(W*W)+.5f,k/W%W+.5f);
    float score=dist(p->pos,q);
    if (world[k]!=OVEN) score+=6;
    if (score>=best) continue;
    stop=(Visit){q,VISIT_KITCHEN,-1,k};best=score;
  }
  return stop;
}
static void supper_bearing(Player *p) {
  int d=tracking-VISIT_ROUTE;
  if (!visit_open(d)) { tracking=0;return; }
  Visit visit=supper_stop(d);
  V q=visit.q;
  float dx=q.x-p->pos.x,dz=q.z-p->pos.z;
  if (dx*dx+dz*dz>.16f) route_mark(remainderf(atan2f(dx,-dz)-p->yaw,2*PI));
  int steps=(int)hypotf(dx,dz);
  if (visit.kind==VISIT_TABLE)
    route_line(dishes[d].color,"TAKE %s TO %s   %dM",dishes[d].name,resident(visit.speaker),steps);
  else if (visit.kind==VISIT_JOB) {
    const Project *job=request(s.crit+visit.speaker);
    if(job) route_line(GOLD,"%s %dM   %d %s   FOR %s",resident(visit.speaker),steps,
                          job->deal.cost,names[job->deal.pay],dishes[d].name);
  } else if (visit.kind==VISIT_KITCHEN) {
    const Dish *dish=dishes+d;
    int item=!p->inv[BOARD] ? BOARD : p->inv[dish->a]<dish->na ? dish->a :
             dish->b && p->inv[dish->b]<dish->nb ? dish->b : 0;
    if (s.mode!=2 && item) {
      int need=item==BOARD ? 1 : item==dish->a ? dish->na : dish->nb;
      route_line(GOLD,"%s   %s %d/%d   OVEN %dM",dish->name,names[item],p->inv[item],need,steps);
    } else if (s.mode!=2 && d==REEF_POT && !s.anglers[me].fish)
      route_line(GOLD,"REEF POT   CATCH A FISH   KEEP A SEED");
    else route_line(dish->color,"OVEN %dM   %s %s",steps,world[visit.oven]==OVEN ?
                    "Y COOK" : world[visit.oven]==READY ? "L2 COLLECT THEN" : "BAKING   THEN",dish->name);
  } else route_line(GOLD,"FIX BAKERY %dM OR BUILD A BAKEHOUSE",steps);
}
static void leave_build(void);
static void track_visit(int d) {
  if (!visit_open(d)) { warn("NO VISIT ON THIS ISLAND");return; }
  tracking=tracking==VISIT_ROUTE+d ? 0 : VISIT_ROUTE+d;
  if (tracking && builder.on) leave_build();
  else openpage(PLAY);
  self()->ttl=0;freeze=1;
}
