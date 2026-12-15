#pragma once
// Split a real command across the silence threshold. Advance the peer
// clock explicitly so this also runs deterministically on a busy host.
static void stalled_driver(void) {
  front();
  generate_world(1701,1,true);
  int fd[2];
  assert(!socketpair(AF_UNIX,SOCK_STREAM,0,fd));
  Peer *peer=peers+1;
  setup(peer,fd[0]);
  peer->id=1;
  Player *p=s.p+1;
  p->pos=v(70.5f,4,36.5f);
  p->active=p->ground=1;
  Cart *c=s.railway.cart+1;
  board_cart(p);
  drive_cart(p,(Cmd){.op=DRIVE_CART,.item=CART_GO});
  assert(c->tie && c->cruise && c->speed && c->clock);
  V point=p->pos;
  D started=c->clock;
  in[1]=(Cmd){.bits=DIG,.dz=1,.slot=2};
  Cmd fast={.op=DRIVE_CART,.item=CART_FAST,.slot=-1};
  memcpy(packet+16,&fast,BASIC_CMD);
  int bytes=wrap(2,BASIC_CMD);
  assert(send(fd[1],packet,17,0)==17);
  peer->controlsAt=millis()-300;
  pump();step();
  assert(peer->used==17 && !in[1].bits && in[1].slot==-1 && !in[1].dz);
  assert(!c->speed && !c->cruise && p->active && !dist(p->pos,point));
  assert(send(fd[1],packet+17,bytes-17,0)==bytes-17);
  pump();step();
  assert(!peer->used && !dist(p->pos,point) && !c->cruise && c->clock==started+2);
  fast.item|=CART_GO;
  memcpy(packet+16,&fast,BASIC_CMD);
  bytes=wrap(2,BASIC_CMD);
  assert(send(fd[1],packet,bytes,0)==bytes);
  pump();step();
  assert(dist(p->pos,point)>0 && c->cruise && c->speed);
  peer->controlsAt=millis()-350;
  pump();
  assert(!c->speed && !c->cruise && c->tie && p->active && valid(&s));
  netreset();
  close(fd[1]);
  puts("PASS partial or missing input parks the guest, held throttle stays stopped and a fresh tap resumes");
}
// Drive with two processes, two save folders and just the game wire.
// Disconnect in the middle, reopen the host and resume as the same seat.
static void postman(const char *out,int port,int pass,D paused) {
  netreset();
  closeworld();
  snprintf(basepath,sizeof basepath,"%s/postman",out);
  if(!pass) assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1));
  SPIN(joined);
  assert(me==1 && has_line(&s) && W==256 && valid(&s));
  openpage(PLAY);
  Cart *c=s.railway.cart+me;
  if(!pass) {
    assert(at_depot(track_under(self())));
    transmit((Cmd){.op=BOARD_CART,.slot=-1});
    SPIN(riding(1));
  } else {
    assert(c->clock>=paused && c->mail==1 && !c->speed);
    assert(!actor_collision(self()->pos,cartBody,self(),NULL));
    SPIN(dist(s.p[0].pos,self()->pos)>3);
  }
  for(int j=0;j<2200;j++) {
    RailSwitch next=next_switch(c);
    int k=CART_FAST|(!j ? CART_GO : 0);
    if(!c->turn && next.suggested)
      k|=(int[]){0,CART_LEFT,CART_RIGHT,CART_AHEAD}[next.suggested];
    transmit((Cmd){.slot=-1,.op=DRIVE_CART,.item=k});
    advance_link();
    assert(valid(&s) && riding(1));
    if(!pass ? c->mail==1 : s.railway.log[1].trips==1) break;
  }
  if(!pass) {
    assert(c->mail==1 && c->clock && c->speed);
    transmit((Cmd){.slot=-1,.op=DRIVE_CART,.item=CART_BRAKE});
    SPIN(!c->speed && !c->cruise);
  } else {
    assert(at_depot(c->tie) && s.railway.log[1].trips==1 && !c->mail && !c->clock);
    assert(outfit_ready(CONDUCTOR));
    transmit((Cmd){.slot=-1,.op=DRIVE_CART,.item=CART_OFF});
    SPIN(!riding(1));
    transmit((Cmd){.slot=-1,.op=DRESS,.item=CONDUCTOR});
    SPIN(s.outfit[1]==CONDUCTOR);
  }
  crew_request();
  SPIN(awaiting && stamp.ack[me]==awaiting);
  assert(!crew_copy(1+pass));
  netreset();
  assert(openworld(basepath,1+pass,0,1)==1 && !badmain && has_line(&s) && W==256 && me==0);
  if(!pass) assert(riding(0) && s.railway.cart[0].mail==1 && s.railway.cart[0].clock);
  else assert(s.railway.log[0].trips==1 && !s.railway.log[1].trips && s.outfit[0]==CONDUCTOR);
  closeworld();
}
static void rail_link(const char *out) {
  front();
  slot=1;
  snprintf(basepath,sizeof basepath,"%s/station",out);
  assert(!open_snapshot(basepath,1,1,1701,0,0,true));
  assert(expand_world(6,0));
  openpage(PLAY);
  Player *p=self(),*q=s.p+1;
  q->pos=v(70.5f,4,36.5f);
  q->ground=1;
  assert(valid(&s) && savegame());
  D parked=0;
  for(int pass=0;pass<2;pass++) {
    if(pass) {
      assert(openworld(basepath,1,0,1)==1 && !badmain && riding(1) && !q->active);
      for(int j=0;j<345;j++) step();
      assert(s.railway.cart[1].clock==parked && !s.railway.cart[1].speed);
      // Force a busy rejoin. The host can walk over a parked cart.
      p->pos=q->pos;
    }
    listenfd=listener(0,"127.0.0.1");
    struct sockaddr_in addr;
    socklen_t len=sizeof addr;
    assert(listenfd>=0 && !getsockname(listenfd,(void*)&addr,&len));
    pid_t pid=fork();
    assert(pid>=0);
    if(!pid) { postman(out,ntohs(addr.sin_port),pass,parked);_exit(0); }
    SPIN(q->active);
    if(pass) {
      assert(s.railway.cart[1].mail==1 && dist(p->pos,q->pos)>.65f && dist(p->pos,q->pos)<3);
      in[0]=(Cmd){.op=RECALL,.slot=-1};
      advance_link();in[0]=(Cmd){.slot=-1};
    }
    SPIN(requested[1]);
    assert(valid(&s) && begin_autosave() && finish_write(true)==1);
    SPIN(!q->active);
    if(!pass) {
      assert(riding(1) && s.railway.cart[1].mail==1);
      parked=s.railway.cart[1].clock;
      assert(parked);
    } else assert(!riding(1) && s.outfit[1]==CONDUCTOR && s.railway.log[1].trips==1);
    netreset();assert(savegame());closeworld();
    int status;
    assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  }
  assert(openworld(basepath,1,0,1)==1 && !badmain && valid(&s));
  assert(!s.railway.log[0].trips && s.railway.log[1].trips==1 && outfit_ready(CONDUCTOR));
  closeworld();
  puts("PASS TCP mail run, ghost parking, paused guest time, occupied rejoin, stamped saves and owner-swapped copies before and after delivery");
}
