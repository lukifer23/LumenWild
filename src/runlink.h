#pragma once
// Two players fit across the clock without overlapping. Drive both from
// the same confirmed start, pause the host on the far bell and let the
// guest beat them. Then keep independent copies and rejoin in place.
static Cmd arm_remote(Player *p) {
  assert(aim(p).k==idx(64,29,64));
  Cmd c={.bits=USE,.slot=-1};
  quote_use(p,&c);
  assert(c.surface==design_surface(aim(p)));
  return c;
}
static void visiting_runner(const char *folder,int port,int pass) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/run-guest",folder);
  if(!pass) assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1));SPIN(joined);
  assert(me==1);
  openpage(PLAY);
  RunBook *b=&s.runs;
  CourseRun *r=b->run+1;
  if(!pass) {
    transmit(arm_remote(self()));
    transmit((Cmd){.slot=-1});
    SPIN(r->mode==RUN_READY);
    assert(b->run[0].mode==RUN_READY);
    transmit((Cmd){.slot=-1,.dz=1});
    SPIN(rung_count(r->lap.order)==2);
    transmit((Cmd){.slot=-1,.dz=-1});
    SPIN(b->best[0].seat==2);
    // Running first touches the clock by its leading edge. Continue
    // across it until the pitched-down reticle also points at the clock.
    SPIN(self()->pos.z>64.5f);
    transmit((Cmd){.slot=-1});
    SPIN(b->run[0].mode==RUN_DONE);
    assert(b->run[0].lap.ticks>b->best[0].ticks && r->mode==RUN_BEST);
  }
  assert(b->best[0].seat==2 && b->best[0].order==0x12 && b->write==1);
  assert(aim(self()).k==idx(64,29,64));
  button(3);assert(page==COURSE_CARD);
  button(0);assert(courseCard.trace);paint();button(1);
  crew_request();SPIN(awaiting && stamp.ack[1]==awaiting);
  assert(!crew_copy(pass+1));
  RunLap score=b->best[0];
  netreset();
  assert(openworld(basepath,pass+1,1,0)==1 && me==0);
  assert(b->best[0].seat==1 && b->best[0].ticks==score.ticks && b->write==1);
  assert(paw_floor(b->best[0].origin)==RUN_CLOCK && b->medals==RIBBON_FINISH && self()->score==100);
  closeworld();
}
static void run_link(const char *folder) {
  front();slot=1;
  snprintf(basepath,sizeof basepath,"%s/run-host",folder);
  assert(!open_snapshot(basepath,1,1,1701,0,0,true));
  openpage(PLAY);
  for(int x=61;x<=67;x++) for(int z=60;z<=66;z++) {
    put(x,29,z,TIDAL_PLANK);
    for(int y=30;y<=35;y++) put(x,y,z,(z==61 || z==65) && y<=31 ? GLASS : AIR);
  }
  put(64,29,64,RUN_CLOCK);put(64,29,63,RUN_BELL);put(64,29,62,RUN_BELL);
  s.runs.built=1;
  refresh_sky();
  for(int j=0;j<2;j++) {
    Player *p=s.p+j;
    p->pos=v(64.17f+j*.66f,30,64.54f);p->ground=1;
    p->yaw=0;p->pitch=-1.43f;p->vy=0;
    in[j]=(Cmd){.slot=-1};
  }
  assert(valid(&s) && savegame());
  RunBook *b=&s.runs;
  for(int pass=0;pass<2;pass++) {
    if(pass) assert(openworld(basepath,1,1,0)==1 && !s.p[1].active);
    listenfd=listener(0,"127.0.0.1");
    struct sockaddr_in addr;socklen_t size=sizeof addr;
    assert(listenfd>=0 && !getsockname(listenfd,(void*)&addr,&size));
    pid_t pid=fork();assert(pid>=0);
    if(!pid) { visiting_runner(folder,ntohs(addr.sin_port),pass);_exit(0); }
    if(!pass) {
      for(int n=0;n<3200 && !(in[1].bits&USE);n++) { pump();waitms(2); }
      assert(in[1].bits&QUOTED_USE);
      in[0]=arm_remote(self());advance_link();
      assert(b->run[0].mode==RUN_READY && b->run[1].mode==RUN_READY);
      in[0]=(Cmd){.slot=-1,.dz=1};
      SPIN(b->best[0].seat==2);
      assert(rung_count(b->run[0].lap.order)==2 && b->run[0].mode==RUN_LIVE);
      in[0]=(Cmd){.slot=-1,.dz=-1};
      SPIN(b->run[0].mode==RUN_DONE);
      in[0]=(Cmd){.slot=-1};
    }
    SPIN(requested[1]);
    assert(b->write==1 && b->best[0].seat==2 && self()->score==0 && s.p[1].score==100);
    assert(begin_autosave() && finish_write(true)==1);
    SPIN(!s.p[1].active);
    netreset();assert(savegame());closeworld();
    int status=0;
    assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  }
  puts("PASS TCP two runners, shared clock, both ring both bells, guest best, one score bonus, role swap in independent saves and rejoin");
}
