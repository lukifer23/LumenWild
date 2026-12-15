#pragma once
// Two editors start from the same empty stack. Submit a stale copy in
// flight, then make a fresh change and reopen on both seats.
static void sign_writer(const char *folder,int port,int pass) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/sign-guest",folder);
  if(!pass) assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1));SPIN(joined);
  assert(me==1);
  openpage(PLAY);button(3);
  assert(page==POST_DESK && signDesk.mode==POST_EDIT && !post_changed());
  if(!pass) {
    button(13);
    Letter stale=signDesk.letter;
    assert(!strcmp(stale.draft.name,"NIGHT CAMP"));
    transmit((Cmd){.slot=-1,.op=MARK,.item=1});
    SPIN(s.posts->revision==1);
    assert(!strcmp(s.posts->name,"WOODLAND") && post_changed());
    button(0);
    assert(page==POST_DESK && notice[0]);
    // Also exercise a race that passed the guest's check before the
    // competing change had been delivered.
    memcpy(packet+16,&stale,sizeof stale);
    enqueue(peers,wrap(LETTER_PACKET,sizeof stale));
    SPIN(strstr(self()->note,"SIGN CHANGED"));
    assert(s.posts->revision==1 && !strcmp(s.posts->name,"WOODLAND"));
    button(1);button(3);button(14);button(12);button(12);button(13);button(0);
    assert(page==PLAY);
    SPIN(s.posts->revision==2);
    assert(s.posts->color==POST_COLORS-1 && !strcmp(s.posts->name,"DEEP MINE"));
  } else {
    assert(s.posts->revision==2 && !strcmp(s.posts->name,"DEEP MINE"));
    button(8);button(0);assert(page==PLAY);
    SPIN(!post_total());
    assert(s.posts->revision==3 && !post_guard(idx(64,19,69)));
  }
  crew_request();SPIN(awaiting && stamp.ack[1]==awaiting);
  assert(!crew_copy(pass+1));
  netreset();
  assert(openworld(basepath,pass+1,1,0)==1 && me==0 && !s.p[1].active);
  assert(s.posts->revision==(D)pass+2 && post_total()==1-pass && (pass || !strcmp(s.posts->name,"DEEP MINE")));
  assert(post_stack((BlockRead){.blocks=world},paw_tile(64,18,69),W));
  closeworld();
}
static void post_link(const char *folder) {
  front();slot=1;
  snprintf(basepath,sizeof basepath,"%s/sign-host",folder);
  assert(!open_snapshot(basepath,slot,1,1701,0,0,true));
  openpage(PLAY);await_ground();
  look_at(v(64.5f,17.99f,69.5f));
  act_tick((Cmd){.slot=-1,.bits=USE|(TRAIL_POST<<SHAPE_SHIFT)});
  look_at(v(64.5f,19.2f,69.5f));
  D base=paw_tile(64,18,69);
  assert(letter_target(self(),aim(self()))==base);
  s.p[1].pos=v(66.5f,18,69.5f);
  s.p[1].yaw=-PI/2;
  s.p[1].pitch=-.1f;
  s.p[1].ground=1;s.p[1].vy=0;
  assert(!blocked(s.p[1].pos) && valid(&s) && savegame());
  for(int pass=0;pass<2;pass++) {
    if(pass) {
      assert(openworld(basepath,1,1,0)==1 && s.posts->revision==2 && !s.p[1].active);
      openpage(PLAY);
      tracking=TRACK_PLACE+POST_ROUTE;
      post_feedback();
    } else {
      button(3);button(14);
      assert(page==POST_DESK && !post_changed() && !post_total());
    }
    in[0]=in[1]=(Cmd){.slot=-1};
    listenfd=listener(0,"127.0.0.1");
    struct sockaddr_in addr;socklen_t size=sizeof addr;
    assert(listenfd>=0 && !getsockname(listenfd,(void*)&addr,&size));
    pid_t pid=fork();assert(pid>=0);
    if(!pid) { sign_writer(folder,ntohs(addr.sin_port),pass);_exit(0); }
    if(!pass) {
      for(int n=0;n<3200 && in[1].op!=MARK;n++) { pump();waitms(2); }
      assert(in[1].op==MARK && s.p[1].active);
      button(0);assert(page==PLAY && s.posts->revision==1);
      advance_link();
      SPIN(s.posts->revision==2);
      assert(s.posts->color==POST_COLORS-1 && !strcmp(s.posts->name,"DEEP MINE"));
    } else {
      SPIN(!post_total());
      post_feedback();assert(!tracking);
    }
    SPIN(requested[1]);
    assert(begin_autosave() && finish_write(true)==1);
    SPIN(!s.p[1].active);
    netreset();assert(savegame());closeworld();
    int status=0;
    assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  }
  assert(openworld(basepath,1,1,0)==1 && !s.p[1].active);
  assert(!post_total() && s.posts->revision==3 && post_stack((BlockRead){.blocks=world},base,W));
  closeworld();
  puts("PASS TCP shared sign, simultaneous drafts, stale host check, reply, guest edit, two copies, rejoin, shared clear and compass release");
}
