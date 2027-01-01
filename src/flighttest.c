#define main lumenwild_entry
#include "main.c"
#undef main
static void picture(const char *name) { paint(); grab(basepath,name); assert(!done); }
static Cmd steer_course(bool fast) {
  Player *p=self();
  V d=gate_delta(p);
  float yaw=gate_angle(p,d);
  Cmd c={.slot=-1,.yaw=limit(yaw*.35f,-.075f,.075f)};
  float h=hypotf(d.x,d.z);
  if (!sky.assist || h<6) {
    float climb=d.y-2.3f*sky.speed.y;
    if (climb>.41f) c.bits|=JUMP;
    if (climb<-.41f) c.bits|=DOWN;
  }
  if (fabsf(yaw)<.72f && (h>.1f || fabsf(d.y)<1)) {
    c.dz=limit(h/3,.09f,1);
    if (fast && (h>2 || dot(sky.speed,sky.speed)>.14f) && fabsf(d.y)<h*.60f) c.bits|=DIG;
  }
  return c;
}
static int simulate(bool fast,bool gallery) {
  int bumps=0,clears=0;
  const Circuit *r=circuits+sky.course;
  for (int t=0;!sky.over && t<=FLIGHT_LIMIT+300;t++) {
    Cmd c=steer_course(fast);
    int events=flight_tick(c);
    flight_tail(); flight_feedback(events);
    assert(!blocked(self()->pos) && sky.active && !self()->mine && !down(me));
    if (events&GATE_POINT) clears++;
    if (!fast && !sky.course && sky.ticks==24) {
      picture("ghost");
      D before=digest((const U *)pixels,sizeof pixels);
      button(6); assert(sky.paused);
      button(4); assert(!showGhost);
      button(0); assert(!sky.paused);
      picture("no-ghost");
      assert(before!=digest((const U *)pixels,sizeof pixels));
      button(6); button(4); button(0); assert(showGhost);
    }
    if (events&GATE_BUMP) { bumps++; printf("  Obstacle before gate %d at %.2f %.2f %.2f\n",sky.next,self()->pos.x,self()->pos.y,self()->pos.z); }
    if (gallery && (sky.ticks==10 || sky.ticks==26 || sky.ticks==42 || sky.ticks==100 ||
       sky.ticks==140 || sky.ticks==213 || sky.ticks==266 || sky.over)) {
      char name[32]; snprintf(name,sizeof name,"tour%d-%04d",sky.course,sky.ticks);
      picture(name);
    }
    if ((events&GATE_TIMEOUT) || t==FLIGHT_LIMIT+299) {
      V p=pilot_center(self()),d=gate_delta(self());
      printf("STALLED %d ring %d pos %.2f %.2f %.2f left %.2f %.2f %.2f\n",sky.course,sky.next,p.x,p.y,p.z,d.x,d.y,d.z);
      break;
    }
  }
  printf("Course %s %d gates %.2fs assist %d boost %d bumps %d\n",
    r->name,clears,sky.ticks/30.f,sky.assist,fast,bumps);
  assert(clears==r->gates && sky.over && !bumps);
  return sky.ticks;
}
static void timed_courses(void) {
  front(); load_times();
  assert(!prismSail);
  button(3);
  for (int i=0;i<TOUR_COUNT;i++) {
    assert(page==SKY_MAP && selectedCourse==i && !savefile[0]);
    char name[32]; snprintf(name,sizeof name,"select%d",i); picture(name);
    button(0);
    assert(sky.active && sky.course==i && sky.waiting && !sky.ticks && !sky.over && !savefile[0]);
    D before=s.tick;
    for (int j=0;j<30;j++) flight_tick((Cmd){.slot=-1});
    assert(s.tick==before && sky.waiting);
    if (!i) {
      picture("start");
      button(6); assert(sky.paused);
      flight_tick((Cmd){.bits=DIG});
      assert(s.tick==before && !sky.ticks);
      picture("paused");
      button(0); assert(!sky.paused);
    }
    int ticks=simulate(true,true);
    assert(sky.record && !sky.writeFailed && best_ticks(i)==ticks);
    V start=sky.gates[0].center,finish=pilot_center(self());
    load_times();
    assert(best_ticks(i)==ticks && wings_won()==i+1);
    assert(dist(start,replay_pos(i,0))<.02f && dist(finish,replay_pos(i,ticks))<.02f);
    for (int j=0;j<ticks;j++) assert(dist(replay_pos(i,j),replay_pos(i,j+.5f))<.4f);
    button(0); assert(!sky.ticks && !sky.over);
    button(3); assert(!sky.assist);
    int other=simulate(false,false);
    assert(other>ticks && !sky.record && best_ticks(i)==ticks);
    button(3); assert(page==SKY_MAP);
    if (!assistFlight) button(2);
  }
  assert(prismSail && page==SKY_MAP && selectedCourse==0);
  button(4); assert(!showGhost);
  button(4); assert(showGhost);
  picture("earned");
  button(0);
  for (int t=0;t<16;t++) { flight_tick((Cmd){.bits=DIG}); flight_tail(); }
  picture("prism");
  assert(fabsf(sky.speed.z)>.4f);
  for (int j=0;j<8;j++) flight_tick((Cmd){.bits=USE|DIG});
  assert(dot(sky.speed,sky.speed)<.0001f && !self()->mine);
  key(SDL_SCANCODE_ESCAPE); assert(sky.paused);
  key(SDL_SCANCODE_ESCAPE); assert(page==SKY_MAP);
  button(1); assert(page==TITLE && empty_slot(basepath,1));
  puts("PASS four Sky Trails, timing, retry, wing unlock, brake, pause and no world created");
}
static void home_route(void) {
  front();
  button(10); choose_row(entries()-1);
  assert(savefile[0] && page==PLAY);
  button(4); button(13); button(3);
  assert(page==MAP && !sky.active);
  button(1); leave_island();
  button(10); button(14); button(14); choose_row(entries()-1);
  assert(page==PLAY && s.mode==2 && slot==2);
  Player *p=self();
  V pos=p->pos;
  U prior[sizeof p->inv]; memcpy(prior,p->inv,sizeof prior);
  button(4); button(13); picture("keeper"); button(3);
  assert(island_trial() && sky.waiting && !sky.next && !dist(pos,p->pos));
  picture("keeper-start");
  int ticks=simulate(true,false);
  assert(sky.record && best_ticks(HOME_RUN)==ticks);
  pos=p->pos;
  button(1); assert(!sky.active && page==PLAY && !dist(pos,p->pos));
  assert(!memcmp(prior,p->inv,sizeof prior));
  leave_island(); button(6); button(0);
  assert(s.mode==2 && s.p->fly && dist(pos,p->pos)<.01f);
  int x=circuits[HOME_RUN].path[1][0],z=circuits[HOME_RUN].path[1][2];
  assert(fly_circuit(HOME_RUN));
  button(6); assert(sky.paused);
  put(x,H-1,z,BLOCK);
  button(2); assert(page==PLAY && !sky.active);
  assert(!fly_circuit(HOME_RUN) && !sky.active && at(x,H-1,z)==BLOCK && !dist(pos,p->pos));
  closeworld();
  puts("PASS keeper eligibility, free approach, finish, no teleport, intact pack, reopen and roof protection");
}
static void records(void) {
  Logbook saved=times;
  Logbook bad=saved;
  bad.path[0].point[0].x++;
  assert(profile_write("sky-trails",&bad,sizeof bad));
  load_times();
  assert(!prismSail && !wings_won());
  bad.best[0].split[1]=1;
  bad.path[2].point[1].y=64*H;
  bad.hash=digest((const U *)&bad,offsetof(Logbook,hash));
  assert(profile_write("sky-trails",&bad,sizeof bad));
  load_times();
  assert(!best_ticks(0) && !best_ticks(2) && best_ticks(1) && best_ticks(3) && !prismSail);
  // A read-only location must not lose a good run or replace the result
  // with a slower time on retry. Save again after storage comes back.
  front(); button(3); button(0); assert(sky.course==0);
  char root[sizeof basepath]; strcpy(root,basepath);
  snprintf(basepath,sizeof basepath,"%.560s/sky-trails",root);
  int best=simulate(true,false);
  assert(pendingTime && sky.record && sky.writeFailed && best_ticks(0)==best);
  strcpy(basepath,root);
  button(2); assert(!pendingTime && !sky.writeFailed);
  load_times(); assert(best_ticks(0)==best && !best_ticks(2));
  key(SDL_SCANCODE_ESCAPE); assert(page==SKY_MAP && !sky.active);
  assert(profile_write("sky-trails",&saved,sizeof saved));
  load_times(); assert(prismSail);
  puts("PASS interpolated ghost, optional rendering, corrupt records, failed write, retry and Escape");
}
static void boundaries(void) {
  SkyGate g={v(3,8,2),v(0,0,1)};
  assert(!through_gate(g,2,v(.99f,8,1.9f),v(.99f,8,2.1f)));
  assert(!through_gate(g,2,v(3,10,1.9f),v(3,10,2.1f)));
  assert(through_gate(g,2,v(3,8,1),v(3,8,3)));
  front(); button(3); button(0);
  Player *p=self();
  p->pos=v(64.5f,28.f,64.5f);
  put(64,28,63,GLASS);
  V velocity=v(0,0,-.52f);
  assert(fly_move(p,&velocity) && !velocity.z && !blocked(p->pos));
  p->pos.y=H-1.9f; velocity=v(0,.30f,0);
  assert(fly_move(p,&velocity) && !velocity.y && !blocked(p->pos));
  for(int j=0;j<=FLIGHT_LIMIT;j++) flight_tick((Cmd){.bits=JUMP});
  assert(sky.over && !sky.record && !sky.lap.split[0]);
  puts("PASS rim rejects, glass and sky limits, timeout without an unearned record");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for (int i=0;i<N;i++) peers[i].fd=-1;
  textures();
  timed_courses();
  home_route();
  records();
  boundaries();
}
