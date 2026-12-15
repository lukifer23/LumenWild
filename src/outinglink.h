#pragma once
// Earn the third stamp on the host while the guest is reading Outings.
// Only the host may grant a build, even to a client that skipped the UI.
static void outing_guest(const char *out,int port) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/visitor",out);
  assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1));SPIN(joined);
  openpage(PLAY);
  assert(me==1 && stamp_count()==2 && !lens_ready());
  outing_feedback();
  button(6);button(14);assert(page==OUTINGS);
  for(int i=0;i<TRIP_COUNT && cur!=TRIP_LENS;i++) button(12);
  button(0);assert(page==OUTINGS && strstr(notice,"LOCAL PLAY"));
  button(2);assert(page==OUTINGS && strstr(notice,"LOCAL PLAY"));
  button(3);button(0);assert(page==PLANS && cur==TRAIL_TENT);
  button(0);assert(page==PLANS && strstr(notice,"STAMPS"));
  button(1);assert(page==OUTINGS && journal.spread);
  Cmd build={.slot=0,.bits=USE|plan_bits(TRAIL_TENT,0)};
  transmit(build);transmit((Cmd){.slot=-1});
  SPIN(strstr(self()->note,"STAMPS"));
  assert(self()->inv[BOARD]==25 && at(61,18,70)==AIR);
  SPIN(stamp_count()==3);
  outing_feedback();
  assert(journal.showing && journal.latest==TRIP_HOME && unlocked(TRAIL_TENT));
  assert(page==OUTINGS && journal.spread && !unlocked(GLASS_SPIRE));
  button(0);button(0);assert(page==PLAY && pattern==TRAIL_TENT);
  Plan a=plan_build(self(),aim(self()),pattern);
  assert(!a.error && a.n==31);
  transmit(build);transmit((Cmd){.slot=-1});
  SPIN(!self()->inv[BOARD]);
  assert(self()->ground && !self()->inv[BED] && !self()->inv[WOOL] && self()->inv[LAMP]==2);
  for(int i=0;i<a.n;i++) assert(world[a.cells[i]]==a.blocks[i]);
  crew_request();SPIN(awaiting && stamp.ack[1]==awaiting);
  assert(!crew_copy(1));
  netreset();
  assert(openworld(basepath,1,0,1)==1 && !badmain && me==0 && !self()->inv[BOARD]);
  assert(stamp_count()==3 && lens_ready() && s.p[1].inv[BOARD]==16 && at(61,18,70)==BED);
  assert(at(62,20,70)==SHELF && at(64,18,68)==CHEST);
  closeworld();
}
static void outing_link(const char *out) {
  front();slot=1;
  snprintf(basepath,sizeof basepath,"%s/outings",out);
  assert(!openworld(basepath,1,1,1701));
  openpage(PLAY);
  s.trust[0]=1;s.crit[WEST_MOTH].hp=s.crit[EAST_MOTH].hp=4;
  s.deeds[0]=goals[0];
  Player *q=s.p+1;
  q->inv[BOARD]=25;q->inv[BED]=1;q->inv[WOOL]=4;
  self()->inv[CHEST]=1;self()->belt[1]=CHEST;self()->slot=1;
  q->pos=v(61.5f,18,65.5f);self()->pos=v(64.5f,18,65.5f);
  q->yaw=self()->yaw=PI;q->pitch=self()->pitch=-.51f;
  assert(aim(q).prev==idx(61,18,68) && aim(self()).prev==idx(64,18,68));
  assert(stamp_count()==2 && valid(&s) && savegame());
  listenfd=listener(0,"127.0.0.1");assert(listenfd>=0);
  struct sockaddr_in addr;
  socklen_t len=sizeof addr;
  assert(!getsockname(listenfd,(void*)&addr,&len));
  pid_t pid=fork();
  assert(pid>=0);
  if(!pid) { outing_guest(out,ntohs(addr.sin_port));_exit(0); }
  SPIN(q->active);
  SPIN(strstr(q->note,"STAMPS"));
  assert(q->inv[BOARD]==25 && !s.deeds[4] && at(61,18,70)==AIR);
  in[0]=(Cmd){.slot=1,.bits=USE};advance_link();in[0]=(Cmd){.slot=-1};
  assert(s.deeds[4] && stamp_count()==3 && !self()->inv[CHEST]);
  SPIN(requested[1]);
  assert(stamp_count()==3 && !q->inv[BOARD] && at(61,18,70)==BED && valid(&s));
  assert(begin_autosave() && finish_write(true)==1);
  SPIN(!q->active);
  netreset();assert(savegame());closeworld();
  int status;
  assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  assert(openworld(basepath,1,0,1)==1 && !badmain && valid(&s));
  assert(self()->inv[BOARD]==16 && !s.p[1].inv[BOARD] && stamp_count()==3);
  assert(at(61,18,70)==BED && at(62,20,70)==SHELF && at(64,18,68)==CHEST);
  closeworld();
  puts("PASS TCP host rejects unearned plan, guest sees live stamp from host vault, builds tent, confirms save and opens independent copy");
}
