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
  transmit((Cmd){.slot=-1,.op=CRAFT,.item=MAKE_BOARD});
  SPIN(self()->inv[BOARD]==5);
  button(3);
  assert(page==COOKBOOK && kitchen.order.dish==BERRY_BUN);
  cook_button(0,1200);
  assert(kitchen.screen==AT_STOVE);
  // The other player can serve their own supper at this oven without
  // spending any of the guest's ingredients or replacing their recipe.
  transmit((Cmd){.slot=-1,.op=MARK,.item=66*W+48});
  SPIN(s.cook[0].served);
  assert(s.cook[0].meal==SUN_TOAST+1 && !s.cook[1].served && self()->inv[BOARD]==5);
  for(int i=0;i<FLIPS;i++)
    cook_button(0,kitchen.start+(i ? TOSS_MS : 0)+pan_span(i)*flip_target(&kitchen.order,i)/100);
  assert(kitchen.screen==TASTE && flip_count(&kitchen.order)==3);
  Serving duplicate=kitchen.order;
  cook_button(0,kitchen.start+TOSS_MS);
  assert(page==PLAY);
  SPIN(s.cook[1].served);
  memcpy(packet+16,&duplicate,sizeof duplicate);
  enqueue(peers,wrap(SERVE_PACKET,sizeof duplicate));
  SPIN(strstr(self()->note,"ALREADY SERVED"));
  assert(s.cook[1].served==1 && s.cook[1].stars==3 && self()->inv[BOARD]==4 && self()->inv[BEAN]==1 && self()->inv[BUSH]==2);
  // The host sets up a conversation across the lane. Exercise the
  // actual guest command, a duplicated tap and both persistent copies.
  transmit((Cmd){.slot=-1,.op=MARK,.item=64*W+40});
  SPIN(resident_contact(self(),aim(self()))==6);
  button(3);assert(page==TALK && speaker==6 && can_share(6));
  button(10);
  Cmd gift=next;
  assert(gift.op==SHARE_MEAL && gift.item==BERRY_BUN);
  transmit(gift);transmit(up);
  SPIN(shared(BERRY_BUN));
  assert(nourished(1,BERRY_BUN) && unlocked(MOSS_MILL) && !can_share(6));
  transmit(gift);transmit(up);
  SPIN(strstr(self()->note,"ALREADY SHARED"));
  button(10);assert(page==PLANS && cur==MOSS_MILL);
  openpage(PLAY);
  crew_request();SPIN(stamp.ack[1]==awaiting && awaiting);
  assert(!crew_copy(1));
  netreset();
  assert(openworld(basepath,1,0,1)==1 && !badmain && valid(&s));
  assert(me==0 && W==256 && world[k]==OVEN && s.trust[0]==2 && s.favors==1 && unlocked(MOSS_MILL));
  assert(self()->inv[FOOD]==3 && s.p[1].inv[FOOD]==2 && self()->inv[BOARD]==4 && !s.p[1].inv[BOARD]);
  assert(nourished(0,BERRY_BUN) && nourished(1,SUN_TOAST) && s.cook[0].stars==3 && !s.cook[1].stars);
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
    p->inv[LOG]=1;p->inv[BUSH]=4;p->inv[BEAN]=2;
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
  SPIN(s.waypoint[1]==66*W+48);
  Serving toast={.oven=k,.dish=SUN_TOAST};
  assert(serve_meal(self(),&toast));
  SPIN(s.waypoint[1]==64*W+40);
  s.p[1].pos=v(39.5f,18,66.5f);s.p[1].yaw=0;s.p[1].pitch=-.25f;
  s.crit[6].pos=v(39.5f,18,64.5f);
  assert(!blocked(s.p[1].pos) && resident_contact(s.p+1,aim(s.p+1))==6);
  SPIN(shared(BERRY_BUN));
  assert(unlocked(MOSS_MILL) && !unlocked(PIE_SHOP));
  SPIN(requested[1]);
  assert(s.p[1].inv[FOOD]==3 && !s.p[1].inv[FRUIT] && s.p[1].inv[BOARD]==4 && !s.p[1].inv[LOG]);
  assert(valid(&s) && begin_autosave() && finish_write(true)==1);
  SPIN(!s.p[1].active);
  netreset();assert(savegame());closeworld();
  int status;
  assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  assert(openworld(basepath,1,0,1)==1 && !badmain && valid(&s));
  assert(world[k]==OVEN && self()->inv[FOOD]==2 && s.p[1].inv[FOOD]==3);
  assert(!self()->inv[BOARD] && !self()->inv[FRUIT] && s.p[1].inv[BOARD]==4);
  assert(nourished(0,SUN_TOAST) && nourished(1,BERRY_BUN) && s.cook[1].stars==3 && !s.cook[0].stars);
  assert(s.favors==1 && unlocked(MOSS_MILL));
  int held=s.cook[1].left;
  for(int n=0;n<15;n++) step();
  assert(!s.p[1].active && s.cook[1].left==held);
  puts("PASS TCP guest taught the crew a mill plan, duplicate visit refused, host and guest copies retain it");
  puts("PASS TCP cook together, exact star marks, duplicate serving refused, swapped meals and paused offline timer");
  closeworld();
  puts("PASS TCP delayed tray pickup refused, fresh batch and release, both packs saved and reopened on each side");
}
