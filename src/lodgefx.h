#pragma once
// Read only confirmed guest changes, including another player's handoff.
// Keep the visible effect for the first walk frame after a conversation.
typedef struct {
  D seed,rev[LODGERS],desk[LODGERS],pending[LODGERS];
  bool watching;
} GuestEvents;
static void lodge_feedback(GuestEvents *e) {
  bool playing=page==PLAY && !training && !sky.active && !down(me) && !s.loss;
  bool watch=playing || page==GUESTBOOK || (page==PLANS && lodge_plan(cur));
  bool fresh=watch && e->watching && e->seed==s.seed;
  for(int i=0;i<LODGERS;i++) {
    Lodger g=s.guests[i];
    if(!fresh) e->pending[i]=0;
    else if(e->rev[i]!=g.revision) {
      if(!g.desk && tracking==TRACK_PLACE+GUEST_ROUTE+i) tracking=0;
      D d=g.desk ? g.desk : e->desk[i];
      if(d) {
        V q=add(perch(d),v(0,.49f,0));
        V diff=add(q,mul(eyes(self()),-1));
        float r=dot(diff,diff);
        if(r<64) {
          e->pending[i]=d;
          if(playing && trace(eyes(self()),diff,1,BODY_RAY).k<0) {
            float loud=.45f*(1-sqrtf(r)*.125f);
            chime(g.desk ? CHIME_GLINT : CHIME_DROP,loud,.84f+i*.13f,0);
            cue(g.desk ? FXChink : FXRustle,loud,.8f+i*.11f,97);
          }
        }
      }
    }
    e->rev[i]=g.revision;
    e->desk[i]=g.desk;
    if(playing && e->pending[i]) {
      V center=perch(e->pending[i]);
      e->pending[i]=0;
      if(dist(self()->pos,center)>9) continue;
      for(int k=0;k<14;k++) {
        float a=k*2.4f;
        V radial=v(cosf(a),0,sinf(a));
        V pos=add(add(center,mul(radial,.34f)),v(0,.11f+(k%5)*.128f,0));
        V velocity=add(mul(radial,.008f+.004f*(k%3)),v(0,g.desk ? .051f : .02f,0));
        motes[emitted++%LEN(motes)]=(Mote){pos,velocity,s.tick,k%3 ? lodgeHue[i] : GOLD,true};
      }
    }
  }
  e->watching=watch;
  e->seed=s.seed;
}
