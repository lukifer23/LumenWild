#pragma once
// A guest lights the watchfire, feeds it and lands the last blow of a
// raid. Both machines must agree on the holes and on the mended wall.
enum { RAID_X=44, RAID_Y=19, RAID_Z=48 };
static bool raid_equal(void) { return valid(&s) && valid_raid(&s); }
static int gap_cell(void) { return idx(RAID_X+4,RAID_Y,RAID_Z); }
static void raid_guest(const char *folder,int port) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/raid-guest",folder);
  assert(!mkdir(basepath,0700) && join("127.0.0.1",port,1));
  SPIN(joined);openpage(PLAY);
  int k=idx(RAID_X,RAID_Y,RAID_Z);
  assert(me==1 && s.raid.ready && !s.raid.phase && world[k]==WATCHFIRE);
  SPIN(dist(self()->pos,v(RAID_X+.5f,RAID_Y,RAID_Z+2.5f))<.6f);
  Hit h=aim(self());assert(h.k==k);
  int planks=self()->inv[BOARD];
  Cmd c={.slot=-1,.bits=USE};quote_use(self(),&c);transmit(c);
  SPIN(s.raid.phase==RAID_SET && world[k]==WATCHFIRE_LIT);transmit((Cmd){.slot=-1});
  assert(raid_equal() && self()->inv[BOARD]==planks-4);
  SPIN(raiding());
  SPIN(s.raid.fire==20);
  c=(Cmd){.slot=-1,.bits=USE};quote_use(self(),&c);transmit(c);
  SPIN(s.raid.fire==22);transmit((Cmd){.slot=-1});
  SPIN(world[gap_cell()]==AIR);assert(raid_equal() && wrecks(&s));
  SPIN(s.crit[12].hp==1 && attack_target(self(),aim(self()))==12);
  transmit((Cmd){.slot=-1,.bits=DIG});
  SPIN(s.raid.held==1);transmit((Cmd){.slot=-1});
  int stars=self()->inv[STAR];assert(stars>=4);
  SPIN(!s.raid.phase);
  assert(raid_equal() && !wrecks(&s) && world[gap_cell()]==BOARD && world[k]==WATCHFIRE);
  crew_request();SPIN(awaiting && stamp.ack[me]==awaiting);
  assert(!crew_copy(1));netreset();
  assert(openworld(basepath,1,0,0)==1 && !badmain && s.raid.held==1 && world[gap_cell()]==BOARD && raid_equal());
  closeworld();
}
static void raid_link(const char *folder) {
  front();slot=1;
  snprintf(basepath,sizeof basepath,"%s/raid-host",folder);
  assert(!open_snapshot(basepath,1,0,1713,0,0,true) && s.raid.ready);
  openpage(PLAY);
  for(int u=-12;u<=12;u++) for(int w=-12;w<=12;w++) {
    for(int y=RAID_Y;y<H;y++) world[idx(RAID_X+u,y,RAID_Z+w)]=AIR;
    for(int y=RAID_Y-4;y<RAID_Y;y++) world[idx(RAID_X+u,y,RAID_Z+w)]=y==RAID_Y-1 ? GRASS : DIRT;
  }
  world[idx(RAID_X,RAID_Y,RAID_Z)]=WATCHFIRE;world[gap_cell()]=BOARD;
  refresh_sky();nc=0;s.raid.built=1;
  Player *q=s.p+1;
  q->inv[BOARD]=20;q->inv[STAR]=0;
  self()->pos=v(RAID_X-3.5f,RAID_Y+.001f,RAID_Z+.5f);
  assert(valid(&s) && savegame());
  listenfd=listener(0,"127.0.0.1");
  struct sockaddr_in addr;socklen_t len=sizeof addr;
  assert(listenfd>=0 && !getsockname(listenfd,(void*)&addr,&len));
  pid_t pid=fork();assert(pid>=0);
  if(!pid) { raid_guest(folder,ntohs(addr.sin_port));_exit(0); }
  SPIN(s.p[1].active);
  s.tick=DUSK-900;
  place_guest(RAID_X+.5f,RAID_Y,RAID_Z+2.5f,-.5f);
  SPIN(s.raid.phase==RAID_SET);
  s.tick=DUSK-2;
  SPIN(raiding());
  s.raid.fire=20;
  SPIN(s.raid.fire==22);
  // Broken on its own tick, then sent before the next one begins.
  s.raid.lull=99;nc=0;assert(raid_break(gap_cell()) && nc==1);broadcast();
  for(int i=0;i<5;i++) { advance_link();s.raid.lull=99; }
  clear_raiders();s.raid.lull=0;s.raid.wave=raid_waves(0);s.raid.left=0;
  Mob *m=s.crit+12;
  m->kind=2;m->hp=1;m->wait=0;m->pos=v(RAID_X+.5f,RAID_Y+.2f,RAID_Z+5.f);s.wild.breed[12]=0;s.raid.near[12]=255;
  q->yaw=PI;q->pitch=-.2f;q->pos=v(RAID_X+.5f,RAID_Y+.001f,RAID_Z+2.9f);
  SPIN(s.raid.held==1);
  SPIN(!s.raid.phase);
  assert(raid_equal() && world[gap_cell()]==BOARD);
  SPIN(requested[1]);
  assert(begin_autosave() && finish_write(true)==1);
  SPIN(!s.p[1].active);
  netreset();assert(savegame());closeworld();
  int status=0;
  assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  puts("PASS TCP guest lights and feeds the watchfire, ends the raid, sees the wall mend and keeps a copy");
}
