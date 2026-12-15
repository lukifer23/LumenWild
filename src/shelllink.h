#pragma once
// Each diver calls a different hatchling on the same host step. Save
// while they're still at sea, rejoin and finish by swimming back together.
static void cove_visitor(const char *folder,int port,int pass) {
  netreset(); closeworld();
  snprintf(basepath,sizeof basepath,"%s/diver-guest",folder);
  if(!pass) assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1)); SPIN(joined);
  assert(me==1);
  openpage(PLAY);
  if(!pass) {
    assert(!s.reef.visited && turtle_focus(self())==2);
    button(3);
    assert(next.op==TURTLE_CALL && next.item==2);
    transmit(next);next=(Cmd){.slot=-1};transmit(next);
    SPIN(leading(2)==1);
    assert(leading(1)==0 && !s.reef.home);
  } else {
    assert(leading(1)==0 && leading(2)==1 && !s.reef.home);
    transmit((Cmd){.op=MARK,.item=1,.slot=-1});
    SPIN(home_count(&s,0)==2);
    assert(s.reef.home==3 && self()->score==60 && s.p[0].score==60);
  }
  crew_request(); SPIN(awaiting && stamp.ack[1]==awaiting);
  assert(!crew_copy(pass+1));
  netreset();
  assert(openworld(basepath,pass+1,1,0)==1 && me==0 && !s.p[1].active);
  if(!pass) {
    assert(leading(1)==1 && leading(2)==0 && !s.reef.home);
    assert(!self()->score && !s.p[1].score);
  } else {
    assert(s.reef.home==3 && leading(1)<0 && leading(2)<0);
    assert(self()->score==60 && s.p[1].score==60);
  }
  closeworld();
}
static Cmd cove_stick(int j) {
  Player *p=s.p+j;
  float x=(j ? 69.8f : 65.4f)-p->pos.x,z=87.6f-p->pos.z;
  float k=.76f/fmaxf(.8f,hypotf(x,z));
  float sn=sinf(p->yaw),cs=cosf(p->yaw);
  return (Cmd){.slot=-1,.dx=k*(cs*x+sn*z),.dz=k*(sn*x-cs*z),.bits=p->pos.y<16.26f ? JUMP : 0};
}
static void cove_link(const char *folder) {
  front();slot=1;
  snprintf(basepath,sizeof basepath,"%s/diver-host",folder);
  assert(!open_snapshot(basepath,slot,1,1701,0,0,true));
  openpage(PLAY);
  for(int j=0;j<2;j++) {
    Player *p=s.p+j;
    p->pos=j ? v(72.36f,14.27f,90.5f) : v(57.63f,16.05f,85.35f);
    p->ground=0;p->vy=0;
    V q;
    assert(turtle_at(0,j+1,1,&q));
    V d=add(q,mul(eyes(p),-1));
    p->yaw=atan2f(d.x,-d.z);
    p->pitch=atan2f(d.y,hypotf(d.x,d.z));
    in[j]=(Cmd){.slot=-1};
    assert(!blocked(p->pos) && turtle_focus(p)==j+1);
  }
  assert(valid(&s) && savegame());
  for(int pass=0;pass<2;pass++) {
    if(pass) assert(openworld(basepath,1,1,0)==1 && !s.p[1].active && leading(1)==0 && leading(2)==1);
    listenfd=listener(0,"127.0.0.1");
    struct sockaddr_in addr;socklen_t size=sizeof addr;
    assert(listenfd>=0 && !getsockname(listenfd,(void*)&addr,&size));
    pid_t pid=fork();assert(pid>=0);
    if(!pid) { cove_visitor(folder,ntohs(addr.sin_port),pass);_exit(0); }
    int op=pass ? MARK : TURTLE_CALL;
    for(int n=0;n<3200 && in[1].op!=op;n++) { pump();waitms(2); }
    assert(in[1].op==op && s.p[1].active);
    if(!pass) {
      assert(in[1].item==2);
      button(3);assert(next.op==TURTLE_CALL && next.item==1);
      in[0]=next;next=(Cmd){.slot=-1};
      advance_link();
      assert(leading(1)==0 && leading(2)==1);
    } else {
      for(int i=0;i<300 && home_count(&s,0)!=2;i++) {
        for(int j=0;j<2;j++) in[j]=cove_stick(j);
        advance_link();
        assert(valid(&s) && valid_coves(&s,(BlockRead){.blocks=world}));
      }
      in[0]=in[1]=(Cmd){.slot=-1};
      assert(s.reef.home==3 && self()->score==60 && s.p[1].score==60);
    }
    SPIN(requested[1]);
    assert(begin_autosave() && finish_write(true)==1);
    SPIN(!s.p[1].active);
    netreset();assert(savegame());closeworld();
    int status=0;
    assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  }
  assert(openworld(basepath,1,1,0)==1 && !s.p[1].active);
  assert(s.reef.home==3 && leading(1)<0 && leading(2)<0 && self()->score==60 && s.p[1].score==60);
  closeworld();
  puts("PASS TCP simultaneous hatchling calls, independent owner copies, rejoin mid-rescue, swim home and one reward each");
}
