#pragma once
// Save the tap the guest made before the host collected the pies.
// Deliver it late, followed immediately by the trigger release.
static void kitchen_guest(const char *out,int port) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/cook",out);
  assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1)); SPIN(joined);
  openpage(PLAY);
  int k=idx(46,18,66);
  assert(me==1 && W==256 && aim(self()).k==k && world[k]==READY);
  Cmd tap={.slot=-1,.bits=USE},up={.slot=-1};
  quote_use(self(),&tap);
  assert((tap.bits&QUOTED_USE) && tap.surface);
  transmit((Cmd){.op=MARK,.item=66*W+47,.slot=-1});
  SPIN(world[k]==OVEN);
  assert(s.p[0].inv[FOOD]==3);
  transmit(tap);transmit(up);
  SPIN(strstr(self()->note,"TARGET CHANGED"));
  assert(self()->inv[BOARD]==1 && self()->inv[FRUIT]==1 && !self()->inv[FOOD]);
  assert(world[k]==OVEN && aim(self()).k==k);
  quote_use(self(),&tap);
  transmit(tap);transmit(up);
  SPIN(!self()->inv[FRUIT]);
  assert(!self()->inv[BOARD] && !self()->inv[FOOD] && oven(world[k]));
  SPIN(world[k]==READY);
  quote_use(self(),&tap);
  transmit(tap);transmit(up);
  SPIN(self()->inv[FOOD]==3);
  assert(world[k]==OVEN);
  crew_request();SPIN(stamp.ack[1]==awaiting && awaiting);
  assert(!crew_copy(1));
  netreset();
  assert(openworld(basepath,1,0,1)==1 && !badmain && valid(&s));
  assert(me==0 && W==256 && world[k]==OVEN && s.trust[0]==2);
  assert(self()->inv[FOOD]==3 && s.p[1].inv[FOOD]==3 && !self()->inv[BOARD] && s.p[1].inv[BOARD]);
  closeworld();
}
static void kitchen_link(const char *out) {
  front();
  snprintf(basepath,sizeof basepath,"%s/bakery",out);
  assert(!openworld(basepath,1,1,1701));
  assert(expand_world(1,0));
  openpage(PLAY);
  s.trust[0]=2;
  int k=idx(46,18,66);
  assert(change(k,READY));
  for(int i=0;i<2;i++) {
    Player *p=s.p+i;
    p->pos=v(i ? 46.5f : 44.5f,18,i ? 64.5f : 66.5f);
    p->yaw=i ? PI : PI*.5f;
    p->pitch=-.38f;p->ground=1;
    p->slot=0;p->belt[0]=BUSH;
    p->inv[FRUIT]=p->inv[BOARD]=1;p->inv[FOOD]=0;
    assert(aim(p).k==k);
  }
  assert(valid(&s) && savegame());
  listenfd=listener(0,"127.0.0.1");assert(listenfd>=0);
  struct sockaddr_in addr;
  socklen_t len=sizeof addr;
  assert(!getsockname(listenfd,(void*)&addr,&len));
  pid_t pid=fork();assert(pid>=0);
  if(!pid) { kitchen_guest(out,ntohs(addr.sin_port));_exit(0); }
  SPIN(s.p[1].active);
  SPIN(s.waypoint[1]==66*W+47);
  assert(world[k]==READY);
  in[0]=(Cmd){.slot=-1,.bits=USE};
  quote_use(self(),in);
  advance_link();
  assert(world[k]==OVEN && self()->inv[FOOD]==3);
  SPIN(requested[1]);
  assert(s.p[1].inv[FOOD]==3 && !s.p[1].inv[FRUIT] && !s.p[1].inv[BOARD]);
  assert(valid(&s) && begin_autosave() && finish_write(true)==1);
  SPIN(!s.p[1].active);
  netreset();assert(savegame());closeworld();
  int status;
  assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  assert(openworld(basepath,1,0,1)==1 && !badmain && valid(&s));
  assert(world[k]==OVEN && self()->inv[FOOD]==3 && s.p[1].inv[FOOD]==3);
  assert(self()->inv[BOARD]==1 && self()->inv[FRUIT]==1 && !s.p[1].inv[BOARD]);
  closeworld();
  puts("PASS TCP delayed tray pickup refused, fresh batch and release, both packs saved and reopened on each side");
}
