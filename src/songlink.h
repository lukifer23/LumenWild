#pragma once
// The crew writes opposite sides of a duet in the same tick. The first
// edit commits, the second must reconcile with the first, then the guest
// keeps a standalone playable copy. No synchronization outside the game.
static void check_duet(void) {
  const Song *a=s.songs;
  assert(a->revision==2 && a->pages==2 && pitch_at(a,0,0)==1 && pitch_at(a,0,1)==2);
  assert(pitch_at(a,1,0)==3 && pitch_at(a,2,16)==2);
  assert(song_contents(a) && world[idx(64,18,65)]==MUSIC_ON);
}
static void guest_duet(const char *folder,int port,int pass) {
  netreset();closeworld();
  snprintf(basepath,sizeof basepath,"%s/duet-guest",folder);
  if(!pass) assert(!mkdir(basepath,0700));
  assert(join("127.0.0.1",port,1));SPIN(joined);
  assert(me==1);
  next=(Cmd){.slot=-1};
  openpage(PLAY);button(3);freeze=0;
  assert(page==STUDIO && studio.slot==HOME_SONG);
  if(!pass) {
    assert(!studio.original.revision);
    button(14);button(11);button(0);   // second bell
    button(4);button(13);button(10);button(10);button(0); // bass second page
    button(6);
    assert(studio.mode==PIANO_SENDING && next.op==WRITE_SONG);
    transmit(next);transmit((Cmd){.slot=-1});
    next=(Cmd){.slot=-1};
    SPIN(s.songs[0].revision==1);
    studio_reply(millis());
    assert(studio.mode==PIANO_CONFLICT && !pitch_at(&studio.draft,0,0));
    button(1);assert(studio.mode==PIANO_GRID && studio_changed());
    button(6);assert(studio.mode==PIANO_CONFLICT);
    button(0);
    assert(studio.mode==PIANO_GRID && studio_changed() && studio.original.revision==1);
    assert(pitch_at(&studio.draft,0,0)==1 && pitch_at(&studio.draft,0,1)==2);
    trigger_edge(0);assert(!pitch_at(&studio.draft,0,0) && studio.draft.revision==1);
    trigger_edge(1);assert(pitch_at(&studio.draft,0,0));
    button(6);assert(next.op==WRITE_SONG && next.song.revision==1);
    transmit(next);transmit((Cmd){.slot=-1});
    SPIN(s.songs[0].revision==2);studio_reply(millis());
    assert(page==PLAY);
  } else {
    assert(!studio_changed() && studio.original.revision==2);
    button(1);assert(page==PLAY);
  }
  check_duet();
  crew_request();SPIN(awaiting && stamp.ack[1]==awaiting);
  assert(!crew_copy(1+pass));
  netreset();
  assert(openworld(basepath,1+pass,1,0)==1 && !me && committedHeader.magic==SONG_MAGIC);
  check_duet();closeworld();
}
static void duet_link(const char *folder) {
  front();slot=1;
  snprintf(basepath,sizeof basepath,"%s/duet-host",folder);
  assert(!open_snapshot(basepath,1,1,1701,0,0,true));
  openpage(PLAY);
  walk_to(64.5f,67.5f);
  look_at(v(64.5f,17.99f,65.5f));use_shape(CHIMES,1);
  int k=idx(64,18,65);
  assert(look_at(v(64.5f,18.49f,65.5f)).k==k);
  use_shape(SINGLE,1);
  assert(world[k]==MUSIC_ON && self()->inv[BOARD]==15);
  Player *p=s.p+1;
  p->pos=v(66.5f,self()->pos.y,65.5f);
  p->yaw=-PI/2;p->pitch=self()->pitch;
  assert(aim(p).k==k && savegame() && committedHeader.magic==LIGHT_MAGIC);
  for(int pass=0;pass<2;pass++) {
    if(pass) assert(openworld(basepath,1,1,0)==1 && !p->active);
    listenfd=listener(0,"127.0.0.1");
    struct sockaddr_in addr;socklen_t size=sizeof addr;
    assert(listenfd>=0 && !getsockname(listenfd,(void*)&addr,&size));
    pid_t pid=fork();assert(pid>=0);
    if(!pid) { guest_duet(folder,ntohs(addr.sin_port),pass);_exit(0); }
    if(!pass) {
      next=(Cmd){.slot=-1};button(3);freeze=0;
      assert(page==STUDIO);
      button(0);button(10);button(11);button(11);button(0); // bell and reed
      button(6);assert(studio.mode==PIANO_SENDING && next.op==WRITE_SONG);
      for(int i=0;i<3200 && in[1].op!=WRITE_SONG;i++) { pump();waitms(2); }
      assert(in[1].op==WRITE_SONG && in[1].song.pages==2 && !s.songs[0].revision);
      in[0]=next;next=(Cmd){.slot=-1};advance_link();
      studio_reply(millis());
      assert(page==PLAY && s.songs[0].revision==1 && !pitch_at(s.songs,0,1));
    }
    SPIN(requested[1]);check_duet();
    assert(self()->inv[BOARD]==15 && p->inv[BOARD]==16);
    assert(begin_autosave() && finish_write(true)==1);
    SPIN(!p->active);
    netreset();assert(savegame());closeworld();
    int status=0;
    assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
  }
  puts("PASS TCP same-tick duet, stale save rejected, both edits combined, host restart, guest copies and rejoin");
}
