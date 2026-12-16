#pragma once
// Connect twice using real host and guest processes. The host starts
// First Rise, the guest finishes it, then replays it after a cold join.
// Every guest copy must also open independently with the seats reversed.
static Cmd visitor_roll(int buttonId) {
  MoonGame *b=s.hollow.game;
  SPIN(!moon_moving(b));
  D revision=b->revision;
  if(buttonId==0) { button(3);assert(moonDesk.hint>=0); }
  if(buttonId==6) { button(6);assert(moonDesk.confirm); }
  button(buttonId==2 ? 2 : 0);
  Cmd c=next;
  assert(c.op==MOON_PLAY && c.surface==revision);
  next=(Cmd){.slot=-1};
  transmit(c);transmit((Cmd){.slot=-1});
  SPIN(b->revision==revision+1);
  assert(b->author==1);
  return c;
}
static void visiting_hollow(const char *folder,int port,int pass) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/hollow-guest",folder);
  if(!pass) assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1));SPIN(joined);
  assert(W==256 && me==1 && valid_hollows(&s,world) && near_moon(self()->pos)==0);
  openpage(PLAY);
  MoonGame *b=s.hollow.game;
  if(!pass) {
    SPIN(b->revision==1);
    assert(!b->author && b->slides==1 && !b->best && !self()->score);
  } else assert(b->revision==2 && b->best==2 && self()->score==100);
  button(3);assert(page==MOON_BOARD);
  if(pass) {
    visitor_roll(6);assert(b->action==MOON_AGAIN && b->best==2 && !b->slides);
    visitor_roll(0);assert(b->slides==1);
    visitor_roll(2);assert(!b->slides && b->cell==moonMaps->start);
    visitor_roll(0);
  }
  Cmd lastSlide=visitor_roll(0);
  SPIN(!moon_moving(b));
  assert(moon_done(moonMaps,*b) && b->best==2 && valid_moons(&s));
  transmit(lastSlide);
  SPIN(strstr(self()->note,"STONE IN MOTION"));
  assert(b->revision==(pass ? 7u : 2u) && self()->score==100);
  button(1);assert(page==PLAY);
  crew_request();SPIN(awaiting && stamp.ack[1]==awaiting);
  assert(!crew_copy(pass+1));
  netreset();
  assert(openworld(basepath,pass+1,1,0)==1 && !movedOnLoad && !badmain && !me);
  assert(!b->author && b->best==2 && self()->score==100 && valid_moons(&s));
  assert(near_moon(self()->pos)==0 && valid_hollows(&s,world));
  closeworld();
}
static void hollow_link(const char *folder) {
  front();slot=1;
  snprintf(basepath,sizeof basepath,"%s/hollow-host",folder);
  assert(!open_snapshot(basepath,1,1,1701,0,0,true) && expand_world(2,0));
  openpage(PLAY);
  Player *p=self(),*q=s.p+1;
  p->pos=v(shore_x(0,64,97)+.5f,9,shore_z(0,64,97)+.5f);
  look_at(v(shore_x(0,64,100)+.5f,10.5f,shore_z(0,64,100)+.5f));
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(moon_ready(&s,0));
  p->pos=moon_point(0,16);q->pos=moon_point(0,18);
  p->yaw=q->yaw=PI*.5f;p->pitch=q->pitch=-.38f;
  p->ground=q->ground=1;
  int points=p->score;
  assert(valid(&s) && savegame());
  for(int pass=0;pass<2;pass++) {
    if(pass) assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && !q->active);
    listenfd=listener(0,"127.0.0.1");
    struct sockaddr_in addr;socklen_t len=sizeof addr;
    assert(listenfd>=0 && !getsockname(listenfd,(void*)&addr,&len));
    pid_t pid=fork();assert(pid>=0);
    if(!pid) { visiting_hollow(folder,ntohs(addr.sin_port),pass);_exit(0); }
    SPIN(q->active);
    if(!pass) {
      button(3);assert(page==MOON_BOARD);button(3);button(0);
      assert(next.op==MOON_PLAY);
      in[0]=next;next=(Cmd){.slot=-1};
      advance_link();in[0]=(Cmd){.slot=-1};
    }
    SPIN(requested[1]);
    MoonGame *b=s.hollow.game;
    assert(b->author==1 && b->best==2 && moon_done(moonMaps,*b));
    assert(q->score==100 && p->score==points && valid(&s));
    assert(begin_autosave() && finish_write(true)==1);
    SPIN(!q->active);
    netreset();assert(savegame());closeworld();openpage(PLAY);
    int status=0;
    assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  }
  assert(openworld(basepath,1,1,0)==1 && valid_hollows(&s,world) && !movedOnLoad);
  assert(s.hollow.game->revision==7 && s.hollow.game->author==1 && q->score==100 && !q->active);
  closeworld();
  puts("PASS TCP Hollow handoff, guest gold, cold reconnect, reset, undo, stale slide, no double score, host and guest owner copies");
}
