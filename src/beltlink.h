#pragma once
static void guest_belt(const char *folder,int port,int pass) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/belt-guest",folder);
  if(!pass) assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1));SPIN(joined);
  assert(me==1 && W==256);
  openpage(PLAY);button(2);freeze=0;trigger_edge(1);
  assert(page==BELTS && rack.readable);
  const ToolBelt *chosen=readyBelts+2;
  Player *p=self();
  if(!pass) {
    assert(rack.library.source<0 && rack.selected==0);
    button(12);button(12);button(3);
    assert(rack.page==BELT_EDIT && !memcmp(chosen->items,rack.draft.items,8));
    button(10);button(10);button(4);button(2);
    assert(page==NAME_ENTRY && entry.origin==BELTS);
    while(*entry.name) button(2);
    key(SDL_SCANCODE_P);key(SDL_SCANCODE_1);key(SDL_SCANCODE_RETURN);
    assert(page==BELTS && !strcmp(rack.draft.name,"P1"));
    button(6);assert(rack.page==BELT_SHELF && rack.selected==READY_BELTS && rack.cell==2);
    button(0);
    assert(page==PLAY && next.op==WEAR_BELT && next.slot==-1 && !next.bits && next.item==2);
    transmit(next);transmit((Cmd){.slot=-1});
    SPIN(!memcmp(p->belt,chosen->items,8));
  } else {
    assert(rack.selected==READY_BELTS && !strcmp(belt_choice()->name,"P1") && rack.cell==2);
    button(1);
  }
  assert(p->slot==2 && !memcmp(p->belt,chosen->items,8));
  assert(p->inv[BOARD]==7 && p->inv[BRICK]==0 && p->inv[LAMP]==2);
  assert(s.p[0].inv[BOARD]==39 && !memcmp(s.p[0].belt,readyBelts[1].items,8));
  crew_request();SPIN(awaiting && stamp.ack[1]==awaiting);
  assert(!crew_copy(1+pass));
  netreset();
  assert(openworld(basepath,1+pass,1,0)==1 && !me);
  assert(self()->slot==2 && !memcmp(self()->belt,chosen->items,8) && self()->inv[BOARD]==7);
  closeworld();
}
static void belt_link(const char *folder) {
  front();slot=1;
  snprintf(basepath,sizeof basepath,"%s/belt-host",folder);
  assert(!open_snapshot(basepath,1,1,1701,0,0,true) && expand_world(2,0));
  openpage(PLAY);
  assert(wear_belt(self(),readyBelts[1].items,3));
  Player *p=s.p+1;
  self()->inv[BOARD]=39;p->inv[BOARD]=7;p->inv[LAMP]=2;p->inv[BRICK]=0;
  int pack[ITEMS];memcpy(pack,p->inv,sizeof pack);assert(savegame());
  for(int pass=0;pass<2;pass++) {
    if(pass) assert(openworld(basepath,1,1,0)==1 && !p->active);
    listenfd=listener(0,"127.0.0.1");
    struct sockaddr_in addr;socklen_t size=sizeof addr;
    assert(listenfd>=0 && !getsockname(listenfd,(void*)&addr,&size));
    pid_t pid=fork();assert(pid>=0);
    if(!pid) { guest_belt(folder,ntohs(addr.sin_port),pass);_exit(0); }
    SPIN(requested[1]);
    assert(p->slot==2 && !memcmp(p->belt,readyBelts[2].items,8));
    assert(!memcmp(pack,p->inv,sizeof pack) && self()->slot==3);
    assert(begin_autosave() && finish_write(true)==1);
    SPIN(!p->active);
    netreset();assert(savegame());closeworld();
    int status=0;assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
    BeltLibrary host;
    assert(load_belts(&host) && host.source<0);
  }
  puts("PASS guest named and equipped a local belt, independent packs and copies, both players reopened, guest rejoined with same shortcuts");
}
