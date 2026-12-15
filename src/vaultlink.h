#pragma once
// Two explorers finish different branches. Reopen the host before the
// guest returns for the cache, then compare the independent crew copies.
static Cmd light_tap(Player *p,int k) {
  assert(vault_hit(p,aim(p)).k==k);
  Cmd c={.slot=-1,.bits=USE};
  quote_use(p,&c);
  assert((c.bits&QUOTED_USE) && c.surface);
  return c;
}
static void second_keeper(const char *folder,int port,int pass) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/prism-guest",folder);
  if(!pass) assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1));SPIN(joined);
  openpage(PLAY);
  assert(me==1 && W==256 && has_halls(&s) && valid_hall_blocks(&s,world));
  VaultMap m=vault_map(s.seed,1);
  if(!pass) {
    int first=crystal_cell(m.goal[0],W),second=crystal_cell(m.goal[1],W);
    SPIN(world[first]==SENSOR_ON);
    assert(world[second]==SENSOR && !room_clear(&s,1));
    transmit(light_tap(self(),crystal_cell(m.mirror[3],W)));
    SPIN(room_clear(&s,1));
    assert(world[second]==SENSOR_ON && !room_taken(&s,1));
  } else {
    int k=vault_prize(1,W);
    assert(room_clear(&s,1) && world[k]==LIGHT_CACHE && !outfit_ready(LAMPLIGHTER));
    Cmd tap=light_tap(self(),k);
    transmit(tap);SPIN(room_taken(&s,1));
    assert(world[k]==EMPTY_CACHE && outfit_ready(LAMPLIGHTER));
    int stock=self()->inv[BOARD];
    transmit(tap);SPIN(strstr(self()->note,"TARGET CHANGED"));
    assert(self()->inv[BOARD]==stock);
    transmit((Cmd){.slot=-1,.op=DRESS,.item=LAMPLIGHTER});SPIN(s.outfit[1]==LAMPLIGHTER);
  }
  assert(valid_hall_blocks(&s,world));
  crew_request();SPIN(awaiting && stamp.ack[me]==awaiting);
  assert(!crew_copy(1+pass));
  netreset();
  assert(openworld(basepath,1+pass,1,0)==1 && !badmain && !movedOnLoad && !me);
  assert(room_clear(&s,1) && room_taken(&s,1)==pass && valid_hall_blocks(&s,world));
  assert(self()->inv[BOARD]==20+pass*blueprint(SUN_ARCH).cost[BOARD]);
  if(pass) assert(s.outfit[0]==LAMPLIGHTER && self()->score==100);
  closeworld();
}
static void vault_link(const char *folder) {
  front();slot=1;
  snprintf(basepath,sizeof basepath,"%s/prism-host",folder);
  assert(!open_snapshot(basepath,1,1,1701,0,0,true) && expand_world(2,0));
  openpage(PLAY);
  Player *p=self(),*q=s.p+1;
  nc=0;
  for(int j=0;j<HALLS;j++) {
    VaultMap m=vault_map(s.seed,j);
    for(int n=0;n<m.count;n++) {
      Crystal c=m.mirror[n];
      int dir=(c.aim+3*(j==1 && n%2))&3;
      assert(change(crystal_cell(c,W),BEND_N+dir));
    }
    drive_receivers();
    if(j!=1) use_vault(p,vault_prize(j,W),j);
  }
  assert(claimed_rooms(&s)==2 && !room_clear(&s,1));
  q->inv[BOARD]=20;
  int hostSupply=p->inv[BOARD];
  for(int i=0;i<2;i++) {
    Crystal c=vault_map(s.seed,1).mirror[i*2+1];
    int toward=c.z>room_z(1) ? 1 : -1;
    Player *seat=s.p+i;
    seat->pos=v(c.x+.5f,4,room_z(1)+.5f+toward);
    seat->yaw=toward==1 ? PI : 0;seat->pitch=0;seat->ground=1;
    assert(!blocked(seat->pos));
  }
  assert(valid(&s) && savegame());
  for(int pass=0;pass<2;pass++) {
    if(pass) {
      assert(openworld(basepath,1,1,0)==1 && !q->active && room_clear(&s,1));
      q->pos=v(39.92f,4,room_z(1)+.5f);q->yaw=-PI*.5f;q->pitch=0;q->ground=1;
    }
    listenfd=listener(0,"127.0.0.1");
    struct sockaddr_in addr;socklen_t len=sizeof addr;
    assert(listenfd>=0 && !getsockname(listenfd,(void*)&addr,&len));
    pid_t pid=fork();assert(pid>=0);
    if(!pid) { second_keeper(folder,ntohs(addr.sin_port),pass);_exit(0); }
    SPIN(q->active);
    if(!pass) {
      int k=crystal_cell(vault_map(s.seed,1).mirror[1],W);
      in[0]=light_tap(p,k);advance_link();in[0]=(Cmd){.slot=-1};
    }
    SPIN(requested[1]);
    assert(room_clear(&s,1) && room_taken(&s,1)==pass && valid_hall_blocks(&s,world));
    assert(begin_autosave() && finish_write(true)==1);
    SPIN(!q->active);
    netreset();assert(savegame());closeworld();
    int status=0;
    assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  }
  assert(openworld(basepath,1,1,0)==1 && valid(&s) && !movedOnLoad);
  assert(outfit_ready(LAMPLIGHTER) && s.outfit[1]==LAMPLIGHTER);
  assert(p->inv[BOARD]==hostSupply && q->inv[BOARD]==20+blueprint(SUN_ARCH).cost[BOARD]);
  assert(q->score==100 && !q->active);
  closeworld();
  puts("PASS TCP Twin Tide solved from two seats, guest disconnect and host reopen before reward, rejected duplicate, both owner copies");
}
