#pragma once
// Both players see one wish. Resolve the two accepts in the same
// host tick. The second screen must never claim the first player's gift.
static void knock(Player *p,float z) {
  p->pos=v(64.52f,30.02f,z);
  p->ground=1;p->vy=0;
  V d=add(v(63.6f,30.6f,64.5f),mul(eyes(p),-1));
  p->yaw=atan2f(d.x,-d.z);
  p->pitch=atan2f(d.y,hypotf(d.x,d.z));
  p->inv[SAND]=4;
  p->inv[GLASS]=p->inv[TILES]=0;
  assert(aim(p).k==idx(63,30,64));
}
static void guest_request(void) {
  button(0);
  assert(stay.mode==ROOM_PENDING && next.op==HOST_VISIT);
  transmit(next);
  transmit((Cmd){.slot=-1});
  next=(Cmd){.slot=-1};
}
static void guest_visit_link(const char *folder,int port,int pass) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/stay-guest",folder);
  if(!pass) assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1));SPIN(joined);
  assert(me==1);
  openpage(PLAY);button(3);freeze=0;
  assert(page==GUESTBOOK && stay.j==RILL);
  if(!pass) {
    assert(stay.mode==ROOM_VISIT && !stay.count);
    guest_request();
    SPIN(s.guests[RILL].orders==1);
    room_reply(millis());
    assert(stay.mode==ROOM_MOVED && s.guests[RILL].recipient==1);
    assert(self()->inv[SAND]==4 && !self()->inv[GLASS]);
    button(1);freeze=0;button(3);freeze=0;
    assert(page==GUESTBOOK && stay.count==1);
    guest_request();
    SPIN(s.guests[RILL].orders==2);
    room_reply(millis());
    assert(stay.mode==ROOM_PAID && stay.w==&wishes[RILL][1]);
  } else assert(stay.mode==ROOM_VISIT && stay.count==2);
  assert(s.guests[RILL].recipient==2 && self()->inv[TILES]==6 && s.p[0].inv[GLASS]==4);
  button(1);assert(page==PLAY);
  crew_request();SPIN(awaiting && stamp.ack[1]==awaiting);
  assert(!crew_copy(pass+1));
  netreset();
  assert(openworld(basepath,pass+1,1,0)==1 && me==0);
  assert(s.guests[RILL].orders==2 && s.guests[RILL].recipient==1 &&
         self()->inv[TILES]==6 && s.p[1].inv[GLASS]==4 && s.p[1].inv[SAND]==2);
  closeworld();
}
static void lodge_link(const char *folder) {
  front();slot=1;
  snprintf(basepath,sizeof basepath,"%s/stay-host",folder);
  assert(!open_snapshot(basepath,1,1,1701,0,0,true));
  openpage(PLAY);
  for(int x=60;x<69;x++) for(int z=60;z<69;z++) {
    put(x,29,z,BOARD);
    for(int y=30;y<=34;y++) put(x,y,z,y==33 ? BOARD : AIR);
  }
  put(63,30,64,BED);put(65,30,64,CHEST);put(65,33,64,LAMP);
  for(int i=0;i<3;i++) {
    put(64+i,31,61,GLASS);
    if(i) put(64+i,30,61,BLOCK);
  }
  refresh_sky();
  knock(s.p,64.85f);knock(s.p+1,64.1f);
  button(3);freeze=0;assert(page==GUESTBOOK && stay.mode==ROOM_OFFER);
  button(0);button(1);freeze=0;
  assert(page==PLAY && s.guests[RILL].desk && savegame() && committedHeader.magic==LODGE_MAGIC);
  for(int pass=0;pass<2;pass++) {
    if(pass) assert(openworld(basepath,1,1,0)==1 && !s.p[1].active);
    listenfd=listener(0,"127.0.0.1");
    struct sockaddr_in addr;socklen_t size=sizeof addr;
    assert(listenfd>=0 && !getsockname(listenfd,(void*)&addr,&size));
    pid_t pid=fork();assert(pid>=0);
    if(!pid) { guest_visit_link(folder,ntohs(addr.sin_port),pass);_exit(0); }
    if(!pass) {
      openpage(PLAY);button(3);freeze=0;button(0);
      assert(page==GUESTBOOK && stay.mode==ROOM_PENDING && next.op==HOST_VISIT);
      for(int n=0;n<3200 && in[1].op!=HOST_VISIT;n++) { pump();waitms(2); }
      assert(in[1].op==HOST_VISIT && !s.guests[RILL].orders);
      in[0]=next;next=(Cmd){.slot=-1};advance_link();room_reply(millis());
      assert(stay.mode==ROOM_PAID && s.guests[RILL].recipient==1);
      button(1);assert(page==PLAY);
    }
    SPIN(requested[1]);
    assert(s.guests[RILL].orders==2 && s.guests[RILL].recipient==2);
    assert(self()->inv[SAND]==2 && self()->inv[GLASS]==4 && !self()->inv[TILES]);
    assert(s.p[1].inv[SAND]==4 && !s.p[1].inv[GLASS] && s.p[1].inv[TILES]==6);
    assert(begin_autosave() && finish_write(true)==1);
    SPIN(!s.p[1].active);
    netreset();assert(savegame());closeworld();
    int status=0;
    assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  }
  puts("PASS TCP simultaneous wish, exact pack and receipt, glass window credit, two independent copies and rejoin");
}
