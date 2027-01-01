// A host and a guest on two processes with separate save folders. The
// only messages on the TCP link are the normal game protocol.
// Ask the OS for a free port so sanitizer, ARM and desktop runs can
// coexist. The real crew menu still opens the listener on loopback.
static int testPort;
#define LW_TEST_PORT testPort
#include <stdbool.h>
static bool earlierIsland=true;
#define LW_BEFORE_UNDERWAY earlierIsland
#define main lumenwild_entry
#include "main.c"
#undef main
#include <sys/wait.h>
static bool wide;
static int remaining(void) { return wide ? 4 : 10; }

static void failure_and_retry(void) {
  assert(openworld(basepath,2,1,1703)==0 && savegame());
  D committed=stamp.tick;
  step();
  char path[670];
  snprintf(path,sizeof path,"%s.new",savefile);
  assert(!mkdir(path,0700));
  requested[1]=21;
  assert(begin_autosave() && finish_write(true)<0);
  assert(stamp.flags==WRITE_FAULT && !stamp.ack[1] && stamp.tick==committed && dirty);
  assert(!rmdir(path));
  assert(begin_autosave());
  requested[1]=22;
  assert(finish_write(true)==1 && !stamp.flags && stamp.ack[1]==21);
  assert(savegame() && stamp.ack[1]==22);
  assert(crew_copy(2));
  int held=copy_lock(basepath,3);
  assert(held>=0 && crew_copy(3) && empty_slot(basepath,3));
  close(held);
  closeworld();
  puts("PASS failed checkpoint unconfirmed, request during write deferred, retry acknowledged, occupied and busy slots protected");
}

static void show_room(const char *name) {
  assert(page==CREW);
  paint();
  grab(basepath,name);
}
static void advance_link(void) {
  pump();
  assert(!neterr);
  if (!client) { step(); broadcast(); }
  waitms(2);
}
#define SPIN(condition) do { int n=0; while (!(condition) && ++n<3200) advance_link(); assert(condition); } while (0)
static void assert_wall(void) {
  assert(s.deeds[0]==(wide ? 12 : 6));
  if (wide) {
    assert(W==256 && s.far.visits==2);
    for(int x=191;x<=193;x++) for(int y=16;y<=17;y++) assert(at(x,y,143)==BOARD);
  }
  for(int x=63;x<=65;x++) for(int y=18;y<=19;y++) assert(at(x,y,69)==BOARD);
}
static void friend_process(const char *out) {
  netreset();
  closeworld();
  snprintf(basepath,sizeof basepath,"%s/friend",out);
  assert(!mkdir(basepath,0700));
  generate(7101,1);
  assert(W==128);
  assert(join("127.0.0.1",PORT,2));
  SPIN(joined && s.p[2].active);
  assert(me==2 && self()->inv[BOARD]==16);
  if (wide) {
    // This drawing exists only in the guest's own folder. The host
    // receives geometry with one placement, never a profile or name.
    PlanBook shelf;
    Drawing wall={.name="RIVER SCREEN",.form={.width=3,.height=2,.length=1}};
    for (int y=0;y<2;y++) for (int x=0;x<3;x++)
      wall.form.blocks[wall.form.n++]=tile_offset(x,y,0)|(BOARD<<9);
    assert(read_plans(&shelf) && !write_drawing(&shelf,0,&wall));
    openpage(PLAY);
    button(6); button(9); button(8); button(0);
    assert(page==PLAY && !builder.on && draftMode==STAMP_PLAN);
    button(8);
    Cmd c={.slot=-1,.bits=USE|DIG};
    draft_action(self(),&c);
    assert((c.bits&(PERSONAL_PLAN|DIG|FLIP_PLAN))==(PERSONAL_PLAN|FLIP_PLAN));
    c.surface++;
    transmit(c);
    SPIN(strstr(self()->note,"TARGET CHANGED"));
    assert(self()->inv[BOARD]==16 && !s.deeds[0]);
    c.surface--;
    transmit(c);
    transmit((Cmd){.slot=-1});
    button(4);
    assert(!draftMode);
  } else transmit((Cmd){.slot=-1,.bits=USE|plan_bits(WALL,0)});
  SPIN(self()->inv[BOARD]==10);
  if (wide) {
    assert(W==256 && s.far.layout==6);
    transmit((Cmd){.slot=-1,.op=FERRY,.item=2});
    SPIN(coast_at(self()->pos)==1 && near_port(self()->pos));
    transmit((Cmd){.slot=-1,.op=MARK,.item=65536});
    SPIN(pin_column(&s,me)==65536);
    transmit((Cmd){.slot=-1,.pit=-.49f,.bits=USE|plan_bits(WALL,0)});
    SPIN(self()->inv[BOARD]==remaining());
  }
  assert_wall();
  openpage(PLAY);
  button(6); button(10);
  assert(page==CREW && !copyTo);
  button(0);
  assert(awaiting && stamp.ack[me]!=awaiting);
  show_room("asking");
  SPIN(stamp.ack[me]==awaiting);
  assert(strstr(crew_status(),"CONFIRMED"));
  show_room("confirmed");
  button(3); assert(copyTo==1);
  show_room("take-copy");
  State before=s;
  button(0);
  assert(!copyTo && strstr(notice,"COPY 01 READY"));
  assert(!memcmp(&s,&before,sizeof s));
  assert(!empty_slot(basepath,1) && crew_copy(1));
  show_room("copied");
  netreset();
  assert(openworld(basepath,1,0,0)==1 && !badmain && me==0);
  assert(self()->inv[BOARD]==remaining() && self()->inv[COPPER]==13 && s.p[2].inv[BOARD]==16);
  assert(s.fitted[0]==FINS && s.outfit[0]==2 && s.anglers[0].fish==3 &&
         s.lastFall[0].cause==FALL && pin_column(&s,0)==(wide ? 65536 : 42) && !pin_column(&s,2));
  assert(s.vault[WOOL]==17 && s.p[0].active && !s.p[2].active);
  assert_wall();
  closeworld();
  // Rejoin the original seat before leaving without another save request.
  assert(join("127.0.0.1",PORT,2));
  SPIN(joined);
  assert(me==2 && s.fitted[2]==FINS && self()->inv[BOARD]==remaining());
  if (wide) {
    assert(coast_at(self()->pos)==1 && pin_column(&s,2)==65536);
    transmit((Cmd){.op=REGATTA,.slot=-1});
    SPIN(s.far.sailing[me] && s.far.time[me]);
  }
  transmit((Cmd){.slot=-1,.op=MARK,.item=1+54+55*W});
  SPIN(s.waypoint[2]==1+54+55*W);
  netreset();
}
static void host_process(const char *out) {
  strcpy(basepath,out);
  crewCheck=1;
  slot=1;
  assert(openworld(basepath,1,1,1701)==0);
  if (wide) assert(expand_world(6,LONG_DAYS));
  self()->pos.x=61.5f;
  Player *friend=s.p+2;
  friend->yaw=PI;
  friend->pitch=-.498f;
  friend->inv[COPPER]=13;
  s.fitted[2]=FINS;
  s.outfit[2]=2;
  s.anglers[2].fish=3;
  s.waypoint[2]=42;
  s.lastFall[2]=(FallSite){13,18,14,FALL};
  s.vault[WOOL]=17;
  openpage(PLAY); button(6); button(10);
  show_room("solo");
  button(0); assert(stamp.tick==s.tick && !dirty);
  testPort=0;
  button(2); assert(listenfd>=0);
  struct sockaddr_in local;
  socklen_t len=sizeof local;
  assert(!getsockname(listenfd,(struct sockaddr*)&local,&len) && local.sin_port);
  testPort=ntohs(local.sin_port);
  show_room("open");
  pid_t pid=fork();
  assert(pid>=0);
  if (!pid) { friend_process(out); _exit(0); }
  SPIN(s.p[2].active);
  button(2);
  assert(listenfd>=0 && strstr(notice,"LEAVE FIRST"));
  show_room("crew");
  SPIN(s.p[2].inv[BOARD]==remaining());
  assert_wall();
  SPIN(requested[2]);
  assert(milestone && !stamp.ack[2]);
  assert(begin_autosave());
  assert(!stamp.ack[2] && stamp.flags==WRITE_BUSY);
  assert(finish_write(true)==1 && stamp.ack[2]==requested[2]);
  State saved;
  assert(loadfile(savefile,&saved)==1 && saved.p[2].inv[BOARD]==remaining() && saved.deeds[0]==(wide ? 12 : 6));
  SPIN(s.waypoint[2]==1+54+55*W);
  SPIN(!s.p[2].active);
  int status=0;
  assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  assert(milestone);
  button(2);
  assert(listenfd<0 && !dirty);
  closeworld();
  assert(openworld(basepath,1,0,1)==1 && s.p[2].inv[BOARD]==remaining() && !s.p[2].active);
  assert(s.waypoint[2]==1+54+55*W && self()->inv[BOARD]==16 && s.vault[WOOL]==17);
  assert_wall();
  if (wide) {
    PlanBook library;
    assert(read_plans(&library) && library.source==-1);
    puts("PASS guest-local drawing, TCP stale aim refused, mirror placement billed to guest, saved copy and no host library changes");
    assert(s.far.sailing[2] && s.far.time[2] && !s.far.sailing[0] && !s.far.time[0]);
    puts("PASS remote pier wall, shared voyage, pin 65536, guest copy, rejoin and skiff retained");
  }
  closeworld();
  puts("PASS saved solo, hosted in place, guest built, host confirmed disk write, guest rejoined, host closed and reopened");
  puts("PASS guest kept independent host copy with both packs, outfit, gear, fish, vault, waypoint, fall site and wall");
}
#include "pasturelink.h"
#include "outinglink.h"
#include "raillink.h"
#include "milllink.h"
#include "vaultlink.h"
#include "underlink.h"
#include "raidlink.h"
#include "beltlink.h"
#include "bracelink.h"
#include "songlink.h"
#include "lodgelink.h"
#include "runlink.h"
#include "kitlink.h"
#include "shelllink.h"
#include "postlink.h"
#include "mooncrew.h"
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<550 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures(); front();
  host_process(argv[1]);
  failure_and_retry();
  char group[600];
  snprintf(group,sizeof group,"%s/large",argv[1]);
  wide=true;
  host_process(group);
  farm_link(argv[1]);
  outing_link(argv[1]);
  stalled_driver();
  rail_link(argv[1]);
  kitchen_link(argv[1]);
  vault_link(argv[1]);
  earlierIsland=false;
  under_link(argv[1]);
  raid_link(argv[1]);
  earlierIsland=true;
  belt_link(argv[1]);
  brace_link(argv[1]);
  duet_link(argv[1]);
  lodge_link(argv[1]);
  run_link(argv[1]);
  kit_link(argv[1]);
  cove_link(argv[1]);
  post_link(argv[1]);
  hollow_link(argv[1]);
}
