#pragma once
// A real TCP guest fits a Sunbrace, faces a wisp, taps and releases B,
// then keeps a local copy after the host acknowledges the checkpoint.
static void brace_guest(const char *folder,int port,int pass) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/sun-guest",folder);
  if(!pass) assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1));SPIN(joined);
  assert(me==1 && !s.brace[0].worn);
  Player *p=self();
  openpage(PLAY);
  if(!pass) {
    assert(!s.brace[me].worn && p->inv[COPPER]==2 && p->inv[GLASS]==1);
    button(2);button(2);button(11);button(0);
    assert(page==GEAR && next.op==FIT && gear[next.item].flag==SUNBRACE);
    transmit(next);transmit((Cmd){.slot=-1});
    SPIN(s.brace[me].worn);
    assert(!p->inv[COPPER] && !p->inv[GLASS]);
    openpage(PLAY);
    SPIN(wisp_threat(p,true)==FIRST_WISP);
    assert(face_wisp(p,s.crit+FIRST_WISP));
    next=(Cmd){.slot=-1};
    button(1);
    assert((next.bits&BRACE_TAP) && next.bits&DOWN);
    transmit(next);transmit((Cmd){.slot=-1});
    SPIN(s.brace[1].perfect);
    assert(s.impact[1].target==FIRST_WISP+1 && !s.crit[FIRST_WISP].hp);
  }
  assert(s.brace[1].worn && s.brace[1].catches==1 && s.brace[1].perfect==1);
  assert(p->inv[STAR]==2 && p->hp==8 && !s.p[0].inv[STAR]);
  crew_request();SPIN(awaiting && stamp.ack[1]==awaiting);
  assert(!crew_copy(1+pass));
  netreset();
  assert(openworld(basepath,1+pass,0,0)==1 && !me && committedHeader.magic==BRACE_MAGIC);
  assert(s.brace[0].perfect==1 && !s.brace[1].worn && self()->inv[STAR]==2);
  closeworld();
}
static void brace_link(const char *folder) {
  front();slot=1;
  snprintf(basepath,sizeof basepath,"%s/sun-host",folder);
  assert(!open_snapshot(basepath,1,0,1701,0,0,true));
  openpage(PLAY);
  for(int z=38;z<=42;z++) for(int x=90;x<=94;x++) {
    put(x,30,z,ROCK);
    for(int y=31;y<35;y++) put(x,y,z,AIR);
  }
  refresh_sky();
  for(int j=0;j<M;j++) if(s.crit[j].kind==2) {
    s.crit[j].hp=0;
    s.crit[j].wait=3000;
  }
  Player *p=s.p+1;
  p->pos=v(92.5f,31.001f,40.5f);
  p->yaw=0;p->hp=7;p->food=6;p->hurt=0;
  p->inv[COPPER]=2;p->inv[GLASS]=1;
  s.tick=6600;
  assert(savegame() && committedHeader.magic==LIGHT_MAGIC);
  for(int pass=0;pass<2;pass++) {
    if(pass) assert(openworld(basepath,1,0,0)==1 && !p->active && s.brace[1].perfect==1);
    listenfd=listener(0,"127.0.0.1");
    struct sockaddr_in addr;
    socklen_t size=sizeof addr;
    assert(listenfd>=0 && !getsockname(listenfd,(void*)&addr,&size));
    pid_t pid=fork();assert(pid>=0);
    if(!pid) { brace_guest(folder,ntohs(addr.sin_port),pass);_exit(0); }
    if(!pass) {
      SPIN(s.brace[1].worn);
      while(wisp_beat(FIRST_WISP)!=48) advance_link();
      s.crit[FIRST_WISP]=(Mob){.kind=2,.hp=3,.a=PI,.pos=add(p->pos,v(0,.12f,-1.025f))};
      assert(wisp_threat(p,true)==FIRST_WISP && wisp_threat(self(),true)==-1);
      // Hold this frame until both input messages arrive. This verifies
      // delivery and coalescing independently of the test machine's load.
      broadcast();
      for(int i=0;i<3200;i++) {
        pump();
        if((in[1].bits&BRACE_TAP) && !(in[1].bits&DOWN)) break;
        waitms(2);
      }
      assert((in[1].bits&BRACE_TAP) && !(in[1].bits&DOWN));
      for(int i=0;i<6;i++) advance_link();
    }
    SPIN(requested[1]);
    assert(s.brace[1].perfect==1 && s.brace[1].catches==1 && !s.brace[0].worn);
    assert(!p->inv[COPPER] && !p->inv[GLASS] && p->hp==8 && p->inv[STAR]==2);
    assert(begin_autosave() && finish_write(true)==1);
    SPIN(!p->active);
    netreset(); assert(savegame());closeworld();
    int status=0;
    assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  }
  puts("PASS TCP Sunbrace fit, coalesced B, one perfect return, single payout, host and guest copies, rejoin");
}
