#pragma once
// Sky Trails runs only in solo play. Title routes use their own unsaved
// island. The keeper route uses the player's actual island and position.
enum { TOUR_COUNT=4, HOME_RUN=4, MAX_GATES=16, FLIGHT_LIMIT=30*150 };
typedef struct {
  const char *name,*feature;
  int gates,gold,silver;
  float radius;
  D color;
  // Launch, then successive gate centres, in (X, height, Z).
  U path[MAX_GATES+1][3];
} Circuit;
static const Circuit circuits[]={
  {"LANTERN LOOP","BROAD TURNS ABOVE CAMP",8,16,25,2.85f,0xffac49,
   {{64,28,82},{64,28,65},{64,28,47},{77,29,34},{94,30,42},
    {98,30,62},{91,28,82},{79,28,93},{64,28,82}}},
  {"SUNFIN SKIM","DIVE ALONG THE COAST",10,21,33,2.6f,0x59dedd,
   {{66,30,68},{66,26,86},{68,24,103},{82,21,115},{100,22,114},
    {115,22,102},{117,24,83},{109,29,68},{95,32,58},{80,30,62},{66,30,68}}},
  {"FROSTLINE","CLIMBS AND SWITCHBACKS",11,24,37,2.35f,0x94ccff,
   {{45,29,62},{45,30,44},{32,34,29},{22,38,16},{40,40,10},
    {61,38,14},{76,34,27},{66,31,41},{51,32,32},{32,35,40},
    {27,32,56},{45,29,62}}},
  {"EMBER SPIRAL","THREAD THE FIGURE EIGHT",12,26,39,2.15f,0xff8163,
   {{64,33,63},{78,31,50},{91,34,38},{106,37,51},{97,33,68},
    {79,30,73},{64,28,63},{49,31,51},{32,35,51},{21,33,66},
    {32,29,82},{50,31,78},{64,33,63}}},
  {"KEEPER CIRCUIT","OVER YOUR OWN ISLAND",15,36,53,2.55f,0xe2a4ff,
   {{64,29,64},{50,29,45},{32,32,29},{22,38,16},{46,37,13},
    {69,35,19},{88,37,22},{101,36,27},{99,34,51},{88,31,66},
    {93,30,86},{97,32,107},{74,29,110},{53,30,100},{43,32,82},{64,29,64}}}
};
enum { SKY_VERSION=0x32594b53, TAIL_POINTS=18, SAMPLE_TICKS=6,
       FLIGHT_SAMPLES=1+FLIGHT_LIMIT/SAMPLE_TICKS };
typedef struct { uint16_t split[MAX_GATES]; } FlightTime;
// Only record positions on the four fixed courses. Their islands are
// disposable. A Keeper route can change as the player builds new towers.
typedef struct { uint16_t x,y,z; } FlightPoint;
typedef struct { FlightPoint point[FLIGHT_SAMPLES]; } FlightPath;
typedef struct {
  D version;
  FlightTime best[LEN(circuits)];
  FlightPath path[TOUR_COUNT];
  D hash;
} Logbook;
_Static_assert(sizeof(Logbook)<20*1024,"small profile file");
_Static_assert(FLIGHT_LIMIT%SAMPLE_TICKS==0,"last flight sample");
typedef struct { V center,normal; } SkyGate;
typedef struct {
  bool active,paused,over,waiting,assist,record,writeFailed,align;
  int course,next,ticks,flash,boost,impact,delta;
  V speed;
  SkyGate gates[MAX_GATES+1];
  FlightTime lap;
  FlightPath path;
  V tail[2][TAIL_POINTS];
  int trail;
} SkyRun;
static SkyRun sky;
static Logbook times;
static bool assistFlight=true,showGhost=true,pendingTime;
static int selectedCourse;
static int best_ticks(int i) { return times.best[i].split[circuits[i].gates-1]; }
static int flight_rank(int course,int ticks) {
  const Circuit *r=circuits+course;
  return ticks<=0 || ticks>FLIGHT_LIMIT ? 0 : ticks<=30*r->gold ? 3 : ticks<=30*r->silver ? 2 : 1;
}
static const char *medals[]={"UNFLOWN","BRONZE","SILVER","GOLD"};
static const D metal[]={DIM,0xff9a61,0xd0e2ff,GOLD};
static int wings_won(void) {
  int n=0;
  for (int j=0;j<TOUR_COUNT;j++) n+=best_ticks(j)!=0;
  return n;
}
static FlightPoint flight_point(V u) {
  return (FlightPoint){roundf(u.x*64),roundf(u.y*64),roundf(u.z*64)};
}
static V flight_pos(FlightPoint p) { return v(p.x/64.f,p.y/64.f,p.z/64.f); }
// Samples describe an animation only. Never feed replay data back into
// encounters, the pilot, gate tests or the island.
static V replay_pos(int id,float tick) {
  int last=best_ticks(id);
  const FlightPoint *path=times.path[id].point;
  if (tick<=0) return flight_pos(path[0]);
  if (tick>=last) return flight_pos(path[(last+SAMPLE_TICKS-1)/SAMPLE_TICKS]);
  int i=(int)tick/SAMPLE_TICKS;
  float f=(tick-i*SAMPLE_TICKS)/min(SAMPLE_TICKS,last-i*SAMPLE_TICKS);
  return add(mul(flight_pos(path[i]),1-f),mul(flight_pos(path[i+1]),f));
}
static void load_times(void) {
  Logbook tmp;
  pendingTime=prismSail=false;
  times=(Logbook){.version=SKY_VERSION};
  if (!profile_read("sky-trails",&tmp,sizeof tmp) || tmp.version!=SKY_VERSION ||
      tmp.hash!=digest((const U *)&tmp,offsetof(Logbook,hash))) return;
  for (int i=0;i<LEN(circuits);i++) {
    int last=0;
    bool valid=true;
    for (int j=0;j<circuits[i].gates;j++) {
      int tick=tmp.best[i].split[j];
      if (tick<=last || tick>FLIGHT_LIMIT) valid=false;
      last=tick;
    }
    if (valid && i<TOUR_COUNT) {
      int n=(last+SAMPLE_TICKS-1)/SAMPLE_TICKS;
      for (int j=0;j<=n;j++) {
        FlightPoint p=tmp.path[i].point[j];
        if (p.x>=64*W || p.y>=64*H || p.z>=64*W) valid=false;
      }
      if (valid) times.path[i]=tmp.path[i];
    }
    if (valid) times.best[i]=tmp.best[i];
  }
  prismSail=wings_won()==TOUR_COUNT;
}
static bool flush_times(void) {
  if (pendingTime && profile_write("sky-trails",&times,sizeof times)) pendingTime=false;
  return !pendingTime;
}
static void record_lap(void) {
  int prior=best_ticks(sky.course);
  if (!prior || sky.ticks<prior) {
    times.best[sky.course]=sky.lap;
    if (sky.course<TOUR_COUNT) times.path[sky.course]=sky.path;
    times.hash=digest((const U *)&times,offsetof(Logbook,hash));
    prismSail=wings_won()==TOUR_COUNT;
    sky.record=pendingTime=true;
  }
  sky.writeFailed=!flush_times();
}
static V pilot_center(Player *p) { return add(p->pos,v(0,.94f,0)); }
static bool keeper_available(void) {
  return !client && listenfd<0 && (s.mode==2 || badges()==6) && !down(me) && !s.loss;
}
// Lift a gate above roofs and custom buildings. Reject a course if even
// its centre would be above the build limit. Never excavate a launch pad.
static bool prepare_circuit(int course,SkyGate *gates) {
  const Circuit *r=circuits+course;
  for (int i=0;i<=r->gates;i++) {
    const U *cell=r->path[i];
    int x=cell[0],z=cell[2],y=cell[1];
    for (int u=x-3;u<=x+3;u++) for (int w=z-3;w<=z+3;w++)
      y=max(y,skyline[u+w*W]+4);
    if (y>H-4) return false;
    V center=v(x+.5f,y,z+.5f);
    const U *prev=r->path[i ? i-1 : r->gates-1];
    V normal=v(x-prev[0],0,z-prev[2]);
    float length=sqrtf(dot(normal,normal));
    if (length<5) return false;
    gates[i]=(SkyGate){center,mul(normal,1/length)};
  }
  // A short tower or a tree between two clear gates can still catch a
  // descending pilot. Check the whole corridor, including diagonal turns.
  for (int i=1;i<=r->gates;i++) {
    V *a=&gates[i-1].center,*b=&gates[i].center;
    int n=2*max(abs((int)(a->x-b->x)),abs((int)(a->z-b->z)));
    int low=0;
    for (int j=0;j<=n;j++) {
      float u=j/(float)n;
      int x=fl(a->x+(b->x-a->x)*u),z=fl(a->z+(b->z-a->z)*u);
      for (int dx=-1;dx<=1;dx++) for (int dz=-1;dz<=1;dz++)
        low=max(low,skyline[x+dx+(z+dz)*W]+3);
    }
    if (low>H-4) return false;
    a->y=fmaxf(a->y,low);
    b->y=fmaxf(b->y,low);
  }
  float launch=fmaxf(gates[0].center.y,gates[r->gates].center.y);
  gates[0].center.y=gates[r->gates].center.y=launch;
  return true;
}
static void reset_flight(void) {
  racing=false;
  sky=(SkyRun){0};
  pilotBank=pilotPitch=pilotBoost=0;
}
static void trial_map(int i) {
  if (savefile[0] || client || listenfd>=0) return;
  selectedCourse=(i+TOUR_COUNT)%TOUR_COUNT;
  reset_flight();
  generate(1701+selectedCourse,2);
  openpage(SKY_MAP);
  if (!prepare_circuit(selectedCourse,sky.gates)) warn("CHECK FLIGHT PATH");
}
static bool island_trial(void) { return sky.active && sky.course==HOME_RUN; }
static void leave_trial(void) {
  bool local=island_trial();
  int i=sky.course;
  reset_flight();
  if (local) {
    openpage(PLAY);
    msg(self(),"FLIGHT ON   UP TO LAND");
  } else trial_map(i);
  freeze=1;
}
static bool fly_circuit(int i) {
  bool home=i==HOME_RUN;
  if (client || listenfd>=0 || (home ? !savefile[0] || !keeper_available() :
      savefile[0] || (unsigned)i>=TOUR_COUNT)) return false;
  if (home && s.anglers[me].timer) { warn("REEL IN YOUR LINE FIRST"); return false; }
  if (!home) {
    generate(1701+i,2);
    s.tick=((int[]){1700,2500,1800,4550})[i];
    s.outfit[0]=i;
  }
  SkyGate route[MAX_GATES+1]={0};
  if (!prepare_circuit(i,route)) { warn("TOO HIGH   CLEAR THE SKY ABOVE THE COURSE"); return false; }
  reset_flight();
  memcpy(sky.gates,route,sizeof route);
  sky.course=i;
  sky.active=racing=true;
  sky.assist=assistFlight;
  sky.waiting=true;
  sky.next=home ? 0 : 1;
  Player *p=self();
  if (!home) {
    SkyGate first=sky.gates[0];
    p->pos=add(first.center,v(0,-.94f,0));
    sky.path.point[0]=flight_point(first.center);
    V d=add(sky.gates[1].center,mul(first.center,-1));
    p->yaw=atan2f(d.x,-d.z);
    p->pitch=0;
    memset(motion,0,sizeof motion);
    memset(in,0,sizeof in);
    for (int j=0;j<N;j++) in[j].slot=-1;
  }
  p->fly=1;
  p->mine=p->ground=0; p->vy=0;
  p->ttl=0;
  swing=windup=followThrough=equipDip=offering=0;
  struck=placed=0;
  mining=false;
  openpage(PLAY);
  freeze=1;
  return true;
}
static void choose_circuit(int dy,int dx,int ok,int back,int tab) {
  if (back) { front(); freeze=1; return; }
  if (tab) assistFlight=!assistFlight;
  if (dy || dx) trial_map(selectedCourse+(dy ? dy : dx));
  if (ok) fly_circuit(selectedCourse);
}
static bool trial_button(int b) {
  if (!sky.active || page!=PLAY) return false;
  if (sky.over || sky.paused) {
    if (b==1) leave_trial();
    else if (sky.paused && b==4 && !island_trial()) showGhost=!showGhost;
    else if (sky.over && b==2 && sky.writeFailed) sky.writeFailed=!flush_times();
    else if (sky.paused && (b==0 || b==6)) {
      sky.paused=false;
      freeze=1;
      idleTracking=false;
    } else if ((sky.over && b==0) || (sky.paused && b==2)) {
      if (!fly_circuit(sky.course)) leave_trial();
    } else if (sky.over && b==3 && !island_trial()) {
      trial_map(sky.course+1);
      freeze=1;
    }
    return true;
  }
  if (b==6) {
    sky.paused=true;
    next=(Cmd){.slot=-1};
    freeze=1;
  } else if (b==2) sky.align=true;
  else if (b==3) sky.assist=assistFlight=!sky.assist;
  else if (b==0 || b==10) next.bits|=JUMP;
  else if (b==1 || b==9) next.bits|=DOWN;
  else if (b==14) next.bits|=DIG;
  else if (b==13) next.bits|=USE;
  return true;
}
// Intersect the pilot's path with the gate plane. A narrow depth margin
// permits a gentle approach from the side. A near miss outside the rim
// never grants the next gate.
static bool through_gate(SkyGate g,float radius,V a,V b) {
  V u=add(a,mul(g.center,-1)),v=add(b,mul(g.center,-1));
  float x=dot(u,g.normal),y=dot(v,g.normal);
  if (fminf(x,y)>.36f || fmaxf(x,y)<-.36f) return false;
  float f=fabsf(x-y)>.0001f ? limit(x/(x-y),0,1) : 1;
  V at=add(mul(u,1-f),mul(v,f));
  float along=dot(at,g.normal);
  return dot(at,at)-along*along<radius*radius;
}
static V gate_delta(Player *p) {
  return add(sky.gates[sky.next].center,mul(pilot_center(p),-1));
}
static float gate_angle(Player *p,V d) {
  if (fabsf(d.x)+fabsf(d.z)<.03f) return 0;
  return remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
}
// A boosted tick can cover half a block. Sweep it in three short steps
// with the same feet, head, NPC and world checks as walking. Cancel just
// the obstructed velocity component to let a glancing impact slide.
static bool fly_move(Player *p,V *velocity) {
  bool bump=false;
  for (int i=0;i<3;i++) for(int j=0;j<3;j++) {
    V q=p->pos;
    float *speed=j==0 ? &velocity->y : j==1 ? &velocity->x : &velocity->z;
    if (!*speed) continue;
    if (j==0) q.y+=*speed/3;
    if (j==1) q.x+=*speed/3;
    if (j==2) q.z+=*speed/3;
    if (blocked(q) || player_contact(p,q)) {
      if (fabsf(*speed)>.14f) bump=true;
      *speed=0;
    } else p->pos=q;
  }
  return bump;
}
enum { GATE_POINT=1, GATE_WIN=2, GATE_TIMEOUT=4, GATE_THRUST=8, GATE_BUMP=16, GATE_LAUNCH=32 };
static int flight_tick(Cmd c) {
  if (!sky.active || sky.over || sky.paused) return 0;
  Player *p=self();
  const Circuit *r=circuits+sky.course;
  bool brake=(c.bits&USE)!=0, boost=!brake && (c.bits&(DIG|SPRINT));
  int vertical=!!(c.bits&JUMP)-!!(c.bits&DOWN),events=0;
  float side=c.dx,forward=c.dz;
  if (boost && fabsf(side)+fabsf(forward)<.05f) forward=1;
  V d=gate_delta(p),from=pilot_center(p);
  float error=gate_angle(p,d),move=hypotf(side,forward);
  if (c.yaw) sky.align=false;
  float steer=sky.align ? limit(error,-.15f,.15f) : limit(c.yaw*1.35f,-.17f,.17f);
  if (fabsf(error)<.05f) sky.align=false;
  float view=limit(atan2f(d.y,fmaxf(7,hypotf(d.x,d.z))),-.44f,.44f);
  if (c.pit) p->pitch=limit(p->pitch+c.pit,-.95f,.85f);
  else p->pitch+=limit((view-p->pitch)*.12f,-.04f,.04f);
  p->yaw=remainderf(p->yaw+steer,2*PI);
  if (sky.waiting && !island_trial() && !vertical && move<.01f) return 0;
  if (sky.waiting && !island_trial()) {
    sky.waiting=false;
    events|=GATE_LAUNCH;
  }
  if (sky.flash) sky.flash--;
  if (sky.impact) sky.impact--;
  if (boost && !sky.boost) events|=GATE_THRUST;
  sky.boost=boost ? 1 : 0;
  if (!sky.waiting) sky.ticks++;
  float speed=(boost ? .52f : .31f)/fmaxf(1,move);
  float sa=sinf(p->yaw),ca=cosf(p->yaw);
  float lift=vertical*.30f;
  if (!vertical && sky.assist && move>.06f && fabsf(error)<1.1f)
    lift=limit(d.y*.17f,-.22f,.22f);
  V wanted=brake ? v(0,0,0) : v((side*ca+forward*sa)*speed,lift,(side*sa-forward*ca)*speed);
  float response=brake ? .56f : boost ? .20f : .28f;
  sky.speed=add(mul(sky.speed,1-response),mul(wanted,response));
  if (dot(sky.speed,sky.speed)<.000002f) sky.speed=v(0,0,0);
  pilotBank+=(limit(-steer*5-side*.33f,-.65f,.65f)-pilotBank)*.24f;
  pilotPitch+=(sky.speed.y*.94f-pilotPitch)*.24f;
  pilotBoost+=((float)boost-pilotBoost)*.18f;
  if (fly_move(p,&sky.speed) && !sky.impact) {
    sky.impact=14;
    events|=GATE_BUMP;
  }
  // No mining, placing or inventory commands can leak out of a trial.
  in[0]=(Cmd){.slot=-1};
  step();
  if (down(me) || s.loss) {
    reset_flight();
    next=(Cmd){.slot=-1};
    freeze=1;
    return 0;
  }
  if (!island_trial() && !(sky.ticks%SAMPLE_TICKS))
    sky.path.point[sky.ticks/SAMPLE_TICKS]=flight_point(pilot_center(p));
  if (through_gate(sky.gates[sky.next],r->radius,from,pilot_center(p))) {
    if (!sky.next) {
      sky.waiting=false;
      events|=GATE_LAUNCH;
    } else {
      int i=sky.next-1,prior=times.best[sky.course].split[i];
      sky.lap.split[i]=sky.ticks;
      sky.delta=prior ? sky.ticks-prior : 0;
      events|=GATE_POINT;
    }
    sky.flash=24;
    if (sky.next==r->gates) {
      sky.over=true;
      if (!island_trial())
        sky.path.point[(sky.ticks+SAMPLE_TICKS-1)/SAMPLE_TICKS]=flight_point(pilot_center(p));
      record_lap();
      return events|GATE_WIN;
    }
    sky.next++;
  }
  if (sky.ticks>=FLIGHT_LIMIT) {
    sky.over=true;
    return events|GATE_TIMEOUT;
  }
  return events;
}
