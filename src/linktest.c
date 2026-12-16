// Drop a live stream half way through an edit, then use only menu inputs
// to protect the received build, cancel a retry and find the same host.
#define main lumenwild_entry
#include "main.c"
#undef main

static int server,fd;
static U good[CAP];
static int bytes;
static D before;
static State held;
static void check_held(void) {
  assert(page==LOST_LINK && me==1 && heldWorld && client && !joined && !neterr);
  assert(W==256 && before==digest(world,SZ) && !memcmp(&s,&held,sizeof s));
}
static void show(const char *name) {
  paint(); grab(basepath,name);
}
static void offline(void) {
  for (int i=0;i<500 && !neterr;i++) { pump(); waitms(1); }
  assert(neterr); link_interrupted();
  check_held();
}
static void accept_guest(void) {
  assert(page==WAITING);
  fd=accept(server,NULL,NULL);
  assert(fd>=0);
  pump();
  struct pollfd f={fd,POLLIN,0};
  assert(poll(&f,1,400)==1);
  U hello[18];
  assert(recv(fd,hello,18,MSG_WAITALL)==18 && hello[16]==1 && hello[17]==WIRE_REV);
}
static void write_data(const U *data,int n) {
  while (n>0) {
    int part=send(fd,data,min(n,8192),0);
    assert(part>0);
    data+=part;
    n-=part;
    pump();
  }
}
static void arrive(void) {
  write_data(good,bytes);
  for (int i=0;i<500 && !joined;i++) { pump(); waitms(1); }
  assert(joined && me==1 && !heldWorld && !wrongWorld && W==256);
  openpage(PLAY);
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<550 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  signal(SIGPIPE,SIG_IGN);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures(); front();
  // A different seed mirrors the floor puzzles. Send a complete,
  // independently generated host so rejection tests world identity.
  generate(3713,1);
  assert(expand_world(4,FAIR_SKIES));
  s.p[1].active=1;
  int otherBytes=snapshot(1);
  U *other=malloc(otherBytes);assert(other);
  memcpy(other,packet,otherBytes);
  generate(3701,1);
  assert(expand_world(4,FAIR_SKIES));
  s.p[1].active=1;
  s.p[1].inv[BOARD]=11;
  s.p[2].active=1;
  s.vault[COPPER]=39;
  put(253,34,255,GLASS);
  set_pin(&s,1,65536);
  bytes=snapshot(1);
  assert(bytes>8192 && bytes<CAP);
  memcpy(good,packet,bytes);
  front();
  server=listener(0,"127.0.0.1");
  assert(server>=0);
  struct sockaddr_in a;
  socklen_t len=sizeof a;
  assert(!getsockname(server,(void *)&a,&len));
  assert(join("127.0.0.1",ntohs(a.sin_port),1));
  openpage(WAITING); accept_guest(); arrive();
  held=s;
  before=digest(world,SZ);
  Head partial={MAGIC,128,0,3};
  write_data((U *)&partial,sizeof partial);
  write_data(good,75);
  close(fd);
  offline(); show("unplugged");
  button(3); assert(copyTo==1);
  button(0); assert(!copyTo && strstr(notice,"COPY 01 READY"));
  check_held(); show("copy-safe");
  button(0); accept_guest(); button(1); check_held(); close(fd);
  button(0); accept_guest();
  // Same revision and seed, but a different character.
  Head swap;
  memcpy(&swap,good,sizeof swap);
  swap.type=12;
  write_data((U *)&swap,16); write_data(good+16,bytes-16);
  offline(); close(fd);
  button(0); accept_guest();
  write_data(other,otherBytes);
  free(other);
  offline(); assert(wrongWorld && strstr(notice,"DIFFERENT WORLD")); close(fd);
  show("other-host");
  button(0); accept_guest(); arrive();
  assert(!memcmp(&held,&s,sizeof s));
  close(fd); offline(); button(1);
  assert(!heldWorld && !client && page==TITLE);
  close(server);
  assert(openworld(basepath,1,0,0)==1 && W==256 && !badmain);
  assert(me==0 && self()->inv[BOARD]==11 && s.vault[COPPER]==39 &&
         pin_column(&s,0)==65536 && !s.p[1].active && !s.p[2].active);
  assert(before==digest(world,SZ) && at(253,34,255)==GLASS);
  closeworld();
  puts("PASS truncated edit, guest rescue copy, cancel, refuse wrong seat and world, retry and reopen last complete world");
}
