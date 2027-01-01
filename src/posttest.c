// Test a handmade waymark, its shared marker and its physical anchor.
#define LW_BEFORE_UNDERWAY true
#define main lumenwild_entry
#include "main.c"
#undef main
static D signBase;
static void post_shot(const char *name) {
  paint();grab(basepath,name);
  assert(!done);
}
static D build_post(int x,int z) {
  Player *p=self();
  int boards=p->inv[BOARD],lamps=p->inv[LAMP];
  Hit h=look_at(v(x+.5f,17.99f,z+.5f));
  Plan plan=plan_site(p,h,TRAIL_POST,0);
  if(plan.error) printf("Bad target %d %s at %.2f %.2f %.2f\n",h.k,plan.error,p->pos.x,p->pos.y,p->pos.z);
  assert(!plan.error && plan.n==3);
  act_tick((Cmd){.slot=-1,.bits=USE|(TRAIL_POST<<SHAPE_SHIFT)});
  D base=paw_tile(x,18,z);
  assert(post_stack((BlockRead){.blocks=world},base,W));
  if(s.mode!=2) assert(p->inv[BOARD]==boards-2 && p->inv[LAMP]==lamps-1);
  h=look_at(v(x+.5f,19.2f,z+.5f));
  assert(letter_target(p,h)==base);
  return base;
}
static void sign_haven(void) {
  assert(!open_snapshot(basepath,1,1,1701,0,0,true));
  openpage(PLAY);await_ground();
  assert(savegame() && !have_posts(&s));
  button(6);trigger_edge(0);
  assert(page==POST_DESK && signDesk.mode==POST_LIST && !post_total());
  post_shot("0-empty");
  button(0);assert(page==PLANS && cur==TRAIL_POST);
  button(0);assert(page==PLAY && pattern==TRAIL_POST);
  signBase=build_post(64,69);
  pattern=SINGLE;
  self()->ttl=0;
  post_shot("1-place");
  button(3);assert(page==POST_DESK && signDesk.mode==POST_EDIT && !post_changed());
  post_shot("2-home");
  button(13);button(13);button(12);button(14);
  button(12);button(14);button(14);button(14);button(14);button(12);button(14);
  post_shot("3-mark");
  button(2);assert(page==NAME_ENTRY && entry.origin==POST_DESK);
  const char *name="SUNSET LODGE";
  for(const char *a=name;*a;a++) write_glyph(*a);
  post_shot("4-name");
  button(6);assert(page==POST_DESK && cur==3 && !post_total());
  post_shot("5-sign");
  button(0);
  assert(page==PLAY && post_total()==1 && s.posts[0].revision==1 && s.posts[0].edition==1);
  assert(!strcmp(name,s.posts[0].name) && valid(&s));
  post_shot("6-saved");
  self()->ttl=0;
  post_shot("7-here");
  button(6);freeze=0;post_shot("8-pause");trigger_edge(0);
  assert(page==POST_DESK && signDesk.mode==POST_LIST);
  post_shot("9-list");
  assert(!signDesk.zoom);
  button(8);assert(signDesk.zoom && page==POST_DESK);
  post_shot("9-zoom");
  button(2);
  assert(!chartZoom);
  assert(page==MAP && selectedPlace==POST_ROUTE && !mineMap);
  post_shot("a-atlas");
  button(3);assert(page==POST_DESK && signDesk.mode==POST_LIST);
  button(0);assert(page==PLAY && tracking==TRACK_PLACE+POST_ROUTE);
  post_shot("b-track");
  button(3);assert(page==POST_DESK);button(8);
  assert(signDesk.mode==POST_ERASE);
  post_shot("c-erase");
  button(1);button(1);assert(page==PLAY && s.posts[0].base==signBase);
  assert(savegame() && committedHeader.magic==POST_MAGIC && remember_route());
  closeworld();
  assert(openworld(basepath,1,1,1701)==1 && !badmain);
  restore_route(false);openpage(PLAY);
  assert(tracking==TRACK_PLACE+POST_ROUTE && post_index(signBase)==0);
  assert(post_guard(idx(64,19,69)));
  for(int i=0;i<4;i++) {
    self()->pos=v(64.5f-2.6f*sinf(i*PI/2),18,69.5f+2.6f*cosf(i*PI/2));
    self()->yaw=i*PI/2;self()->pitch=-.06f;
    assert(letter_target(self(),aim(self()))==signBase);
    char view[22];snprintf(view,sizeof view,"side%d",i);
    post_shot(view);
  }
  closeworld();
  puts("PASS fresh Haven, L2 post plan, two planks and a lamp, lettering, Atlas, tracking, cancel clear, reload and four faces");
}

static Letter home_letter(const char *title) {
  Letter change={0,s.posts[0]};
  change.draft.base=signBase;
  memset(change.draft.name,0,ISLE_NAME);
  strcpy(change.draft.name,title);
  return change;
}
static void copy_post(void) {
  front();slot=1;
  assert(openworld(basepath,slot,1,0)==1 && !badmain);
  assert(valid(&s) && post_total()==1);
  Head src=committedHeader;
  TrailPost tag=s.posts[0];
  closeworld();
  assert(!copy_slot_as(basepath,1,2,PRIMARY,src.sum,6));
  assert(openworld(basepath,2,1,0)==1 && W==256 && !movedOnLoad);
  assert(!memcmp(&tag,s.posts,sizeof tag) && valid_post_sites(&s,(BlockRead){.blocks=world}));
  assert(letter_target(self(),aim(self()))==signBase);
  Letter edit=home_letter("PORT HOME");
  assert(sign_post(self(),&edit));
  assert(begin_autosave() && finish_write(true)==1);
  closeworld();
  assert(openworld(basepath,2,1,0)==1 && !strcmp(s.posts->name,"PORT HOME"));
  assert(valid(&s) && W==256 && post_index(signBase)==0);
  closeworld();
  assert(openworld(basepath,1,1,0)==1 && W==128 && !memcmp(&tag,s.posts,sizeof tag) && src.sum==committedHeader.sum);
  closeworld();
  puts("PASS signed 128 island expands to 256, original unchanged after renaming and worker save");
}
static void sign_changes(void) {
  front();slot=1;
  assert(openworld(basepath,1,1,0)==1 && !badmain);
  openpage(PLAY);
  Player *p=self();
  int k=post_bottom(signBase,W);
  assert(!down(0) && letter_target(p,aim(p))==signBase);
  TrailPost original=s.posts[0];
  for(int i=0;i<3;i++) {
    int q=k+i*W*W;
    assert(post_base(q)==signBase && post_guard(q) && strstr(dig_limit(p,q),"CLEAR"));
    assert(!change(q,AIR));
    Stamp r={.n=1,.cells={q},.after={world[q]}};
    assert(strstr(check_history(p,&r,false),"CLEAR"));
  }
  for(int n=0;n<41;n++) act_tick((Cmd){.bits=DIG,.slot=-1});
  assert(post_index(signBase)==0 && post_guard(k) && !memcmp(&original,s.posts,sizeof original));
  Letter edit=home_letter("MOORINGS");
  Player save=*p;
  p->hp=0;assert(!sign_post(p,&edit));*p=save;
  p->yaw+=PI;assert(!sign_post(p,&edit));*p=save;
  s.p[1].pos=v(64.5f,18,67.6f);s.p[1].active=1;
  assert(!sign_post(p,&edit));s.p[1].active=0;
  assert(change(idx(64,19,68),GLASS));
  assert(!sign_post(p,&edit));
  assert(change(idx(64,19,68),AIR));
  assert(!memcmp(&original,s.posts,sizeof original));
  button(3);assert(page==POST_DESK);
  assert(sign_post(p,&edit) && post_changed());
  button(0);assert(page==POST_DESK && !strcmp(s.posts->name,"MOORINGS") && notice[0]);
  button(1);assert(page==PLAY);
  assert(!sign_post(p,&edit));
  edit=home_letter("MOORINGS");
  assert(sign_post(p,&edit) && s.posts->revision==2);
  edit.slot=1;edit.draft.revision=edit.draft.edition=0;
  assert(!sign_post(p,&edit)); // One sign per stack, even with another slot free.
  restore_route(false);assert(tracking==TRACK_PLACE+POST_ROUTE);
  button(3);button(8);button(0);
  assert(page==PLAY && !tracking && !post_total() && valid_posts(&s));
  assert(have_posts(&s) && s.posts->revision==3 && s.posts->edition==1);
  edit=home_letter("SAME SPOT");assert(sign_post(p,&edit));
  assert(s.posts->revision==4 && s.posts->edition==2);
  restore_route(false);assert(!tracking);
  button(3);button(8);button(0);
  assert(!post_guard(k) && change(k,AIR));
  assert(!sign_post(p,&edit));
  assert(savegame() && committedHeader.magic==POST_MAGIC);
  closeworld();
  assert(openworld(basepath,1,1,0)==1 && !post_total() && s.posts->revision==5);
  closeworld();
  puts("PASS mining and undo guards, glass and crew cover, stale draft, clear, reused marker, mining after clear and reopen");
}
static void letter_limits(void) {
  front();slot=2;
  assert(openworld(basepath,slot,1,0)==1);
  int k=post_bottom(signBase,W);
  assert(!strcmp(s.posts->name,"PORT HOME"));
  TrailPost first=s.posts[0];
  int bytes=snapshot(0);State out;
  assert(decode(packet+16,bytes-16,&out,MAGIC));
  for(int test=0;test<14;test++) {
    State bad=s; TrailPost *m=bad.posts;
    switch(test) {
      case 0: m->base=0;break;
      case 1: m->base|=1U<<31;break;
      case 2: m->sign=POST_SIGNS;break;
      case 3: m->color=POST_COLORS;break;
      case 4: m->arrow=POST_WAYS;break;
      case 5: memset(m->name,0,sizeof m->name);break;
      case 6: memset(m->name,'A',sizeof m->name);break;
      case 7: m->name[0]='\\';break;
      case 8: m->name[1]=0;break;
      case 9: m->edition=0;break;
      case 10: m->revision=0;break;
      case 11: bad.posts[1]=*m;break;
      case 12: bad.posts[1].color=1;break;
      case 13: m->base=paw_tile(0,H-2,0);break;
    }
    assert(!valid(&bad));
    memcpy(packet+16,&bad,sizeof bad);
    assert(!decode(packet+16,bytes-16,&out,MAGIC));
  }
  Peer peer={.id=1};
  Letter edit=home_letter("NEW TITLE");
  assert(valid_letter(&edit));
  assert(!handle(&peer,LETTER_PACKET,(U*)&edit,sizeof edit-1));
  edit.slot=POSTS;
  assert(!handle(&peer,LETTER_PACKET,(U*)&edit,sizeof edit));
  edit.slot=0;edit.draft.name[0]='?';
  assert(!handle(&peer,LETTER_PACKET,(U*)&edit,sizeof edit));
  assert(!memcmp(&first,s.posts,sizeof first));
  s.p[1].active=1;nc=0;
  State before=s;
  client=joined=me=1;
  for(int test=0;test<8;test++) {
    if(test==0) s.posts[0].revision--;
    if(test==1) s.posts[0].arrow=4;
    if(test==2) s.posts[0].revision++,s.posts[0].base++;
    if(test>=3 && test<=5) { nc=1;changes[0]=k+(test-3)*W*W; }
    if(test==6) s.posts[0].sign=POST_SIGNS;
    if(test==7) s.posts[0].revision++,s.posts[0].arrow=4;
    int n=encode_tick();
    if(nc) packet[21]=GLASS;
    s=before;nc=0;
    assert(handle(&peer,3,packet+16,n-16)==(test==7));
    if(test<7) assert(!memcmp(&s,&before,sizeof s));
    assert(post_guard(k));
  }
  assert(s.posts[0].arrow==4);
  client=joined=me=0;
  closeworld();
  puts("PASS 14 bad snapshots, incomplete or invalid lettering, stale and conflicting ticks, all three pending support edits");
}
static void old_checkpoint(void) {
  for(int large=0;large<=1;large++) {
    front();slot=3+large;
    assert(!open_snapshot(basepath,slot,1,1701,0,0,true));
    if(large) assert(expand_world_kind(2,0,true,false));
    openpage(PLAY);await_ground();
    signBase=build_post(64,69);
    assert(settle_cove(0));
    assert(valid(&s) && savegame() && committedHeader.magic==REEF_MAGIC);
    Head prior=committedHeader;Letter edit=home_letter("NORI");
    char archive[710];snprintf(archive,sizeof archive,"%s.pre51-%08x",savefile,prior.sum);
    assert(sign_post(self(),&edit));
    FILE *f=fopen(archive,"wx");assert(f);
    assert(fputs("separate",f)>=0 && !fclose(f));
    assert(begin_autosave() && finish_write(true)<0 && diskFault);
    State onDisk;
    assert(loadfile(savefile,&onDisk)==1 && !have_posts(&onDisk) && onDisk.reef.visited);
    f=fopen(archive,"r");assert(f);
    char word[10]={0};assert(fread(word,1,9,f)==8 && !strcmp(word,"separate") && !fclose(f));
    assert(!unlink(archive));
    assert(begin_autosave() && finish_write(true)==1 && !diskFault && committedHeader.magic==POST_MAGIC);
    assert(loadfile(archive,&onDisk)==1 && !memcmp(&prior,packet,sizeof prior) && !have_posts(&onDisk));
    closeworld();
    assert(openworld(basepath,slot,1,0)==1 && W==(large ? 256 : 128) && s.reef.visited && post_total()==1);
    for(int i=0;i<3;i++) { step();assert(savegame()); }
    assert(loadfile(archive,&onDisk)==1 && !memcmp(&prior,packet,sizeof prior) && !have_posts(&onDisk));
    closeworld();
  }
  puts("PASS both sizes, first sign archives v24, safe retry after archive conflict, family preserved through three rotations");
}
static D row_post(int i) { return paw_tile(58+i,30,73); }
static void face_row(int i) {
  Player *p=self();
  p->pos=v(58.5f+i,30,70.5f);
  p->ground=1;p->vy=0;p->ttl=0;
  p->yaw=PI;p->pitch=0;
  assert(!blocked(p->pos) && letter_target(p,aim(p))==row_post(i));
}
static void full_directory(void) {
  for(int wide=0;wide<=1;wide++) {
    front();slot=5+wide;
    assert(!open_snapshot(basepath,slot,2,1701,0,0,true));
    if(wide) assert(expand_world(1,0));
    openpage(PLAY);tracking=0;pattern=SINGLE;
    // Twelve adjacent posts and a spare. Use normal edits so that a
    // missing detail on either side of the checkpoint is caught.
    for(int i=0;i<=POSTS;i++) {
      nc=0;
      for(int z=70;z<=73;z++) assert(change(idx(58+i,29,z),BOARD));
      for(int j=0;j<3;j++) assert(change(idx(58+i,30+j,73),j==2 ? LAMP : BOARD));
    }
    nc=0;
    for(int i=0;i<POSTS;i++) {
      face_row(i);button(3);
      assert(page==POST_DESK && signDesk.mode==POST_EDIT && !signDesk.existing);
      for(int step=0;step<i;step++) button(14);
      assert(signDesk.letter.slot==(D)i && signDesk.letter.draft.sign==i);
      button(12);button(12);button(12);
      for(int step=0;step<i%POST_WAYS;step++) button(14);
      button(0);
      assert(page==PLAY && post_total()==i+1 && s.posts[i].color==i%POST_COLORS &&
             s.posts[i].arrow==i%POST_WAYS && post_index(row_post(i))==i);
    }
    assert(valid(&s) && vacant_post()==-1 && savegame());
    face_row(POSTS);button(3);
    assert(page==POST_DESK && signDesk.mode==POST_LIST && strstr(notice,"FULL"));
    post_shot(wide ? "wall-wide" : "wall");
    button(8);assert(signDesk.zoom);
    for(int i=0;i<POSTS;i++) {
      assert(cur==i);
      paint();
      // A centered selection stays at column and row 16.
      int offset=4*16;
      assert(pixels[38+4*16+1][17+offset+1]==postHue[i%POST_COLORS]);
      if(i==6) post_shot(wide ? "zoom-wide" : "zoom");
      button(12);
    }
    assert(!cur);button(9);assert(cur==POSTS-1);button(10);assert(!cur);
    button(0);
    assert(page==PLAY && tracking==TRACK_PLACE+POST_ROUTE && remember_route());
    face_row(0);button(6);freeze=0;trigger_edge(0);assert(page==POST_DESK && !cur);
    Letter clear={0,s.posts[0]};memset(clear.draft.name,0,ISLE_NAME);
    State old=s;
    assert(sign_post(self(),&clear) && page==POST_DESK);
    post_shot(wide ? "clear-wide" : "clear");
    button(2);assert(page==MAP && selectedPlace==POST_ROUTE+1);
    openpage(PLAY);face_row(POSTS);button(3);button(0);
    assert(page==PLAY && post_total()==POSTS && s.posts->edition==2 && s.posts->base==row_post(POSTS));
    State newer=s;
    s=old;assert(posts_continue(&newer));
    newer.posts->edition=1;assert(!posts_continue(&newer));
    newer.posts->edition=2;newer.posts->revision--;assert(!posts_continue(&newer));
    newer.posts->revision++;s=newer;
    tracking=0;assert(savegame());closeworld();
    assert(openworld(basepath,slot,2,0)==1 && !movedOnLoad && !memcmp(s.posts,newer.posts,sizeof s.posts));
    restore_route(false);
    assert(!tracking && valid(&s) && post_total()==POSTS);
    openpage(PLAY);post_directory(0);
    for(int i=0;i<POSTS;i++) {
      face_row(i==0 ? POSTS : i);
      clear=(Letter){i,s.posts[i]};
      clear.draft.sign=clear.draft.color=clear.draft.arrow=0;
      memset(clear.draft.name,0,ISLE_NAME);
      assert(sign_post(self(),&clear));
      paint();
    }
    assert(!post_total());
    button(0);assert(page==PLANS && cur==TRAIL_POST);
    closeworld();
  }
  puts("PASS 12 adjacent signs, spare post, every crest, dye and direction, zoom, live list deletion, slot reuse and stale route on both island sizes");
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<512 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures();front();slot=1;sign_haven();copy_post();sign_changes();letter_limits();old_checkpoint();full_directory();
}
