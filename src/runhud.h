#pragma once
// During a run use the normal compass. Keep the player's pinned route
// in their notebook so it resumes after the finish panel disappears.
static void lap_time(char *out,size_t len,int ticks) {
  unsigned cs=(100u*ticks+15u)/30u;
  snprintf(out,len,"%u.%02u",cs/100,cs%100);
}
// Use the bell itself for mid-air steering. On the ground suggest
// a nearby spring if a normal standing jump cannot reach the next tier.
static D run_approach(const RunCourse *c,Player *p,D goal) {
  V b=paw_center(goal);
  if(!p->ground || b.y-p->pos.y<=(p->inv[BOOTS] ? 2.14f : 1.18f) ||
     paw_floor(stood_on(p))==SPRING_MAT) return goal;
  float best=1e6f;
  D pick=goal;
  for(int i=0;i<min(LEN(c->mat),c->springs);i++) {
    V q=paw_center(c->mat[i]);
    V leap=add(b,mul(q,-1)),walk=add(q,mul(p->pos,-1));
    if(walk.y>1.15f || walk.y< -1.15f || leap.y<1.9f ||
       leap.x*leap.x+leap.z*leap.z>36.f) continue;
    if(blocked(q) || blocked(add(q,v(0,1,0)))) continue;
    float cost=dot(walk,walk)+dot(leap,leap)*.62f;
    if(cost<best) { best=cost;pick=c->mat[i]; }
  }
  return pick;
}
// The compass already gives the horizontal bearing. A small chevron
// distinguishes a pad underfoot from one above a player's sight line.
static void race_marker(Player *cam) {
  if(!needle.race || !cam) return;
  Lens l=lens(cam);
  V spot=add(paw_center(needle.race),v(0,.55f,0));
  V d=add(spot,mul(l.eye,-1));
  float z=dot(l.forward,d);
  if(z<.22f) return;
  float x=160+focal*dot(l.right,d)/z,y=120-focal*dot(l.up,d)/z;
  if(x< -5 || x>325 || (y>70 && y<166)) return;
  int j=(int)limit(x,11,309);
  int a=y<=70 ? 69 : 176,step=y<=70 ? 1 : -1;
  for(int i=0;i<=5;i++) box(j-i-1,a+step*i-1,i*2+3,3,0x07172c);
  for(int i=0;i<=4;i++) box(j-i,a+step*i,2*i+1,1,needle.raceColor);
  box(j,a+step*3,1,1,WHITE);
}
static void race_bearing(Player *p,CourseRun r) {
  RunLap a=r.lap;
  char time[14];
  lap_time(time,sizeof time,a.ticks);
  if(r.mode>=RUN_DONE) {
    int best=run_record(&s.runs,a.origin,a.layout);
    if(r.mode==RUN_BEST) route_line(GOLD,"NEW BEST   %s SEC   %d BELLS",time,a.count);
    else if(best>=0) {
      char pace[14];lap_time(pace,sizeof pace,s.runs.best[best].ticks);
      route_line(TEAL,"FINISH   %s SEC   BEST %s",time,pace);
    } else route_line(TEAL,"FINISH   %s SEC   %d BELLS",time,a.count);
    return;
  }
  RunCourse c=live_course(a.origin);
  if(!layout_matches(&a,&c)) return;
  int visit=rung_count(a.order);
  unsigned mask=rung(a.order);
  bool home=visit>=c.count || r.mode==RUN_WAIT;
  D goal=c.origin;
  float score=1.e8f;
  for(int i=0;!home && i<c.count;i++) if(!(mask&(1u<<i))) {
    V d=add(paw_center(c.bell[i]),mul(p->pos,-1));
    float cost=dot(d,d)+.7f*fabsf(d.y);
    if(cost<score) { goal=c.bell[i];score=cost; }
  }
  D before=goal;
  if(!home) goal=run_approach(&c,p,goal);
  bool spring=goal!=before;
  needle.race=goal;
  needle.raceColor=spring ? PINK : home ? TEAL : GOLD;
  V d=add(paw_center(goal),mul(p->pos,-1));
  float yaw=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
  if(d.x*d.x+d.z*d.z>.09f) route_mark(yaw);
  int height=(int)roundf(d.y);
  const char *turn=!needle.active ? "HERE" : fabsf(yaw)>2.58f ? "BEHIND" :
                    fabsf(yaw)<.38f ? "AHEAD" : yaw<0 ? "LEFT" : "RIGHT";
  if(r.mode==RUN_WAIT) route_line(TEAL,"STAND ON CLOCK   %s",turn);
  else if(r.mode==RUN_READY) route_line(GOLD,"MOVE TO START   %u BELLS   %s",a.count,turn);
  else {
    char rise[24]="";
    if(height) snprintf(rise,sizeof rise,"  %s %d",height>0 ? "UP" : "DOWN",abs(height));
    int dist=(int)roundf(hypotf(d.x,d.z));
    route_line(a.ticks>=RUN_DURATION-300 ? PINK : needle.raceColor,
        "%s S   %d/%d   %s %s %d%s",time,visit,c.count,home ? "CLOCK" : spring ? "MAT" : "BELL",turn,dist,rise);
  }
}
static const char *foot_prompt(Player *p) {
  CourseRun r=s.runs.run[me];
  if(r.mode==RUN_NONE || r.mode>=RUN_DONE) return NULL;
  D under=stood_on(p);
  if(under && paw_floor(under)==SPRING_MAT) return "A HIGH JUMP   HOLD B TO LAND";
  if(!p->ground && s.runs.pad[me].age) return "STEER IN AIR   B LAND ON A MAT";
  if(needle.race && paw_floor(needle.race)==SPRING_MAT) return "FIND RED MAT   A LEAP   STEER AT TOP";
  if(r.mode==RUN_READY) return "TOUCH THE GOLD BELLS   RETURN HERE";
  if(r.mode==RUN_WAIT) return "L2 AT CLOCK TO CANCEL";
  if(rung_count(r.lap.order)>=r.lap.count) return "BACK TO THE CLOCK TO FINISH";
  return "ANY ORDER   STEP ON GOLD TILES";
}
