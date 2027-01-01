#define LW_BEFORE_UNDERWAY true
#define main lumenwild_entry
#include "main.c"
#undef main
static void sites(void) {
  int n=0,shortest=500,longest=0;
  for(int w=0;w<12;w++) {
    generate_world(1701+52811*w,w%3,true);
    assert(!cove_map(1)->mother);
    Cove old=*cove_map(0);
    int layout=1+w%GEOLOGIES;
    assert(expand_world(layout,0));
    assert(old.mother==cove_map(0)->mother && !memcmp(old.young,cove_map(0)->young,sizeof old.young));
    for(int c=0;c<COVES;c++) {
      const Cove *m=cove_map(c);
      assert(m->mother && m->distance[m->mother]==1 && !home_count(&s,c));
      for(int k=1;k<=POOL_CELLS;k++) {
        assert(pool_at(c,pool_pos(c,k))==k);
        if(m->distance[k]) assert(get(pool_pos(c,k))==SEA);
        for(int f=0;f<6;f++) {
          int b=pool_step(k,f);
          if(b) assert(pool_step(b,f^1)==k);
        }
      }
      for(int j=0;j<=YOUNG;j++) {
        V p;
        bool ok=turtle_at(c,j,1,&p);
        if(!ok) fprintf(stderr,"Missing %s at layout %d seed %u cove %d\n",kin(c,j),layout,s.seed,c);
        assert(ok && in_cove(c,p,0) && get(p)==SEA && !terrain_overlap(p,j ? terrapin : motherBody));
        if(!j) continue;
        int k=m->young[j-1],depth=m->distance[k]-1;
        shortest=min(depth,shortest);longest=max(depth,longest);
        assert(depth>=5 && k==pool_at(c,p) && pool_y(c,k)<pool_top(c));
        for(int y=fl(p.y);y<=pool_top(c);y++) assert(at(fl(p.x),y,fl(p.z))==SEA);
        for(int i=1;i<j;i++) assert(m->young[i-1]!=k);
        n++;
      }
    }
  }
  printf("PASS %d hatchlings across %d island layouts with reversible water paths %d..%d blocks and room for air\n",n,GEOLOGIES,shortest,longest);
}
static void see_shell(Player *p,V q) {
  V d=add(q,mul(eyes(p),-1));
  p->yaw=atan2f(d.x,-d.z);
  p->pitch=limit(atan2f(d.y,hypotf(d.x,d.z)),-1.54f,1.54f);
}
static void approach_shell(int id,int c,int j) {
  Player *p=s.p+id;
  V q;
  assert(turtle_at(c,j,1,&q));
  for(int y=pool_top(c);y>=fl(q.y)-1;y--) for(int r=2;r>=0;r--) {
    for(int side=0;side<4;side++) {
      V spot=v(q.x+(int[]){r,-r,0,0}[side],y+.1f,q.z+(int[]){0,0,r,-r}[side]);
      if(get(spot)!=SEA || blocked(spot) || actor_collision(spot,person,p,NULL)) continue;
      p->pos=spot;p->vy=0;p->fly=0;p->ground=0;
      see_shell(p,q);
      if(turtle_focus(p)==j) return;
    }
  }
  fprintf(stderr,"No call position for cove %d child %d\n",c,j);abort();
}
static void family_checks(int id,V previous) {
  Escort *e=s.reef.lead+id;
  assert(valid(&s) && valid_coves(&s,(BlockRead){.blocks=world}));
  if(e->child) {
    V q=swimming_at(e,1);
    if(dist(previous,q)>.151f) fprintf(stderr,"Skipped %.2f blocks\n",dist(previous,q));
    assert(dist(previous,q)<.151f);
    assert(get(q)==SEA && !terrain_overlap(q,terrapin));
    assert(!overlaps(q,terrapin,self()->pos,person));
    int c=family_of(e->child);
    for(int i=0;i<=YOUNG;i++) {
      V other;
      if(i==child_no(e->child) || !turtle_at(c,i,1,&other)) continue;
      assert(!overlaps(q,terrapin,other,shell_body(i)));
    }
  }
}
static int family_trip(int c,int j) {
  int key=escort_id(c,j);
  Player *p=self();
  approach_shell(0,c,j);
  in[0]=(Cmd){.slot=-1,.op=TURTLE_CALL,.item=key};
  V q;
  assert(turtle_at(c,j,1,&q));
  step();family_checks(0,q);
  Escort *e=s.reef.lead;
  assert(e->child==key);
  V home=pool_pos(c,s.reef.den[c]);
  for(int n=1;n<=360;n++) {
    if(!e->child) { assert(reunited(c,j));return n; }
    q=swimming_at(e,1);
    see_shell(p,home);
    float horiz=hypotf(home.x-p->pos.x,home.z-p->pos.z);
    in[0]=(Cmd){.slot=-1,.bits=p->pos.y<pool_top(c)+.22f ? JUMP : 0,.dz=horiz>2.25f ? .79f : 0};
    step();family_checks(0,q);
  }
  fprintf(stderr,"Timeout %d/%d child %.2f %.2f %.2f nest %.1f %.1f %.1f player %.2f %.2f %.2f wait %d\n",c,j,q.x,q.y,q.z,home.x,home.y,home.z,p->pos.x,p->pos.y,p->pos.z,e->wait);
  abort();
}
static void family_journeys(void) {
  int total=0,peak=0;
  for(int l=0;l<=GEOLOGIES;l++) {
    generate_world(1701+5813*l,1,true);
    if(l) assert(expand_world(l,0));
    for(int c=0;c<(l ? COVES : 1);c++) {
      int old=self()->score;
      for(int j=1;j<=YOUNG;j++) {
        int t=family_trip(c,j);peak=max(t,peak);total++;
        command(self(),TURTLE_CALL,escort_id(c,j));
        assert(home_count(&s,c)==j && !s.reef.lead[0].child);
      }
      assert(self()->score==old+300 && swimmer_count(&s)==c+1 && wave_ready(0));
    }
  }
  printf("PASS %d family rescues with continuous motion and collision checks on every tick, longest %d ticks\n",total,peak);
}
static void rescue_start(int c,int j,int id) {
  approach_shell(id,c,j);
  int key=escort_id(c,j);
  command(s.p+id,TURTLE_CALL,key);
  assert(s.reef.lead[id].child==key);
}
static void rescue_midway(void) {
  front();slot=1;
  assert(!open_snapshot(basepath,slot,1,1701,0,0,true));
  openpage(PLAY);
  assert(savegame() && committedHeader.magic!=REEF_MAGIC);
  for(int j=0;j<N;j++) in[j]=(Cmd){.slot=-1};
  rescue_start(0,3,0);
  Escort *e=s.reef.lead;
  for(int n=0;n<5 && e->phase<3;n++) step();
  assert(e->phase==3 && e->from!=e->to);
  V saved=swimming_at(e,1);
  Families reef=s.reef;
  assert(savegame() && committedHeader.magic==REEF_MAGIC);
  Head old=committedHeader;
  closeworld();
  assert(!copy_slot_as(basepath,1,2,PRIMARY,old.sum,6));
  front();
  assert(openworld(basepath,2,1,0)==1 && W==256 && !movedOnLoad);
  assert(!memcmp(&reef,&s.reef,sizeof reef) && dist(swimming_at(e,1),saved)<.0001f);
  openpage(PLAY);
  step();family_checks(0,saved);
  s.p[1].active=1;
  rescue_start(3,2,1);
  step();
  assert(s.reef.lead[1].child==11 && s.reef.lead[0].child==3);
  State t=s;
  switch_owner(&t,1);
  assert(t.reef.lead[0].child==11 && t.reef.lead[1].child==3 && valid(&t));
  switch_owner(&t,1);
  assert(!memcmp(&t.reef,&s.reef,sizeof reef));
  assert(savegame() && s.hollow.built && committedHeader.magic==MOON_MAGIC);
  reef=s.reef;
  closeworld();
  assert(openworld(basepath,2,1,0)==1 && !s.p[1].active && !movedOnLoad);
  assert(!memcmp(&s.reef,&reef,sizeof reef));
  command(self(),TURTLE_CALL,SHELL_WAIT+3);
  for(int i=0;i<SHELL_STEPS && e->child;i++) {
    assert(e->phase && e->wait==WAIT_AT_CELL && valid(&s));step();
  }
  assert(!e->child && s.reef.site[0][2]);
  rescue_start(3,2,0);
  assert(e->child==11 && !s.reef.lead[1].child && valid(&s));
  closeworld();
  assert(openworld(basepath,1,1,0)==1 && W==128 && !movedOnLoad && old.sum==committedHeader.sum);
  assert(dist(saved,swimming_at(e,1))<.0001f);
  closeworld();
  puts("PASS mid-stroke v24 save, 128 to 256 copy, untouched original, guest becomes owner, takeover after disconnect");
}
static void rescue_formats(void) {
  generate_world(25281,1,true);
  rescue_start(0,2,0);
  lead_swim(0);
  assert(valid(&s) && valid_coves(&s,(BlockRead){.blocks=world}));
  assert(s.reef.lead->phase);
  int n=snapshot(0);
  State other;
  assert(decode(packet+16,n-16,&other,MAGIC) && !memcmp(&s.reef,&other.reef,sizeof s.reef));
  for(int i=0;i<25;i++) {
    State bad=s;
    Families *r=&bad.reef;
    Escort *e=r->lead;
    switch(i) {
      case 0:e->child=0;break;
      case 1:e->child=13;break;
      case 2:e->from=0;break;
      case 3:e->to=POOL_CELLS+1;break;
      case 4:e->facing=7;break;
      case 5:e->phase=0;break;
      case 6:e->phase=SHELL_STEPS+1;break;
      case 7:e->to=e->from;break;
      case 8:e->wait=WAIT_AT_CELL+1;break;
      case 9:r->lead[1]=*e;break;
      case 10:r->home=2;break;
      case 11:r->home=1<<14;break;
      case 12:r->den[0]=1;break;
      case 13:r->den[0]=POOL_LAYER+1;break;
      case 14:r->site[0][1]=e->from;break;
      case 15:r->site[0][0]=e->to;break;
      case 16:r->site[0][0]=r->den[0];break;
      case 17:r->rest[0]=5;break;
      case 18:r->glide[1]=1;break;
      case 19:r->visited|=4;break;
      case 20:r->visited=0;break;
      case 21:r->reserved=1;break;
      case 22:bad.outfit[0]=SHELLBACK;break;
      case 23:e->from=POOL_U;e->to=POOL_U+1;break;
      case 24:e->from=POOL_LAYER;e->to=POOL_LAYER+POOL_U;break;
    }
    assert(!valid(&bad));
    memcpy(packet+16,&bad,sizeof bad);
    assert(!decode(packet+16,n-16,&other,MAGIC));
  }
  for(int i=0;i<4;i++) {
    int k=(int[]){s.reef.den[0],s.reef.site[0][0],s.reef.lead->from,s.reef.lead->to}[i];
    V q=pool_pos(0,k);
    D cell=idx(fl(q.x),fl(q.y),fl(q.z));
    U data[5]={0,0,0,0,ROCK};
    assert(site_occupant(fl(q.x),fl(q.y),fl(q.z),fl(q.x),fl(q.y),fl(q.z)));
    assert(!valid_coves(&s,(BlockRead){world,&cell,data,1}));
    world[cell]=GLASS;n=snapshot(0);
    assert(!decode(packet+16,n-16,&other,MAGIC));world[cell]=SEA;
  }
  puts("PASS malformed coves, duplicate ownership, blocked nests and both occupied cells rejected before commit");
}
static void reef_obstacles(void) {
  generate_world(531,1,true);
  assert(settle_cove(0));
  memset(&s.reef.site,0,sizeof s.reef.site);
  for(int x=59;x<=71;x++) for(int y=10;y<=17;y++) for(int z=82;z<=92;z++) {
    bool wall=x==59 || x==71 || z==82 || z==92 || y==10 || x==63;
    put(x,y,z,wall ? BRICK : SEA);
  }
  int k=pool_key(0,61,15,88),slot=pool_key(0,63,12,90);
  s.reef.site[0][0]=k;s.reef.site[0][1]=pool_key(0,69,14,87);s.reef.site[0][2]=pool_key(0,69,14,90);
  V q=pool_pos(0,k),gap=pool_pos(0,slot);
  Player *p=self();
  p->pos=v(65.5f,15,88.5f);
  see_shell(p,q);
  assert(turtle_focus(p)<0);
  command(p,TURTLE_CALL,1);
  assert(!s.reef.lead[0].child);
  put(63,15,88,GLASS);put(63,16,88,GLASS);
  assert(turtle_focus(p)<0);
  p->pos=v(60.5f,15,88.5f);
  see_shell(p,q);command(p,TURTLE_CALL,1);
  Escort *e=s.reef.lead;
  assert(e->child==1 && valid(&s));
  p->pos=v(65.5f,15,88.5f);
  for(int n=0;n<30;n++) {
    s.tick++;lead_swim(0);family_checks(0,q);
    assert(e->from==e->to && e->from==k && e->wait==PATH_CLOSED);
  }
  bool passed=false;
  assert(!occupied_by(63,12,90));
  nc=0;
  p->pos=v(65.5f,12.1f,90.5f);
  see_shell(p,gap);
  Hit h=aim(p);
  assert(h.k==idx(63,12,90) && world[h.k]==BRICK);
  for(int i=0;i<40 && world[h.k]!=SEA;i++) mine(p,h);
  assert(world[h.k]==SEA && nc==1 && changes[0]==h.k);
  p->pos=v(65.5f,15,88.5f);
  for(int n=0;n<250 && e->child;n++) {
    q=swimming_at(e,1);
    s.tick++;lead_swim(0);family_checks(0,q);
    if(e->child && e->to==slot) {
      assert(occupied_by(63,12,90));
      passed|=dist(swimming_at(e,1),gap)<.01f;
    }
  }
  assert(passed && reunited(0,1) && !e->child);
  p->pos=v(66.5f,16.5f,84.5f);
  assert(player_contact(p,pool_pos(0,s.reef.den[0])));
  assert(actor_collision(pool_pos(0,s.reef.den[0]),person,p,NULL));
  puts("PASS no calls through stone or glass, no jumps through a wall, reopen one deep cell and swim under the arch");
}
static void dash(void) {
  front();generate_world(1701,0,true);openpage(PLAY);
  assert(settle_cove(0));
  Player *p=self();
  for(int x=50;x<=62;x++) for(int z=88;z<=90;z++) for(int y=13;y<21;y++)
    put(x,y,z,x==62 || y==13 || y==17 ? ROCK : y>17 ? AIR : SEA);
  p->pos=v(54.5f,14.1f,89.5f);p->yaw=PI/2;p->ground=0;
  assert(!wave_ready(0));
  s.reef.home=7;memset(s.reef.site[0],0,sizeof s.reef.site[0]);
  assert(wave_ready(0) && valid(&s));
  next=(Cmd){.slot=-1};button(7);
  assert(next.bits&WINDSTEP);
  for(int i=0;i<2;i++) {
    if(i) {
      s.p[1].active=1;s.p[1].pos=v(59.5f,14.1f,89.5f);
      p->pos.x=56;
    }
    for(int j=0;j<BURST_WAIT;j++) {
      float x=p->pos.x;
      in[0]=(Cmd){.slot=-1,.bits=WINDSTEP|SPRINT,.dz=1};
      step();
      assert(s.reef.rest[0]==BURST_WAIT-j-1 && s.reef.glide[0]==max(0,BURST_TICKS-j-1));
      assert(!blocked(p->pos) && p->pos.x-x<=.541f && valid(&s));
      if(!j) assert(p->pos.x-x>.4f);
      if(i) assert(!overlaps(p->pos,person,s.p[1].pos,person));
    }
    assert(p->pos.x<=(i ? 58.941f : 61.721f) && p->pos.x>=(i ? 58.93f : 61.71f));
  }
  p->pos=add(pool_pos(0,s.reef.den[0]),v(-2.3f,-1.57f,0));
  assert(shelter_air(p));s.anglers[0].airUsed=200;
  survival(p);assert(!s.anglers[0].airUsed);
  put(66,17,85,GLASS);
  assert(!shelter_air(p));
  puts("PASS SEL+L1 water dash, repeated taps respect recharge, collision against walls and guest, open-water air refill");
}
static void rescue_sounds(void) {
  front();generate_world(1701,1,true);openpage(PLAY);
  sound=8;music=0;
  assert(!SDL_Init(SDL_INIT_AUDIO));
  SDL_AudioSpec spec={.freq=22050,.format=AUDIO_S16SYS,.channels=1,.samples=512,.callback=mix_audio};
  audio=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);assert(audio);
  tune_samples();memset(voices,0,sizeof voices);
  unsigned first=voiceIndex;
  ReefEvents event={0};
  reef_feedback(&event);
  assert(voiceIndex==first);
  int loudest=0;
  for(int j=1;j<=YOUNG;j++) {
    tracking=to_shell(0,j);
    rescue_start(0,j,0);
    s.tick++;reef_feedback(&event);reef_feedback(&event);
    assert(voiceIndex==first+2);
    int16_t pcm[22050];
    mix_audio(NULL,(Uint8*)pcm,sizeof pcm);
    int n=0;
    for(int i=0;i<LEN(pcm);i++) {n+=!!pcm[i];loudest=max(loudest,abs(pcm[i]));}
    assert(n>900);
    self()->pos=add(pool_pos(0,s.reef.den[0]),v(-2.3f,-1.57f,0));
    reward_family(0);s.tick++;
    reef_feedback(&event);reef_feedback(&event);
    first+=j==YOUNG ? 8 : 5;
    assert(voiceIndex==first && tracking==(j==YOUNG ? 0 : to_shell(0,j+1)));
    mix_audio(NULL,(Uint8*)pcm,sizeof pcm);
    n=0;
    for(int i=0;i<LEN(pcm);i++) {n+=!!pcm[i];loudest=max(loudest,abs(pcm[i]));}
    assert(n>1600);
  }
  assert(wave_ready(me) && outfit_ready(SHELLBACK) && self()->score==300);
  s.tick++;s.reef.glide[0]=BURST_TICKS-1;s.reef.rest[0]=wave_delay()-1;
  reef_feedback(&event);reef_feedback(&event);
  assert(voiceIndex==first+2);
  openpage(PAUSED);reef_feedback(&event);
  openpage(PLAY);reef_feedback(&event);assert(voiceIndex==first+2);
  s.tick++;s.reef.glide[0]=s.reef.rest[0]=0;
  reef_feedback(&event);assert(voiceIndex==first+3);
  int16_t pcm[22050];mix_audio(NULL,(Uint8*)pcm,sizeof pcm);
  for(int i=0;i<LEN(pcm);i++) loudest=max(loudest,abs(pcm[i]));
  s.anglers[0].airUsed=140;s.tick++;reef_feedback(&event);
  assert(shelter_air(self()));
  survival(self());s.tick++;reef_feedback(&event);reef_feedback(&event);
  assert(voiceIndex==first+5);
  sound=0;s.tick++;s.reef.rest[0]=wave_delay();
  reef_feedback(&event);
  assert(voiceIndex==first+5 && loudest>1000 && loudest<31300);
  SDL_CloseAudioDevice(audio);audio=0;SDL_Quit();sound=6;music=7;
  printf("PASS call, automatic next target, reunion, dash, recharge, nest air, mute and resume, mixed audio peak %d\n",loudest);
}
static void rescue_packets(void) {
  front();generate_world(3829,1,true);openpage(PLAY);
  s.p[1].active=1;
  Player *p=s.p+1;
  Peer peer={.id=1};
  Cmd release={.slot=-1},call={.op=TURTLE_CALL,.item=1,.slot=-1,.dz=.58f,.bits=JUMP};
  in[1]=release;
  for(int i=-2;i<=36;i++) {
    Cmd c=call;c.item=i;
    assert(handle(&peer,2,(U*)&c,BASIC_CMD)==((i>=1 && i<=12) || (i>=17 && i<=28)));
    assert(!handle(&peer,2,(U*)&c,QUOTED_CMD) && !handle(&peer,2,(U*)&c,sizeof c));
    in[1]=release;
  }
  Cmd bad=call;
  bad.bits=DIG;
  assert(!handle(&peer,2,(U*)&bad,BASIC_CMD));
  bad.bits=USE|QUOTED_USE;
  assert(!handle(&peer,2,(U*)&bad,QUOTED_CMD));
  Cmd hit={.slot=-1,.bits=USE|ACT|DIG|QUOTED_USE|PERSONAL_PLAN};
  for(int i=0;i<2;i++) {
    in[1]=release;
    if(!i) merge(in+1,hit);
    assert(handle(&peer,2,(U*)&call,BASIC_CMD));
    if(i) merge(in+1,hit);
    assert(in[1].op==TURTLE_CALL && in[1].item==1 && !(in[1].bits&SHELL_HANDS));
    assert(handle(&peer,2,(U*)&release,BASIC_CMD));
    assert(in[1].op==TURTLE_CALL && in[1].item==1 && (in[1].bits&TAP_MASK));
  }
  in[1]=release;
  approach_shell(1,0,1);
  assert(turtle_focus(p)==1);
  command(p,TURTLE_CALL,2);assert(!s.reef.visited);
  command(p,TURTLE_CALL,1);
  assert(leading(1)==1 && s.reef.lead[1].child==1);
  approach_shell(0,0,1);
  command(self(),TURTLE_CALL,1);
  assert(leading(1)==1 && !s.reef.lead[0].child);
  command(self(),TURTLE_CALL,SHELL_WAIT+1);
  command(p,TURTLE_CALL,SHELL_WAIT+2);
  assert(leading(1)==1 && valid(&s));
  command(p,TURTLE_CALL,SHELL_WAIT+1);
  assert(leading(1)<0 && s.reef.site[0][0]);
  puts("PASS short calls only, both input merge orders, no trigger leak, stale aim, wrong hatchling and active seat protected");
}
static void rescue_log(void) {
  front();slot=3;
  assert(!open_snapshot(basepath,slot,1,1701,0,0,true));openpage(PLAY);
  assert(!style_visible(SHELLBACK));
  assert(!outfit_ready(SHELLBACK));
  button(6);assert(page==PAUSED);button(4);assert(page==TIDE_LOG);
  int row=cur;
  key(SDL_SCANCODE_G);assert(page==COVE_LOG && cur==1 && !covelog.c && !covelog.map);
  button(10);assert(!covelog.c);
  button(2);assert(covelog.map);
  paint();
  D before=digest((const U*)pixels,sizeof pixels);
  button(2);assert(!covelog.map);
  paint();assert(digest((const U*)pixels,sizeof pixels)!=before);
  button(1);assert(page==TIDE_LOG && cur==row);
  button(8);button(12);button(12);assert(cur==3);
  button(0);assert(page==PLAY && tracking==to_shell(0,3));
  assert(savegame() && committedHeader.magic!=REEF_MAGIC && remember_route());
  closeworld();front();slot=3;assert(openworld(basepath,3,1,0)==1);
  restore_route(false);assert(tracking==to_shell(0,3));
  openpage(PLAY);
  button(6);button(4);button(8);
  assert(page==COVE_LOG && cur==3);
  button(0);assert(page==PLAY && !tracking);
  Player *p=self();
  p->pos=v(72.36f,14.27f,90.5f);p->ground=0;p->vy=0;
  V q;assert(turtle_at(0,2,1,&q));
  see_shell(p,q);
  assert(get(eyes(p))==SEA && turtle_focus(p)==2 && same_focus(p,aim(p),p));
  Player cam;
  if(shoulder_view(&cam,p)) assert(get(eyes(&cam))==SEA && dot(dir(&cam),add(q,mul(eyes(&cam),-1)))>0);
  Player away=*p;away.yaw+=PI;
  assert(!same_focus(p,aim(p),&away));
  third=1;paint();third=0;paint();
  button(3);assert(leading(2)==0 && style_visible(SHELLBACK));
  assert(!outfit_ready(SHELLBACK));
  command(p,DRESS,SHELLBACK);assert(s.outfit[0]!=SHELLBACK);
  for(int i=0;i<style_count();i++) assert(style_row(style_id(i))==i);
  assert(style_id(style_count()-1)==SHELLBACK);
  lead_swim(0);button(6);button(4);button(8);
  assert(page==COVE_LOG && cur==2);
  button(3);assert(page==PLAY && tracking==to_shell(0,2));
  for(int n=0;n<SHELL_STEPS && leading(2)>=0;n++) lead_swim(0);
  assert(leading(2)<0 && s.reef.site[0][1] && valid(&s));
  assert(savegame() && committedHeader.magic==REEF_MAGIC);
  closeworld();front();
  generate_world(582441,1,true);assert(expand_world(3,0));
  openpage(PLAY);open_covelog(0,0);
  for(int i=0;i<4;i++) {
    assert(covelog.c==i && cur==0);
    for(int j=0;j<=YOUNG;j++) {
      assert(cur==j);
      paint();button(2);paint();button(2);button(12);
    }
    button(10);
  }
  button(9);assert(covelog.c==3);
  button(11);assert(cur==YOUNG);
  button(0);assert(page==PLAY && tracking==to_shell(3,YOUNG));
  assert(shell_route(tracking) && family_route(tracking)==3 && tracked_shell(tracking)==3);
  assert(shell_bearing(self()));
  puts("PASS Cove Log controls, four island maps, resume and clear tracking, wet camera, locked outfit and release at next cell");
}
static void rescue_cache(void) {
  front();generate_world(12931,1,true);assert(expand_world(6,0));
  for(int c=0;c<COVES;c++) {
    const Cove *m=cove_map(c);
    D original=m->edit;
    int k=m->young[0];
    assert(m->open[k]);
    V q=pool_pos(c,k);
    int x=fl(q.x),z=fl(q.z),y=fl(q.y);
    put(62,31,62,c&1 ? ROCK : GLASS);
    assert(cove_map(c)->edit==original);
    put(x,y,z,GLASS);
    assert(cove_map(c)->edit!=original && !m->open[k] && !m->distance[k]);
    for(int j=0;j<YOUNG;j++) assert(m->young[j]!=k && m->young[j]);
    put(x,y,z,SEA);
    assert(cove_map(c)->young[0]==k && m->open[k]);
    assert(settle_cove(c));
    assert(cove_map(c)->anchor && m->anchor==s.reef.den[c]);
    put(67,22,63,c&1 ? BOARD : ROCK);
    assert(cove_map(c)->anchor==s.reef.den[c] && s.reef.site[c][0]==k);
  }
  assert(valid(&s) && valid_coves(&s,(BlockRead){.blocks=world}));
  puts("PASS nearby submerged edits reroute unclaimed sites, distant construction preserves all four cached coves");
}
static void rescue_archive(void) {
  for(int large=0;large<=1;large++) {
    front();slot=4+large;
    assert(!open_snapshot(basepath,slot,0,20637,0,0,true));
    openpage(PLAY);
    if(large) assert(expand_world_kind(3,0,true,false));
    s.runs.built=1;
    assert(valid(&s) && savegame() && committedHeader.magic==RUN_MAGIC);
    Head prior=committedHeader;
    char archive[700];snprintf(archive,sizeof archive,"%s.pre50-%08x",savefile,prior.sum);
    assert(access(archive,F_OK) && errno==ENOENT);
    rescue_start(large ? 2 : 0,2,0);
    lead_swim(0);
    assert(valid(&s) && s.reef.visited);
    // An unrelated file at the upgrade path must survive a failed
    // autosave. The committed v23 slot remains playable for a retry.
    FILE *foreign=fopen(archive,"wx");assert(foreign);
    assert(fputs("unrelated",foreign)>=0 && !fclose(foreign));
    assert(begin_autosave() && finish_write(true)<0 && diskFault);
    assert(prior.sum==committedHeader.sum);
    State old;
    assert(loadfile(savefile,&old)==1 && !old.reef.visited && old.runs.built);
    char token[20]={0};
    foreign=fopen(archive,"r");assert(foreign);
    assert(fread(token,1,19,foreign)==9 && !strcmp(token,"unrelated") && !fclose(foreign));
    assert(!unlink(archive));
    Families now=s.reef;
    assert(begin_autosave() && finish_write(true)==1 && !diskFault && committedHeader.magic==REEF_MAGIC);
    assert(loadfile(archive,&old)==1 && !memcmp(packet,&prior,sizeof prior) && !old.reef.visited);
    assert(s.runs.built && old.runs.built);
    closeworld();assert(openworld(basepath,slot,0,0)==1);
    assert(s.runs.built && W==(large ? 256 : 128) && !memcmp(&now,&s.reef,sizeof now));
    for(int j=0;j<3;j++) {step();assert(savegame());}
    assert(loadfile(archive,&old)==1 && !memcmp(packet,&prior,sizeof prior) && !old.reef.visited);
    closeworld();
  }
  puts("PASS v23 to v24 on both island sizes, archive collision leaves prior slot intact, retry preserves original through three saves");
}
static void rescue_rejoin(void) {
  front();generate_world(1701,0,true);
  Player *p=s.p+1;
  p->active=1;
  V q=v(64.5f,14.16f,88.5f);
  assert(!blocked(q) && get(q)==SEA);
  self()->pos=p->pos=q;
  p->ground=0;p->vy=-.05f;s.anglers[1].airUsed=87;
  int hp=p->hp;
  space_arrival(1);
  assert(dist(p->pos,q)==1 && get(p->pos)==SEA && !p->vy && strstr(p->note,"NEARBY"));
  assert(p->hp==hp && s.anglers[1].airUsed==87 && !actor_collision(p->pos,person,p,NULL));
  V resume=p->pos;
  space_arrival(1);assert(!dist(p->pos,resume));
  p->pos=q;put(65,17,88,GLASS);
  assert(!water_arrival(p,add(q,v(1,0,0)),false));
  space_arrival(1);
  assert(p->pos.x<q.x && !blocked(p->pos) && get(p->pos)==SEA);
  put(65,17,88,SEA);
  // A join at a combined body must not place a diver inside the wall
  // on a diagonal or beyond a row of posts.
  p->pos=q;
  put(65,14,88,BLOCK);
  assert(!water_arrival(p,add(q,v(1,0,1)),false));
  put(65,14,88,SEA);
  assert(expand_world(1,0));
  q=v(132.5f,SEA_LINE+.02f,64.5f);
  assert(board_space(p,q));
  embark(self(),q);embark(p,q);
  s.far.time[1]=COUNTDOWN+1;
  space_arrival(1);
  assert(s.far.sailing[1] && s.far.time[1]==COUNTDOWN+1 && on_water(p->pos));
  assert(dist(p->pos,q)==1 && !actor_collision(p->pos,boardBody,p,NULL));
  assert(strstr(p->note,"SKIFF") && valid(&s));
  for(int i=0;i<2;i++) disembark(i);
  self()->pos=p->pos=v(64.5f,28,62.5f);
  for(int x=59;x<=69;x++) for(int z=57;z<=67;z++)
    for(int y=27;y<=33;y++) put(x,y,z,AIR);
  put(67,27,64,BOARD);
  space_arrival(1);
  assert(fabsf(p->pos.x-67.5f)<.01f && strstr(p->note,"SAFE GROUND"));
  put(67,27,64,AIR);p->pos=self()->pos;
  space_arrival(1);
  assert(strstr(p->note,"RESPAWN") && !blocked(p->pos) && !actor_collision(p->pos,person,p,NULL));
  puts("PASS shared dive rejoin without recall or free air, wet roof and diagonal wall guards, skiff stays in race, explicit dry fallback");
}
static void shelter_build(void) {
  // A four-player replay once landed a roof over Pippa's column and
  // made the generator choose her neighbour, directly inside a swimmer.
  front();slot=6;
  assert(!open_snapshot(basepath,slot,1,362973,0,0,true));openpage(PLAY);
  nc=0;
  V home,q;
  assert(turtle_at(0,1,1,&home) && !s.reef.visited && home.x==57.5f && home.z==87.5f);
  Player *p=self();
  p->pos=v(57.89618f,16.32198f,86.52354f);p->vy=0;p->ground=0;
  assert(!actor_collision(p->pos,person,p,NULL));
  int roof=idx(57,18,87);
  assert(world[roof]==AIR && change(idx(47,23,76),BOARD) && !s.reef.visited);
  assert(savegame() && committedHeader.magic!=REEF_MAGIC);
  assert(change(roof,GLASS));
  assert(s.reef.visited==1 && !s.reef.home && !outfit_ready(SHELLBACK));
  assert(turtle_at(0,1,1,&q) && !dist(q,home) && !open_column(0,q));
  assert(!actor_collision(p->pos,person,p,NULL));
  assert(valid(&s) && valid_coves(&s,(BlockRead){.blocks=world}));
  assert(begin_autosave() && finish_write(true)==1 && committedHeader.magic==REEF_MAGIC);
  closeworld();assert(openworld(basepath,6,1,0)==1 && !movedOnLoad);
  assert(turtle_at(0,1,1,&q) && !dist(q,home) && !actor_collision(p->pos,person,p,NULL));
  assert(world[roof]==GLASS && change(roof,AIR) && open_column(0,home));
  assert(turtle_at(0,1,1,&q) && !dist(q,home));
  assert(!site_occupant(57,17,87,57,17,87));
  assert(change(idx(57,17,87),BOARD));
  assert(turtle_at(0,1,1,&q) && !dist(q,home) && !open_column(0,q));
  assert(!actor_collision(p->pos,person,p,NULL));
  assert(change(idx(57,17,87),SEA));
  see_shell(p,q);button(3);assert(leading(1)==0 && valid(&s));
  closeworld();
  puts("PASS seed 362973, adjacent swimmer, first cove edit keeps all sites through roof, water edits and reload");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures();front();
  sites();shelter_build();rescue_rejoin();rescue_archive();
  rescue_log();rescue_cache();rescue_packets();rescue_sounds();
  reef_obstacles();dash();rescue_midway();rescue_formats();family_journeys();
}
