#pragma once
// Distance, not video frames, sets the wheel cadence. One pair of
// axles passes a joint every three blocks. Skip any backlog on rejoin.
static void rail_feedback(bool playing) {
  static struct {
    D seed,tick;
    int seat;
    bool ready;
    Cart cart[N];
    float roll[N];
    uint16_t trips[N];
  } last;
  bool listen=playing && !s.loss && !training && !sky.active && !down(me);
  bool fresh=last.ready && last.seat==me && last.seed==s.seed && s.tick-last.tick<16;
  if(listen && fresh && last.tick==s.tick) return;
  last.tick=s.tick;last.seat=me;last.seed=s.seed;last.ready=listen;
  for(int i=0;i<N;i++) {
    Cart *c=s.railway.cart+i,prev=last.cart[i];
    int n=s.railway.log[i].trips;
    bool won=n>last.trips[i] || (prev.mail==ALL_MAIL && !c->clock && c->flash && at_depot(c->tie));
    last.cart[i]=*c;
    last.trips[i]=n;
    if(!listen || !fresh || !present_player(i)) { last.roll[i]=0;continue; }
    float volume=i==me ? 1 : .66f*limit(1-dist(self()->pos,s.p[i].pos)/16,0,1);
    if(volume<.05f) { last.roll[i]=0;continue; }
    if(!c->tie) {
      last.roll[i]=0;
      if(prev.tie) cue(FXDeck,.46f*volume,.91f,5);
      continue;
    }
    if(!prev.tie) {
      cue(FXLatch,.56f*volume,.84f,0);
      chime(CHIME_DEPOT,.41f*volume,.75f,93);
    } else if(c->speed) {
      float distance=dist(cart_pos(c),cart_pos(&prev));
      last.roll[i]+=distance;
      if(last.roll[i]>=3 || !prev.speed) {
        float speed=c->speed*(1.f/CART_TOP);
        float gain=volume*(.19f+speed*.105f),rate=.84f+.15f*speed;
        last.roll[i]=fmodf(last.roll[i],3);
        chime(CHIME_WHEELS,gain,rate,0);
        chime(CHIME_WHEELS,gain*.78f,rate*1.16f,117-61*speed);
      }
    }
    if(prev.cruise && !c->cruise) chime(CHIME_BRAKE,.53f*volume,.96f,0);
    if(c->turn && c->turn!=prev.turn) cue(FXLatch,volume*.31f,1.42f,0);
    if(c->charge>prev.charge) {
      chime(CHIME_SAIL,volume*.65f,1.66f,0);
      chime(CHIME_CAST,volume*.35f,.81f,14);
    }
    if(won) {
      static const float notes[]={.75f,1,1.25f,1.5f,2};
      for(int j=0;j<LEN(notes);j++) chime(CHIME_DEPOT,.47f*volume,notes[j],92*j);
      chime(CHIME_PIPE,.39f*volume,1.33f,426);
    } else {
      if(c->whistle>prev.whistle) chime(CHIME_PIPE,volume*.46f,1,0);
      if(c->mail & ~prev.mail) {
        float note=(float[]){1,1.25f,1.5f}[three_count(c->mail)-1];
        chime(CHIME_DEPOT,volume*.64f,note,0);
        chime(CHIME_READY,volume*.51f,note,148);
      } else if(prev.tie && c->bell>prev.bell)
        chime(CHIME_DEPOT,.46f*volume,c->stuck>=TRACK_BUSY ? .57f : .84f,0);
    }
  }
}
