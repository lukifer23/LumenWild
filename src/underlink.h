#pragma once
// A guest stands on a falling plank, opens the shortcut and lands the
// last blow on the Delver. Both machines must hold the same rooms.
static bool link_equal(void) { return valid(&s) && valid_under_blocks(&s,world); }
static void deep_guest(const char *folder,int port) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/deep-guest",folder);
  assert(!mkdir(basepath,0700) && join("127.0.0.1",port,1));
  SPIN(joined);openpage(PLAY);
  assert(me==1 && s.under.built && link_equal());
  int pad=idx(padAt[3].x,PAD_Y,padAt[3].z);
  SPIN(world[pad]==AIR);assert(link_equal());
  SPIN(world[pad]==BOARD);assert(link_equal());
  SPIN(under_room(self()->pos)==BRAZIER_ROOM);
  Hit h=aim(self());assert(world[h.k]==WICK);
  Cmd c={.slot=-1,.bits=USE};quote_use(self(),&c);transmit(c);
  SPIN(s.under.opened&WAY_OPEN);
  assert(link_equal() && world[h.k]==WICK_LIT && at(93,8,43)==AIR);
  SPIN(under_room(self()->pos)==DEEP_HALL && s.under.phase==OPENS && delver_aim(self()));
  transmit((Cmd){.slot=-1,.bits=DIG});
  SPIN(s.under.wins[1]==1);transmit((Cmd){.slot=-1});
  assert(link_equal() && s.under.opened==3 && at(114,3,50)==AIR && !s.under.hp);
  SPIN(under_room(self()->pos)==DEEP_VAULT);
  h=aim(self());assert(plinth_at(h.k)==1);
  c=(Cmd){.slot=-1,.bits=USE};quote_use(self(),&c);transmit(c);
  SPIN(s.under.gear[1]==QUAKE_BOOTS);
  crew_request();SPIN(awaiting && stamp.ack[me]==awaiting);
  assert(!crew_copy(1));netreset();
  assert(openworld(basepath,1,1,0)==1 && !badmain && s.under.gear[0]==QUAKE_BOOTS && s.under.wins[0]==1 && link_equal());
  closeworld();
}
static void place_guest(float x,float y,float z,float pitch) {
  Player *q=s.p+1;
  q->pos=v(x,y+.001f,z);q->yaw=0;q->pitch=pitch;q->vy=0;q->hp=10;q->hurt=0;q->cool=0;
}
static void under_link(const char *folder) {
  front();slot=1;
  snprintf(basepath,sizeof basepath,"%s/deep-host",folder);
  assert(!open_snapshot(basepath,1,0,1701,0,0,true) && s.under.built);
  openpage(PLAY);nc=0;
  for(int i=0;i<M;i++) if(s.crit[i].kind==2) { s.crit[i].hp=0;s.crit[i].wait=30000; }
  place_guest(padAt[3].x+1,5,padAt[3].z+1,0);
  assert(valid(&s) && savegame());
  listenfd=listener(0,"127.0.0.1");
  struct sockaddr_in addr;socklen_t len=sizeof addr;
  assert(listenfd>=0 && !getsockname(listenfd,(void*)&addr,&len));
  pid_t pid=fork();assert(pid>=0);
  if(!pid) { deep_guest(folder,ntohs(addr.sin_port));_exit(0); }
  SPIN(s.p[1].active);
  SPIN(s.under.fall[3]>PAD_DROP);
  place_guest(88,5,67.5f,0);
  SPIN(!s.under.fall[3]);
  for(int i=0;i<5;i++) advance_link();
  place_guest(101.5f,3,54,-.15f);
  SPIN(s.under.opened&WAY_OPEN);
  place_guest(112,2,60.4f,-.1f);
  SPIN(s.under.hp);
  s.under.hp=1;s.under.pos=v(112,2,58);delver_phase(OPENS,110);
  SPIN(s.under.wins[1]==1);
  assert(!s.under.wins[0] && link_equal());
  place_guest(115.5f,2,44.8f,-.55f);
  SPIN(s.under.gear[1]==QUAKE_BOOTS);
  SPIN(requested[1]);
  assert(begin_autosave() && finish_write(true)==1);
  SPIN(!s.p[1].active);
  netreset();assert(savegame());closeworld();
  int status=0;
  assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  puts("PASS TCP guest sees planks fall and return, opens the shortcut, beats the Delver, takes gear and keeps a copy");
}
