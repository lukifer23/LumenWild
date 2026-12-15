#pragma once
// A seat reviews three shared stones. The host takes one in the same
// tick. A stale receipt must fail on the host without a partial craft.
static void kit_visitor(const char *folder,int port,int pass) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/kit-guest",folder);
  if(!pass) assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1));SPIN(joined);
  assert(me==1);
  openpage(PLAY);
  Player *p=self();
  if(!pass) {
    assert(s.vault[ROCK]==3 && !p->inv[BLOCK] && !p->inv[ROCK]);
    openpage(PLANS);cur=BELL_YARD;
    button(7);button(2);button(0);assert(kitDesk.quote);
    button(0);assert(next.op==PREPARE_KIT && !p->inv[BLOCK]);
    transmit(next);next=(Cmd){.slot=-1};transmit(next);
    SPIN(s.vault[ROCK]==2);
    assert(strstr(p->note,"STOCK CHANGED") && !p->inv[BLOCK] && !p->score);
    transmit((Cmd){.op=MARK,.item=1,.slot=-1});
    SPIN(s.vault[ROCK]==3 && !s.p[0].inv[ROCK]);
    button(0);assert(kitDesk.quote);button(0);
    assert(next.op==PREPARE_KIT);
    button(1);button(6);assert(next.op==PREPARE_KIT);
    transmit(next);next=(Cmd){.slot=-1};transmit(next);
    SPIN(p->inv[BLOCK]==4);
  }
  if(pass==1) {
    // Copy three rungs from the shared world into a private slot. Two
    // copies use one batch. The host never has this library on disk.
    assert(p->inv[BOARD]==16 && p->score==5 && !p->inv[STEPS]);
    Drawing d={.name="LOFT RUNGS"};
    assert(!copy_design(v(66,30,62),v(66,32,62),&d.form) && d.form.n==3);
    personalSlot=5;
    openpage(PLANS);button(8);
    assert(page==MY_PLANS && !saved_drawing()->form.n && store_drawing(&d));
    button(8);button(7);button(10);
    assert(kitDesk.open && kitDesk.shown.drawing==6 && kitDesk.shown.turns==4);
    button(0);assert(kitDesk.quote);button(0);
    assert(next.op==PREPARE_KIT && next.design.n==3 && kit_from(next.item).count==2);
    transmit(next);next=(Cmd){.slot=-1};transmit(next);
    SPIN(p->inv[STEPS]==6);
    assert(p->inv[BOARD]==14 && p->score==10);
    button(0);assert(!kitDesk.open && page==PLAY && draftMode==STAMP_PLAN && desk.face==4);
    button(4);assert(!draftMode);
  } else if(pass==2) {
    openpage(PLANS);personalSlot=5;button(8);
    assert(page==MY_PLANS && saved_drawing()->form.n==3 && !strcmp(saved_drawing()->name,"LOFT RUNGS"));
    button(1);button(1);assert(page==PAUSED);button(1);
  }
  assert(!s.vault[ROCK] && p->score==(pass ? 10 : 5) && p->inv[BLOCK]==4 && !p->inv[ROCK]);
  assert(p->inv[STEPS]==(pass ? 6 : 0) && p->inv[BOARD]==(pass ? 14 : 16));
  crew_request();SPIN(awaiting && stamp.ack[1]==awaiting);
  assert(!crew_copy(pass+1));
  netreset();
  assert(openworld(basepath,pass+1,1,0)==1 && me==0);
  assert(self()->inv[BLOCK]==4 && !s.vault[ROCK] && !s.p[1].inv[BLOCK] && self()->score==(pass ? 10 : 5));
  assert(self()->inv[STEPS]==(pass ? 6 : 0) && !s.p[1].inv[STEPS]);
  closeworld();
}
static void kit_link(const char *folder) {
  front();slot=1;
  snprintf(basepath,sizeof basepath,"%s/kit-host",folder);
  assert(!open_snapshot(basepath,slot,1,1701,0,0,true));
  openpage(PLAY);
  for(int x=61;x<68;x++) for(int z=61;z<68;z++)
    for(int y=29;y<H;y++) put(x,y,z,y==29 ? ROCK : AIR);
  put(64,30,63,CHEST);
  for(int y=30;y<33;y++) put(66,y,62,STEPS);
  s.vault[ROCK]=3;
  for(int j=0;j<2;j++) {
    Player *p=s.p+j;
    p->pos=v(63.5f+2*j,30,64.5f);p->ground=1;p->vy=0;
    p->inv[BOARD]=16;p->inv[LAMP]=3;
    in[j]=(Cmd){.slot=-1};
  }
  refresh_sky();assert(valid(&s) && savegame());
  for(int pass=0;pass<3;pass++) {
    if(pass) assert(openworld(basepath,1,1,0)==1 && !s.p[1].active);
    listenfd=listener(0,"127.0.0.1");
    struct sockaddr_in addr;socklen_t size=sizeof addr;
    assert(listenfd>=0 && !getsockname(listenfd,(void*)&addr,&size));
    pid_t pid=fork();assert(pid>=0);
    if(!pid) { kit_visitor(folder,ntohs(addr.sin_port),pass);_exit(0); }
    if(!pass) {
      for(int n=0;n<3200 && in[1].op!=PREPARE_KIT;n++) { pump();waitms(2); }
      assert(in[1].op==PREPARE_KIT);
      in[0]=(Cmd){.op=TAKE_ONE,.item=ROCK,.slot=-1};advance_link();
      assert(s.vault[ROCK]==2 && self()->inv[ROCK]==1 && !s.p[1].inv[BLOCK]);
      for(int n=0;n<3200 && in[1].op!=MARK;n++) { pump();waitms(2); }
      assert(in[1].op==MARK);
      in[0]=(Cmd){.op=STORE_ONE,.item=ROCK,.slot=-1};advance_link();
    }
    SPIN(requested[1]);
    assert(!s.vault[ROCK] && !self()->inv[ROCK] && !self()->inv[BLOCK] && !self()->score);
    assert(s.p[1].inv[BLOCK]==4 && s.p[1].score==(pass ? 10 : 5));
    assert(s.p[1].inv[STEPS]==(pass ? 6 : 0) && !self()->inv[STEPS] && self()->inv[BOARD]==16);
    PlanBook local;
    assert(read_plans(&local) && !local.book.slots[5].form.n);
    assert(begin_autosave() && finish_write(true)==1);
    SPIN(!s.p[1].active);
    netreset();assert(savegame());closeworld();
    int status=0;
    assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  }
  puts("PASS TCP private drawing captured from host, two copies in one batch, host library untouched, third join restores rungs and drawing");
  puts("PASS TCP same-tick vault contention, stale kit rejected, review and retry, independent saves, rejoin and exact score");
}
