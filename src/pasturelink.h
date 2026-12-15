#pragma once
#include "pasturetest.h"
// The guest uses the normal menu, the host owns the island. Closing
// either copy must leave the other copy and its party seats alone.
static void send_care(int op) {
  assert(page==COMPANIONS && pasture.op[cur]==op);
  button(0);
  assert(page==PLAY && next.op==CARE);
  transmit(next);
  next=(Cmd){.slot=-1};
}
static void guest_farm(const char *out,int port) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/guest",out);
  assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1));SPIN(joined);
  openpage(PLAY);
  assert(W==256 && me==1 && paw_focus(self())==0 && self()->inv[BUSH]==4);
  button(3);send_care(BEFRIEND);
  SPIN(companion(0));
  Bond *b=s.herd;
  assert(b->keeper==2 && self()->inv[BUSH]==3 && self()->inv[WOOL]==1);
  button(3);button(2);assert(page==NAME_ENTRY);
  while (*entry.name) button(2);
  for (const char *c="PIXEL";*c;c++) inscription_key(SDL_SCANCODE_A+*c-'A');
  button(6);
  assert(page==COMPANIONS);
  SPIN(!strcmp(b->name,"PIXEL"));
  button(12);button(12);button(14);
  send_care(CHANGE_COLLAR);
  SPIN(b->collar==1);
  // The 33rd plan exercises the high shape bit and an immediately
  // released trigger. Previously that bit represented a jump tap.
  float yaw=self()->yaw,pitch=self()->pitch;
  for(int k=0;k<2;k++) {
    transmit((Cmd){.slot=0,.yaw=PI/4});
    SPIN(self()->yaw>yaw+(k+1)*PI/4-.01f);
  }
  Hit h=aim(self());
  Plan a=facing_plan(self(),h,GRAZER_DEN,0);
  assert(!a.error && a.n==18);
  transmit((Cmd){.bits=USE|plan_bits(GRAZER_DEN,0),.slot=-1});
  transmit((Cmd){.slot=-1});
  SPIN(!self()->inv[BOARD]);
  assert(self()->ground && !self()->inv[WOOL] && self()->inv[LAMP]==2);
  for(int j=0;j<a.n;j++) assert(world[a.cells[j]]==a.blocks[j]);
  for(int k=0;k<2;k++) {
    transmit((Cmd){.slot=-1,.yaw=-PI/4});
    SPIN(self()->yaw<yaw+(1-k)*PI/4+.01f);
  }
  assert(paw_focus(self())==0 && fabsf(self()->pitch-pitch)<.001f);
  button(3);send_care(SEEK_CACHE);
  SPIN(b->order==SEARCHING);
  D scent=b->scent;
  netreset();
  // Rejoin after the host has advanced the island without this player.
  assert(join("127.0.0.1",port,1));SPIN(joined);
  assert(b->scent==scent && b->keeper==2 && !strcmp(b->name,"PIXEL"));
  SPIN(b->order==POINTING);
  crew_request();SPIN(stamp.ack[1]==awaiting && awaiting);
  assert(!crew_copy(1));
  assert(b->keeper==2 && !b->finds && !self()->inv[COPPER]);
  netreset();
  assert(openworld(basepath,1,0,1)==1 && me==0 && !badmain && valid(&s));
  assert(W==256 && b->order==POINTING && b->scent==scent && b->keeper==1);
  assert(!strcmp(b->name,"PIXEL") && b->collar==1);
  assert(!self()->inv[BOARD] && s.p[1].inv[BOARD]==16 && !s.p[1].active);
  V d=add(paw_center(scent),mul(self()->pos,-1));
  V goal=add(self()->pos,mul(d,1-1.8f/dist(paw_center(scent),self()->pos)));
  walk_to(goal.x,goal.z);
  look_at(add(s.crit[0].pos,v(0,.6f,0)));
  assert(paw_focus(self())==0);
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(b->finds==1 && self()->inv[COPPER]==2 && savegame());
  closeworld();
}
static void farm_link(const char *out) {
  front();
  snprintf(basepath,sizeof basepath,"%s/grazers",out);
  assert(!openworld(basepath,1,1,1701));
  openpage(PLAY);pasture_field();
  s.p[1]=*self();s.p[1].active=false;s.p[1].slot=5;
  self()->pos.x-=7;
  assert(expand_world(1,0) && valid(&s) && savegame());
  listenfd=listener(0,"127.0.0.1");assert(listenfd>=0);
  struct sockaddr_in addr;
  socklen_t len=sizeof addr;
  assert(!getsockname(listenfd,(void*)&addr,&len));
  pid_t pid=fork();
  assert(pid>=0);
  if (!pid) { guest_farm(out,ntohs(addr.sin_port));_exit(0); }
  // Keep the field still until the initial connection, then use actual
  // movement, placement and incoming actions for the rest of the run.
  for (int j=0;j<1600 && !s.p[1].active;j++) { pump();waitms(1); }
  assert(s.p[1].active);
  Bond *b=s.herd;
  SPIN(b->order==SEARCHING);
  SPIN(!s.p[1].active);
  D target=b->scent;
  for(int t=0;t<80;t++) step();
  assert(target && target==b->scent && b->keeper==2 && valid(&s));
  assert(savegame());
  SPIN(s.p[1].active);
  SPIN(requested[1]);
  assert(b->order==POINTING && !b->finds && !strcmp(b->name,"PIXEL"));
  assert(begin_autosave() && finish_write(true)==1);
  assert(stamp.ack[1]==requested[1]);
  SPIN(!s.p[1].active);
  netreset();
  assert(savegame());closeworld();
  int status;
  assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  assert(openworld(basepath,1,1,0)==1 && b->keeper==2 && valid(&s));
  assert(!b->finds && b->scent==target && b->order==POINTING && !strcmp(b->name,"PIXEL"));
  assert(self()->inv[BOARD]==16 && !s.p[1].inv[BOARD] && s.p[1].inv[BUSH]==3);
  closeworld();
  puts("PASS TCP guest bond, name, collar, den cost and high plan bit, interrupted search, rejoin, checkpoint, owner swap and independent treasure");
}
