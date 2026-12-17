#pragma once
// The directory reads live entries. Only an edit has a draft and its
// original revision. Opening the atlas or pressing B never writes it.
enum { POST_LIST,POST_EDIT,POST_ERASE };
static struct {
  int mode,origin,from,preset;
  bool zoom,existing,custom;
  Letter letter;
} signDesk;
static int post_total(void) {
  int n=0;
  for(int i=0;i<POSTS;i++) n+=s.posts[i].base!=0;
  return n;
}
static int next_post(int i,int step) {
  for(int n=1;n<=POSTS;n++) {
    int j=(i+step*n+POSTS)%POSTS;
    if(s.posts[j].base) return j;
  }
  return 0;
}
static void post_directory(int initial) {
  int from=page,row=cur;
  openpage(POST_DESK);
  signDesk.mode=POST_LIST;signDesk.origin=from;signDesk.from=row;
  signDesk.zoom=from==MAP && chartZoom && s.far.layout;
  int id=initial<0 ? tracking-TRACK_PLACE-POST_ROUTE : initial;
  cur=(unsigned)id<POSTS && s.posts[id].base ? id : next_post(POSTS-1,1);
  freeze=1;
  cue(FXTurn,.47f,1.18f,0);
}
static void post_play(void) {
  openpage(PLAY);
  freeze=1;
}
static void post_map(int id) {
  openpage(MAP);
  cur=0;
  mineMap=vaultPage=marking=false;
  chartZoom=s.far.layout && signDesk.zoom;
  selectedPlace=s.posts[id].base ? POST_ROUTE+id : CAMP;
  freeze=1;
}
static void stock_title(int preset) {
  static const char *const names[POST_SIGNS]={"HOME","WOODLAND","DEEP MINE","FISHING SPOT",
    "BELL RUN","GARDEN","BEACON","HARBOR","TURTLE COVE","MUSIC ROOM","LODGE","NIGHT CAMP"};
  signDesk.preset=preset;
  signDesk.custom=false;
  TrailPost *m=&signDesk.letter.draft;
  m->sign=preset;
  memset(m->name,0,sizeof m->name);
  strcpy(m->name,names[preset]);
}
static void begin_sign(D base) {
  int id=post_index(base);
  bool existing=id>=0;
  if(!existing) id=vacant_post();
  if(id<0) {
    post_directory(-1);
    warn("FULL   Y AT A SIGN THEN SEL+R1 TO CLEAR");
    return;
  }
  openpage(POST_DESK);
  signDesk.mode=POST_EDIT;signDesk.existing=signDesk.custom=existing;
  signDesk.letter=(Letter){id,s.posts[id]};
  signDesk.preset=signDesk.letter.draft.sign;
  if(!existing) {
    signDesk.letter.draft.base=base;
    signDesk.letter.draft.color=id%POST_COLORS;
    stock_title(0);
  }
  freeze=1;
  cue(FXPack,.46f,.91f,0);
}
static void finish_post_name(const char *title) {
  if(!*title) { warn("NAME EMPTY   KEPT PREVIOUS NAME");return; }
  memcpy(signDesk.letter.draft.name,title,ISLE_NAME);
  signDesk.custom=true;
}
static bool post_changed(void) {
  const Letter *item=&signDesk.letter;
  return item->slot>=POSTS || s.posts[item->slot].revision!=item->draft.revision ||
         letter_target(self(),aim(self()))!=item->draft.base ||
         (!signDesk.existing && post_index(item->draft.base)>=0);
}
static void submit_letter(bool erase) {
  if(post_changed()) {
    warn("SIGN CHANGED   B BACK AND AIM AGAIN");
    return;
  }
  Letter out=signDesk.letter;
  if(erase) {
    TrailPost *m=&out.draft;
    m->color=m->sign=m->arrow=0;
    memset(m->name,0,sizeof m->name);
  }
  if(client) {
    memcpy(packet+16,&out,sizeof out);
    enqueue(peers,wrap(LETTER_PACKET,sizeof out));
  } else {
    if(!sign_post(self(),&out)) { warn("CHECK THE POST AND TRY AGAIN");return; }
    if(erase && tracking==TRACK_PLACE+POST_ROUTE+(int)out.slot) tracking=0;
  }
  post_play();
}
static void browse_posts(int b) {
  if(b==1) {
    if(signDesk.origin==MAP) post_map(cur);
    else if(signDesk.origin==PAUSED) {
      openpage(PAUSED);cur=min(signDesk.from,entries()-1);
    } else post_play();
    return;
  }
  if(b==3 || (!post_total() && !b)) {
    openpage(PLANS);
    cur=TRAIL_POST;previewTurns=0;freeze=1;
    return;
  }
  if(!s.posts[cur].base) cur=next_post(cur,1);
  if(!s.posts[cur].base) return;
  if(b==2) post_map(cur);
  else if(!b) {
    int id=TRACK_PLACE+POST_ROUTE+cur;
    tracking=tracking==id ? 0 : id;
    cue(FXChink,.42f,tracking ? 1.26f : .78f,0);
    post_play();
  } else if(b==8) {
    signDesk.zoom=!signDesk.zoom;
    cue(FXTurn,.41f,signDesk.zoom ? 1.3f : .85f,0);
  } else if(b>=9 && b<=14) {
    cur=next_post(cur,b==9 || b==11 || b==13 ? -1 : 1);
    cue(FXClick,.4f,1+.025f*cur,0);
  }
}
static void sign_button(int b) {
  notice[0]=0;
  if(b==6 || b==4 || s.loss || down(me)) { post_play();return; }
  if(signDesk.mode==POST_LIST) { browse_posts(b);return; }
  if(signDesk.mode==POST_ERASE) {
    if(b==1) signDesk.mode=POST_EDIT;
    else if(!b) submit_letter(true);
    return;
  }
  if(b==1) { post_play();return; }
  if(!b) { submit_letter(false);return; }
  if(b==8 && signDesk.existing) {
    signDesk.mode=POST_ERASE;
    cue(FXTurn,.46f,.8f,0);
    return;
  }
  TrailPost *m=&signDesk.letter.draft;
  if(b==2) {
    entry=(Inscription){.origin=POST_DESK,.row=cur};
    if(signDesk.custom) memcpy(entry.name,m->name,ISLE_NAME);
    openpage(NAME_ENTRY);
    freeze=1;
    return;
  }
  if(b==11 || b==12) cur=(cur+(b==11 ? 3 : 1))%4;
  else if(b==9 || b==10 || b==13 || b==14) {
    int d=b==9 || b==13 ? -1 : 1;
    if(!cur) stock_title((signDesk.preset+d+POST_SIGNS)%POST_SIGNS);
    else if(cur==1) m->sign=(m->sign+d+POST_SIGNS)%POST_SIGNS;
    else if(cur==2) m->color=(m->color+d+POST_COLORS)%POST_COLORS;
    else m->arrow=(m->arrow+d+POST_WAYS)%POST_WAYS;
  } else return;
  cue(FXClick,.39f,.97f+.04f*cur,0);
}
// A visible stitch travels down the two hems, then breaks up into
// flecks of dye. Only an accepted revision starts the effect. It is
// presentation state and never changes a save or relights on resume.
typedef struct { D base,revision,started; } Embroidery;
static Embroidery stitched[POSTS];
static void post_flourish(Lens l,float partial) {
  for(int i=0;i<POSTS;i++) {
    const Embroidery *e=stitched+i;
    if(!e->base || e->base!=s.posts[i].base || e->revision!=s.posts[i].revision ||
       s.tick-e->started>=26u) continue;
    V root=paw_center(e->base);
    D color=postHue[s.posts[i].color];
    float age=s.tick-e->started+partial;
    for(int side=0;side<4;side++) {
      V out={0};
      if(side&1) out.x=side<2 ? 1 : -1;
      else out.z=side<2 ? 1 : -1;
      if(dot(add(l.eye,mul(root,-1)),out)<.5f) continue;
      V across=v(-out.z,0,out.x);
      V face=add(root,mul(out,.511f));
      for(int edge=-1;edge<=1;edge+=2) {
        for(int k=0;k<6;k++) {
          float t=(age-k*.84f)/13.f;
          if(t<0 || t>=1) continue;
          V q=add(face,mul(across,edge*.378f));
          q.y+=1.87f-1.62f*t;
          speck(l,q,k ? .025f : .038f,k ? color : WHITE,245-k*37);
        }
        for(int k=0;k<6;k++) {
          float t=(age-8.f-k)/13.f;
          if(t<=0 || t>=1) continue;
          V q=add(face,mul(across,edge*(.373f+.32f*t)));
          q=add(q,mul(out,.28f*t));
          q.y+=.31f+.14f*k+t*(1.3f-1.62f*t);
          if(get(q)==AIR) speck(l,q,.028f,k%3 ? color : GOLD,(int)((1-t)*235));
        }
      }
    }
  }
}
// Reward successful writes only after the host has accepted them.
// Do not replay on opening an island or while reconnecting.
static void post_feedback(void) {
  static D seed,tick,revision[POSTS];
  static U edition[POSTS];
  static bool ready;
  if(training || sky.active || page==TITLE || page==WAITING || page==LOST_LINK ||
     (!savefile[0] && !joined)) { ready=false;return; }
  bool same=ready && seed==s.seed && s.tick-tick<180;
  if(!same) memset(stitched,0,sizeof stitched);
  for(int j=0;j<POSTS;j++) {
    const TrailPost *m=s.posts+j;
    if(same && tracking==TRACK_PLACE+POST_ROUTE+j &&
       (!m->base || m->edition!=edition[j])) tracking=0;
    if(same && m->revision!=revision[j] && m->base && dist(paw_center(m->base),self()->pos)<8) {
      stitched[j]=(Embroidery){m->base,m->revision,s.tick};
      cue(FXLatch,.44f,.87f,0);
      chime(CHIME_ENTRY,.43f,1.12f+.03f*m->sign,109);
      chime(CHIME_TURN,.31f,1.41f,232);
    } else if(same && m->revision!=revision[j] && !m->base && revision[j])
      if(page==PLAY && !strcmp(self()->note,"SIGN CLEARED   POST CAN BE MINED")) cue(FXBack,.42f,.83f,0);
    revision[j]=m->revision;edition[j]=m->edition;
  }
  ready=true;seed=s.seed;tick=s.tick;
}
