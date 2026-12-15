#pragma once
static bool running_course(int j) {
  int phase=s.runs.run[j].mode;
  return phase>=RUN_WAIT && phase<=RUN_LIVE;
}
static int under_boot(V q) {
  int h=fl(q.y+.02f);
  if(fabsf(q.y-h)>.025f || !inside(fl(q.x),h-1,fl(q.z))) return -1;
  return idx(fl(q.x),h-1,fl(q.z));
}
static D stood_on(Player *p) { return p->ground ? track_tile(under_boot(p->pos)) : 0; }
static bool footrace_ok(int j) {
  return s.p[j].active && !training && !s.loss && !down(j) && !s.p[j].fly &&
         !s.far.sailing[j] && !s.far.time[j] && !aloft(j) && !challenging(j) &&
         !riding(j) && !s.anglers[j].timer;
}
static void end_footrace(int j,const char *note) {
  s.runs.run[j]=(CourseRun){0};
  if(note && !down(j) && s.p[j].active) msg(s.p+j,note);
}
// A bell under a ceiling is part of the drawing, but cannot count as a
// reachable landing. A hinged door can still be opened during the lap.
static bool sealed_pad(D tile) {
  V q=paw_center(tile);
  for(int j=0;j<=1;j++) {
    int m=at((int)q.x,(int)q.y+j,(int)q.z);
    if(solid(m) && !door(m)) return true;
  }
  return false;
}
static int blocked_bell(const RunCourse *c) {
  if(sealed_pad(c->origin)) return 0;
  for(int j=0;j<min(c->count,MAX_RUN_BELLS);j++)
    if(sealed_pad(c->bell[j])) return j+1;
  return -1;
}
// Changing a course component ends the attempt immediately, even if a
// second crew member restores it before all players have moved.
static void course_edit(int k,int old,int block) {
  if(old==block || (!s.runs.built && !track_block(block))) return;
  bool cover=solid(block) && !door(block) && (!solid(old) || door(old));
  if(!cover && !track_block(old) && !track_block(block)) return;
  if(track_block(block)) s.runs.built=1;
  for(int i=0;i<N;i++) if(running_course(i)) {
    D anchor=s.runs.run[i].lap.origin;
    if(k==tie_index(anchor,W) || ((old==RUN_BELL || old==SPRING_MAT || block==RUN_BELL ||
       block==SPRING_MAT) && inside_run(anchor,k%W,k/(W*W),k/W%W)))
      end_footrace(i,"COURSE CHANGED   L2 TO RESTART");
    else if(cover) for(int n=1;n<=2;n++) {
      int floor=k-n*W*W;
      if(floor>=0 && (floor==tie_index(anchor,W) ||
         (world[floor]==RUN_BELL && inside_run(anchor,floor%W,floor/(W*W),floor/W%W)))) {
        end_footrace(i,"COURSE BLOCKED   CLEAR THE LANDING");
        break;
      }
    }
  }
}
static void clock_press(Player *p,int k) {
  int j=p-s.p;
  if(running_course(j)) { end_footrace(j,"BELL RUN ENDED");return; }
  if(!footrace_ok(j)) { msg(p,p->fly ? "UP TO LAND   RUN ON FOOT" : "START ON FOOT BETWEEN TRIPS");return; }
  D origin=track_tile(k);
  RunCourse c=live_course(origin);
  if(c.count<2 || c.count>MAX_RUN_BELLS) {
    msg(p,c.count<2 ? "PLACE 2 TO 8 BELL TILES NEAR THE CLOCK" : "TOO MANY BELLS   Y FOR RANGE");
    return;
  }
  int stopped=blocked_bell(&c);
  if(stopped>=0) {
    char note[44];
    if(!stopped) msg(p,"CLEAR TWO SPACES ABOVE THE CLOCK");
    else {
      snprintf(note,sizeof note,"CLEAR ABOVE BELL %d   Y FOR MAP",stopped);
      msg(p,note);
    }
    return;
  }
  s.runs.run[j]=(CourseRun){.lap={.origin=origin,.layout=c.layout,.count=c.count,.seat=j+1},.mode=RUN_WAIT};
  msg(p,"STAND ON THE CYAN CLOCK TO GET READY");
}
static void run_finish(Player *p,CourseRun *r,RunCourse c) {
  RunBook *b=&s.runs;
  RunLap a=r->lap;
  int slot=run_record(b,a.origin,a.layout);
  bool first=slot<0,better=first || a.ticks<b->best[slot].ticks;
  if(first) { slot=b->write;b->write=(slot+1)%RUN_RECORDS; }
  if(better) b->best[slot]=a;
  U old=b->medals;
  b->medals|=RIBBON_FINISH;
  if(a.count>=4) b->medals|=RIBBON_FOUR;
  if(c.high-c.low>=2) b->medals|=RIBBON_HIGH;
  if(old!=b->medals) p->score+=100;
  if(old!=RUN_RIBBONS && b->medals==RUN_RIBBONS) allmsg("THREE RIBBONS   SKYRUNNER EARNED");
  else if(old!=b->medals) msg(p,"NEW RIBBON   Y AT CLOCK   +100");
  else p->ttl=0;
  r->mode=better ? RUN_BEST : RUN_DONE;
  r->show=150;
  dirty=milestone=true;
}
static void race_tick(int j) {
  CourseRun *r=s.runs.run+j;
  if(!r->mode) return;
  if(r->mode>=RUN_DONE) {
    if(!--r->show) end_footrace(j,NULL);
    return;
  }
  if(!footrace_ok(j)) { end_footrace(j,"BELL RUN   STAY ON FOOT");return; }
  Player *p=s.p+j;
  RunLap *l=&r->lap;
  D foot=stood_on(p);
  if(r->mode==RUN_WAIT || r->mode==RUN_READY) {
    if(r->wait++>=RUN_DURATION) { end_footrace(j,"CLOCK IDLE   L2 TO TRY AGAIN");return; }
    if(r->mode==RUN_WAIT) {
      if(foot==l->origin) { r->mode=RUN_READY;p->ttl=0; }
      return;
    }
    if(foot==l->origin) return;
    r->mode=RUN_LIVE;r->wait=0;
  }
  if(l->ticks++>=RUN_DURATION) { end_footrace(j,"TIME UP   L2 AT THE CLOCK TO RETRY");return; }
  if(!foot) return;
  int tile=paw_floor(foot);
  if(tile!=RUN_BELL && foot!=l->origin) return;
  RunCourse c=live_course(l->origin);
  if(!layout_matches(l,&c)) { end_footrace(j,"COURSE CHANGED   L2 TO RESTART");return; }
  int progress=rung_count(l->order);
  if(progress==c.count) {
    if(foot==c.origin) run_finish(p,r,c);
    return;
  }
  unsigned mask=rung(l->order);
  for(int i=0;i<c.count;i++) if(foot==c.bell[i] && !(mask&(1u<<i))) {
    l->order|=(D)(i+1)<<(4*progress);
    break;
  }
}
static void pad_note(Player *p,int k,int kind) {
  PadContact *a=&s.runs.pad[p-s.p];
  if(!s.runs.built || !track_tile(k)) return;
  *a=(PadContact){.pad=track_tile(k),.age=18,.kind=kind,
                  .serial=a->serial==65535 ? 1 : a->serial+1};
}
static void fade_pad(int id) {
  PadContact *a=s.runs.pad+id;
  if(a->age && !--a->age) { a->kind=0;a->pad=0; }
}
static bool elastic_floor(Player *p,int k) {
  return k>=0 && world[k]==SPRING_MAT && p->ground && !p->fly && get(p->pos)!=SEA && get(p->pos)!=STEPS;
}
static void launch_from_pad(Player *p,int k,float speed,int kind) {
  pad_note(p,k,kind);
  p->ground=0;p->vy=speed;
  s.jump[p-s.p].press=s.jump[p-s.p].grace=0;
  s.hunt.relic[p-s.p].leap=0;
}
// Pay the same two materials back that the blueprint charged.
static void dismantle_track(Player *p,int k) {
  int extra=world[k]==TIDAL_PLANK ? 0 : track_stock(world[k]);
  if(s.mode!=2 && (p->inv[BOARD]>=999 || (extra && p->inv[extra]>=999))) {
    msg(p,"MAKE ROOM FOR BOTH PARTS");return;
  }
  if(!change(k,mined_space(k))) return;
  if(s.mode!=2) {
    give(p,BOARD,1);
    if(extra) give(p,extra,1);
    char line[44];
    if(extra) snprintf(line,sizeof line,"+1 PLANK   +1 %s",names[extra]);
    else strcpy(line,"+1 PLANK");
    msg(p,line);
  }
  p->score++;
}
