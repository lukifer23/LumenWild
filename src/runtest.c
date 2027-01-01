// Jump and timing checks use the actual solver. A raised test platform
// covers unusual contact angles without replacing the island below it.
#define LW_BEFORE_UNDERWAY true
#define main lumenwild_entry
#include "main.c"
#undef main
static void open_yard(int file,int shape) {
  front();slot=file;
  assert(!open_snapshot(basepath,slot,1,1701,0,0,true));
  openpage(PLAY);
  for(int i=0;i<N;i++) in[i]=(Cmd){.slot=-1};
  for(int z=48;z<=80;z++) for(int x=48;x<=80;x++)
    for(int y=29;y<H;y++) put(x,y,z,y==29 ? ROCK : AIR);
  refresh_sky();nc=0;
  Player *p=self();
  p->pos=v(64.5f,30,68.5f);p->ground=1;p->vy=0;
  Blueprint b=blueprint(shape);
  for(int j=1;j<ITEMS;j++) p->inv[j]=b.cost[j];
  assert(look_at(v(64.5f,29.98f,64.5f)).prev==idx(64,30,64));
  use_shape(shape,b.n);
  assert(s.runs.built && valid(&s));
  assert(!p->inv[BOARD] && !p->inv[BLOCK] && !p->inv[WOOL] && !p->inv[LAMP]);
}
static void expect_order(int n) {
  CourseRun *r=s.runs.run;
  if(rung_count(r->lap.order)!=n)
    printf("phase %d order %x expected %d pos %f %f %f k %d ground %d\n",r->mode,r->lap.order,n,
           self()->pos.x,self()->pos.y,self()->pos.z,under_boot(self()->pos),self()->ground);
  assert(rung_count(r->lap.order)==n && valid(&s));
}
static void arm_clock(void) {
  int k=idx(64,30,64);
  assert(look_at(v(64.5f,30.77f,64.5f)).k==k);
  Cmd c={.slot=-1,.bits=USE};quote_use(self(),&c);
  act_tick(c);
  assert(s.runs.run[0].mode==RUN_WAIT);
  walk_to(64.5f,64.5f);
  assert(stood_on(self())==track_tile(k) && s.runs.run[0].mode==RUN_READY);
}
static void round_trip(void) {
  open_yard(1,BELL_YARD);
  arm_clock();
  CourseRun *r=s.runs.run;
  for(int j=0;j<120;j++) act_tick((Cmd){.slot=-1});
  assert(!r->lap.ticks && !s.runs.medals);
  for(int pass=0;pass<3;pass++) {
    if(pass) {
      int k=idx(64,30,64);
      assert(look_at(v(64.5f,30.96f,64.28f)).k==k);
      use_shape(SINGLE,0);
      assert(r->mode==RUN_READY);
    }
    walk_to(63.5f,62.5f);expect_order(1);
    if(!pass) {
      assert(savegame() && committedHeader.magic==RUN_MAGIC);
      RunBook before=s.runs;
      assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && !memcmp(&s.runs,&before,sizeof before));
    }
    int wait=pass==0 ? 12 : pass==1 ? 0 : 21;
    while(wait--) act_tick((Cmd){.slot=-1});
    expect_order(1);
    walk_to(64.5f,60.5f);expect_order(2);
    walk_to(65.5f,62.5f);expect_order(3);
    assert(r->mode==RUN_LIVE && valid(&s));
    walk_to(64.5f,64.5f);expect_order(3);
    assert(r->mode==(pass<2 ? RUN_BEST : RUN_DONE));
    assert(s.runs.write==1 && s.runs.medals==RIBBON_FINISH);
    assert(s.runs.best[0].ticks==r->lap.ticks-(pass==2 ? 21 : 0));
    printf("Circuit %d ticks, best %d\n",r->lap.ticks,s.runs.best[0].ticks);
  }
  assert(savegame() && openworld(basepath,1,1,0)==1 && !movedOnLoad);
  assert(s.runs.best[0].ticks && s.runs.medals==RIBBON_FINISH);
  closeworld();
  puts("PASS flat course, L2 quote, start on departure, 3 laps, one faster record, slower retry, active and final saves");
}
static void pad_jump(float x,float z) {
  Player *p=self();
  walk_to(x,z);
  assert(p->ground && paw_floor(stood_on(p))==SPRING_MAT);
  act_tick((Cmd){.slot=-1,.bits=JUMP});
  assert(!p->ground && p->vy>.42f && s.runs.pad[0].kind==MAT_LEAP);
  for(int j=0;j<10;j++) act_tick((Cmd){.slot=-1});
  assert(!p->ground && !blocked(p->pos));
}
static void jump_courses(void) {
  Player *p=self();
  for(int shape=KITE_JUMP;shape<=SKY_CROWN;shape++) {
    open_yard(shape-KITE_JUMP+2,shape);
    arm_clock();
    if(shape==KITE_JUMP) {
      walk_to(63.5f,63.5f);expect_order(1);
      walk_to(65.5f,63.5f);expect_order(2);
      pad_jump(64.5f,62.5f);
      walk_to(65.5f,60.5f);await_ground();expect_order(3);
      walk_to(63.5f,60.5f);expect_order(4);
    } else {
      walk_to(62.5f,64.5f);expect_order(1);
      pad_jump(62.5f,62.5f);
      walk_to(62.5f,60.5f);await_ground();expect_order(2);
      pad_jump(64.5f,60.5f);
      walk_to(66.5f,60.5f);await_ground();expect_order(3);
      walk_to(66.5f,62.5f);expect_order(4);
      walk_to(66.5f,64.5f);expect_order(5);
    }
    walk_to(64.5f,64.5f);await_ground();
    assert(p->hp==10 && s.runs.run[0].mode==RUN_BEST && s.runs.medals==RUN_RIBBONS && valid(&s));
    assert(savegame() && committedHeader.magic==RUN_MAGIC);
    printf("PASS course %d, height %d, %u bells, time %u ticks, return with full health\n",
           shape,shape==KITE_JUMP ? 3 : 6,s.runs.best[0].count,s.runs.best[0].ticks);
    closeworld();
  }
}
static void check_pcm(RunEvents *events,int voicesDue,int lights) {
  unsigned last=voiceIndex,stars=emitted;
  int16_t pcm[22050];
  race_feedback(events); race_feedback(events);
  if(voiceIndex!=last+voicesDue || emitted!=stars+lights)
    printf("mode %d tone %d/%d sparks %d/%d\n",s.runs.run[0].mode,
           (int)(voiceIndex-last),voicesDue,(int)(emitted-stars),lights);
  assert(voiceIndex==last+voicesDue && emitted==stars+lights);
  mix_audio(NULL,(Uint8*)pcm,sizeof pcm);
  int maxSample=0,count=0;
  for(int i=0;i<LEN(pcm);i++) {
    maxSample=max(maxSample,abs(pcm[i]));
    count+=pcm[i]!=0;
  }
  if(voicesDue && sound) assert(maxSample>=650 && maxSample<31000 && count>620);
  else assert(!maxSample);
}
static void listen_run(void) {
  open_yard(4,KITE_JUMP);
  sound=8;music=0;
  assert(!SDL_Init(SDL_INIT_AUDIO));
  SDL_AudioSpec spec={.freq=22050,.format=AUDIO_S16SYS,.channels=1,.samples=512,.callback=mix_audio};
  audio=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
  assert(audio);
  tune_samples();
  RunEvents events={0};
  RunBook *b=&s.runs;
  CourseRun *r=b->run;
  Player *p=self();
  Hit h=look_at(v(64.5f,30.77f,64.5f));
  assert(h.k==idx(64,30,64));
  assert(interaction(p,h,-1,-1).action==Y_COURSE);
  interact();assert(page==COURSE_CARD);
  paint();
  button(13);paint();
  assert(courseCard.item==5);
  button(2);paint();assert(courseCard.tab==DIAL_TIMES);
  button(3);paint();assert(courseCard.tab==DIAL_RULES);
  button(1);button(1);assert(page==PLAY && !r->mode);
  memset(voices,0,sizeof voices);
  check_pcm(&events,0,0);
  use_shape(SINGLE,0);
  assert(r->mode==RUN_WAIT);
  check_pcm(&events,1,0);
  for(int z=67;z>=65;z--) {
    walk_to(64.5f,z+.5f);
    check_pcm(&events,0,0);
  }
  walk_to(64.5f,64.5f);
  assert(r->mode==RUN_READY);
  check_pcm(&events,2,10);
  act_tick((Cmd){.slot=-1,.dx=-1,.dz=1});
  walk_to(64.5f,63.5f);
  assert(r->mode==RUN_LIVE);
  check_pcm(&events,1,0);
  walk_to(63.5f,63.5f);expect_order(1);
  check_pcm(&events,1,12);
  walk_to(64.5f,63.5f);walk_to(63.5f,63.5f);expect_order(1);
  check_pcm(&events,0,0);
  act_tick((Cmd){.slot=-1});
  race_feedback(&events);
  walk_to(64.5f,63.5f);race_feedback(&events);
  walk_to(65.5f,63.5f);expect_order(2);
  check_pcm(&events,1,12);
  prepare_hud();
  assert(needle.race==track_tile(idx(64,30,62)) && needle.raceColor==PINK);
  walk_to(64.5f,62.5f);
  assert(stood_on(p)==track_tile(idx(64,30,62)));
  race_feedback(&events);
  act_tick((Cmd){.slot=-1,.bits=JUMP});
  check_pcm(&events,2,12);
  int t=0;
  while(!p->ground && t++<60) {
    act_tick((Cmd){.slot=-1,.bits=DOWN});
    if(!p->ground) race_feedback(&events);
  }
  assert(p->ground && b->pad[0].kind==MAT_CATCH);
  check_pcm(&events,2,7);
  sound=0;
  act_tick((Cmd){.slot=-1,.bits=JUMP});
  check_pcm(&events,0,12);
  for(int j=0;j<10;j++) act_tick((Cmd){.slot=-1});
  walk_to(65.5f,60.5f);await_ground();expect_order(3);
  sound=8;
  race_feedback(&events);
  walk_to(64.5f,60.5f);race_feedback(&events);
  walk_to(63.5f,60.5f);expect_order(4);
  check_pcm(&events,1,12);
  prepare_hud();
  assert(needle.race==r->lap.origin && needle.raceColor==TEAL);
  walk_to(64.5f,62.5f);
  race_feedback(&events);
  walk_to(64.5f,63.5f);
  race_feedback(&events);
  walk_to(64.5f,64.5f);await_ground();
  assert(r->mode==RUN_BEST);
  check_pcm(&events,7,26);
  assert(savegame());
  int best=r->lap.ticks;
  closeworld();front();race_feedback(&events);
  assert(openworld(basepath,4,1,0)==1 && r->lap.ticks==best);
  openpage(PLAY);
  check_pcm(&events,0,0);
  assert(outfit_ready(SKYRUNNER));
  command(p,DRESS,SKYRUNNER);assert(s.outfit[0]==SKYRUNNER && valid(&s));
  clock_open(h.k);button(0);paint();assert(courseCard.trace);
  button(2);paint();button(6);
  assert(page==PLAY && b->medals==RUN_RIBBONS && savegame());
  SDL_CloseAudioDevice(audio);audio=0;SDL_Quit();
  closeworld();
  puts("PASS live Y chart, goal and mat bearing, bell and spring PCM, mute, no duplicate sparks or reload fanfare, Skyrunner outfit");
}
static void legacy_and_wide(void) {
  open_yard(5,BELL_YARD);
  arm_clock();
  walk_to(63.5f,62.5f);expect_order(1);
  walk_to(64.5f,60.5f);walk_to(65.5f,62.5f);
  walk_to(64.5f,64.5f);
  assert(s.runs.run[0].mode==RUN_BEST && s.runs.write==1);
  clock_press(self(),idx(64,30,64));act_tick((Cmd){.slot=-1});
  assert(s.runs.run[0].mode==RUN_READY);
  walk_to(65.5f,62.5f);expect_order(1);
  assert(savegame() && W==128 && committedHeader.magic==RUN_MAGIC);
  Head home=committedHeader;
  RunBook old=s.runs;
  closeworld();
  assert(!copy_slot_as(basepath,5,6,PRIMARY,home.sum,1));
  front();
  assert(openworld(basepath,6,1,0)==1 && W==256 && !movedOnLoad);
  assert(!memcmp(&old,&s.runs,sizeof old));
  assert(s.runs.run[0].mode==RUN_LIVE && valid_run_tiles(&s,(BlockRead){.blocks=world}));
  openpage(PLAY);
  walk_to(64.5f,60.5f);walk_to(63.5f,62.5f);walk_to(64.5f,64.5f);expect_order(3);
  assert(s.runs.run[0].mode>=RUN_DONE && s.runs.write==1 && savegame());
  closeworld();
  assert(openworld(basepath,5,1,0)==1 && W==128 && !movedOnLoad);
  assert(!memcmp(&old,&s.runs,sizeof old) && committedHeader.sum==home.sum);
  closeworld();
  puts("PASS in-progress lap and previous record copied from 128 to 256, finish on copy, untouched source");
}

static void start_on_clock(void) {
  int k=idx(64,30,64);
  assert(stood_on(self())==track_tile(k));
  clock_press(self(),k);
  act_tick((Cmd){.slot=-1});
}
static void score_book(void) {
  open_yard(7,BELL_YARD);
  arm_clock();
  RunBook *b=&s.runs;
  CourseRun *r=b->run;
  D origin=r->lap.origin,original=r->lap.layout;
  int early=idx(61,30,65);
  assert(change(early,SPRING_MAT) && !r->mode);
  assert(change(early,AIR));
  assert(live_course(origin).layout==original);
  // Thirteen distinct spring configurations on one small circuit.
  // A slower result and a tied result keep the earlier winner's order.
  for(int trial=0;trial<=RUN_RECORDS;trial++) {
    nc=0;
    if(trial) assert(change(idx(58+trial,30,67),SPRING_MAT));
    start_on_clock();
    assert(r->mode==RUN_READY);
    RunCourse c=live_course(origin);
    assert(c.springs==trial && run_record(b,origin,c.layout)<0);
    walk_to(65.5f,62.5f);walk_to(64.5f,60.5f);walk_to(63.5f,62.5f);
    walk_to(64.5f,64.5f);
    assert(r->mode==RUN_BEST && b->write==(trial+1)%RUN_RECORDS);
    assert(clock_times()==min(trial+1,RUN_RECORDS) && clock_result(0).layout==c.layout);
    assert(valid_run_book(&s));
    if(trial==1) {
      int at=idx(59,30,67);
      nc=0;
      assert(change(at,AIR) && live_course(origin).layout==original);
      assert(run_record(b,origin,original)==0 && change(at,SPRING_MAT));
      assert(run_record(b,origin,live_course(origin).layout)==1);
    }
  }
  assert(run_record(b,origin,original)<0);
  RunLap best=b->best[0];
  assert(best.order==0x213);
  start_on_clock();
  walk_to(63.5f,62.5f);walk_to(64.5f,60.5f);walk_to(65.5f,62.5f);walk_to(64.5f,64.5f);
  assert(r->mode==RUN_DONE && best.ticks==r->lap.ticks && best.order!=r->lap.order);
  assert(!memcmp(&best,b->best,sizeof best));
  clock_open(idx(64,30,64));button(2);
  for(int i=0;i<RUN_RECORDS;i++) { assert(courseCard.line==i);paint();button(12); }
  assert(!courseCard.line);button(6);
  assert(valid(&s) && savegame());
  RunBook old=*b;
  closeworld();front();
  assert(openworld(basepath,7,1,0)==1 && !memcmp(&old,&s.runs,sizeof old));
  closeworld();
  puts("PASS thirteen layouts and twelve records, restoring a layout, both pages, tie preserves earlier order, reopen");
}
static void limit_cases(void) {
  open_yard(8,BELL_YARD);
  int clock=idx(64,30,64),high=idx(64,32,60);
  Player *p=self();
  D start=track_tile(clock);
  CourseRun *r=&s.runs.run[0];
  RunCourse layout=live_course(start);
  assert(layout.count==3 && !layout.springs && blocked_bell(&layout)==-1);
  assert(change(high,GLASS));
  assert(blocked_bell(&layout)==1);
  clock_press(p,clock);
  assert(!r->mode && strstr(p->note,"BELL 1"));
  clock_open(clock);paint();button(1);
  assert(change(high,AIR));
  arm_clock();
  assert(change(clock+W*W,GLASS) && !r->mode && strstr(p->note,"BLOCKED"));
  assert(change(clock+W*W,AIR));
  start_on_clock();
  assert(change(idx(53,30,64),RUN_BELL)); // Eleven to west
  assert(change(idx(64,41,64),RUN_BELL)); // Eleven above
  assert(change(idx(64,23,65),SPRING_MAT)); // Seven below
  assert(live_course(start).layout==layout.layout && r->mode==RUN_READY);
  clock_press(p,clock);assert(!r->mode);
  for(int i=0;i<6;i++) assert(change(idx(54+i*4,30,54),RUN_BELL));
  start_on_clock();
  assert(!r->mode && strstr(p->note,"TOO MANY") && live_course(start).count==9);
  assert(change(idx(54,30,54),AIR));
  start_on_clock();
  assert(r->mode==RUN_READY && r->lap.count==8);
  clock_open(clock);
  for(int i=0;i<9;i++) { assert(courseCard.item==i);paint();button(14); }
  assert(!courseCard.item);
  assert(change(clock,AIR) && !r->mode);
  paint();assert(!courseCard.layout && !courseCard.item);
  button(13);button(6);
  assert(page==PLAY && change(clock,RUN_CLOCK));
  start_on_clock();
  r->wait=RUN_DURATION;act_tick((Cmd){.slot=-1});
  assert(!r->mode && strstr(p->note,"IDLE"));
  start_on_clock();walk_to(64.5f,63.5f);
  assert(r->mode==RUN_LIVE);
  r->lap.ticks=RUN_DURATION;act_tick((Cmd){.slot=-1});
  assert(!r->mode && strstr(p->note,"TIME UP"));
  walk_to(64.5f,64.5f);start_on_clock();p->fly=1;
  race_tick(0);assert(!r->mode && strstr(p->note,"ON FOOT"));
  clock_press(p,clock);assert(!r->mode && strstr(p->note,"LAND"));
  p->fly=0;
  start_on_clock();
  assert(r->mode==RUN_READY && valid(&s));
  // A pad can be taken apart only when both component stacks fit.
  int k=idx(74,30,54);
  p->inv[BLOCK]=999;
  dismantle_track(p,k);
  assert(world[k]==RUN_BELL && r->mode==RUN_READY && !p->inv[BOARD]);
  p->inv[BLOCK]--;
  dismantle_track(p,k);
  assert(!world[k] && !r->mode && p->inv[BOARD]==1 && p->inv[BLOCK]==999);
  dismantle_track(p,idx(64,30,63));
  assert(p->inv[BOARD]==2 && p->inv[BLOCK]==999);
  for(int x=58;x<=70;x+=4) assert(change(idx(x,30,54),AIR));
  for(int x=63;x<=65;x+=2) assert(change(idx(x,30,62),AIR));
  assert(live_course(start).count==1);
  start_on_clock();assert(!r->mode && strstr(p->note,"2 TO 8"));
  closeworld();
  puts("PASS limited headroom, vertical and horizontal range, eight bells, stale chart, timeout, flight, mining refunds and co-op edits");
}
static void corrupt_cases(void) {
  open_yard(9,BELL_YARD);
  arm_clock();
  walk_to(63.5f,62.5f);walk_to(64.5f,60.5f);walk_to(65.5f,62.5f);walk_to(64.5f,64.5f);
  assert(s.runs.run[0].mode==RUN_BEST);
  start_on_clock();
  walk_to(63.5f,62.5f);expect_order(1);
  int bytes=checkpoint_bytes(packet,&s,world);
  State out;
  Head saved;memcpy(&saved,packet,sizeof saved);
  assert(saved.magic==RUN_MAGIC && decode(packet+16,bytes-16,&out,saved.magic));
  RunBook *book=&s.runs;
  D origin=book->run[0].lap.origin;
  for(int i=0;i<34;i++) {
    State t=s;
    RunBook *b=&t.runs;
    RunLap *a=b->best;
    CourseRun *r=b->run;
    switch(i) {
      case 0:b->built=0;break;
      case 1:b->built=2;break;
      case 2:b->reserved=1;break;
      case 3:b->medals|=16;break;
      case 4:b->medals=0;break;
      case 5:b->write=0;break;
      case 6:b->write=RUN_RECORDS;break;
      case 7:b->best[1]=*a;b->write++;break;
      case 8:b->best[2]=*a;b->write++;break;
      case 9:a->origin=0;break;
      case 10:a->layout=0;break;
      case 11:a->seat=0;break;
      case 12:a->seat=N+1;break;
      case 13:a->order=0x22;break;
      case 14:a->order=0x12;break;
      case 15:a->order=0x3120;break;
      case 16:a->order=0xf12;break;
      case 17:a->count=9;break;
      case 18:a->ticks=RUN_DURATION+1;break;
      case 19:a->ticks=1;break;
      case 20:b->pad[0]=(PadContact){.kind=MAT_CATCH};break;
      case 21:b->pad[0].age=2;break;
      case 22:r->lap.origin=0;break;
      case 23:r->lap.seat=2;break;
      case 24:r->lap.layout++;break;
      case 25:r->lap.count++;break;
      case 26:r->mode=RUN_BEST+1;break;
      case 27:r->show++;break;
      case 28:r->wait++;break;
      case 29:r->mode=RUN_WAIT;break;
      case 30:r->mode=RUN_NONE;break;
      case 31:t.outfit[0]=SKYRUNNER;break;
      case 32:b->run[1]=*r;break;
      case 33:*b=(RunBook){0};break;
    }
    bytes=checkpoint_bytes(packet,&t,world);
    Head h;
    memcpy(&h,packet,sizeof h);
    assert(!decode(packet+16,bytes-16,&out,h.magic));
  }
  D ids[128];
  U data[128*5]={0};
  for(int i=0;i<126;i++) {
    ids[i]=idx(52+i%24,24+i%17,56+i%19);
    data[i*5+4]=world[ids[i]];
  }
  ids[126]=ids[127]=idx(64,30,60);data[126*5+4]=AIR;data[127*5+4]=RUN_BELL;
  BlockRead incoming={.blocks=world,.index=ids,.edits=data,.count=127};
  assert(!valid_run_tiles(&s,incoming));
  incoming.count++;
  assert(valid_run_tiles(&s,incoming));
  assert(read_course(incoming,W,origin).layout==live_course(origin).layout);
  RunLap full={.origin=origin,.seat=N,.ticks=36,.count=8,.order=0x87654321,.layout=1};
  assert(valid_lap(full,W,true) && rung_count(full.order)==8 && rung(full.order)==255);
  State copy=s;
  switch_owner(&copy,1);
  assert(!copy.runs.run[0].mode && copy.runs.run[1].lap.seat==2 && copy.runs.best[0].seat==2);
  switch_owner(&copy,1);assert(!memcmp(book,&copy.runs,sizeof *book));
  closeworld();
  puts("PASS 34 malformed records and maps rejected, pending edits in order, eight-bell route, move both player records with a crew copy");
}
// Earn a whole course in a fresh Haven. Use the initial boards and lantern,
// earn cut stone, leave the work site safe and complete the first time.
static void first_race(void) {
  front();slot=10;
  assert(!open_snapshot(basepath,slot,1,1701,0,0,true));
  openpage(PLAY);
  for(int i=0;i<N;i++) in[i]=(Cmd){.slot=-1};
  Player *p=self();
  assert(p->inv[BOARD]==16 && p->inv[LAMP]==3 && !p->inv[BLOCK] && !p->inv[ROCK]);
  walk_to(64.5f,64.5f);walk_to(61.31f,64.5f);
  for(int z=66;z<=68;z++) {
    walk_to(61.31f,z+.5f);
    for(int y=17;y>=14;y--) harvest(60,y,z,.13f);
  }
  assert(p->inv[ROCK]==3);
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=1});
  assert(p->inv[BLOCK]==4 && !p->inv[ROCK]);
  for(int z=68;z>=66;z--) {
    walk_to(61.31f,z+.5f);
    for(int y=15;y<=17;y++) furnish(60,y,z,DIRT,v(59.99f,y+.35f,z+.5f));
  }
  walk_to(61.31f,64.5f);walk_to(65.5f,64.5f);
  act_tick((Cmd){.slot=0,.op=EQUIP,.item=BOARD});
  int clock=idx(65,18,67);
  assert(look_at(v(65.5f,17.98f,67.5f)).prev==clock);
  use_shape(BELL_YARD,15);
  assert(p->inv[BOARD]==1 && p->inv[BLOCK]==1 && p->inv[LAMP]==2);
  assert(world[clock]==RUN_CLOCK && look_at(v(65.5f,18.68f,67.5f)).k==clock);
  Cmd c={.slot=-1,.bits=USE};quote_use(p,&c);act_tick(c);
  assert(s.runs.run[0].mode==RUN_WAIT);
  walk_to(65.5f,67.5f);
  assert(s.runs.run[0].mode==RUN_READY);
  walk_to(66.5f,69.5f);expect_order(1);
  walk_to(65.5f,71.5f);expect_order(2);
  walk_to(64.5f,69.5f);expect_order(3);
  walk_to(65.5f,67.5f);
  assert(s.runs.run[0].mode==RUN_BEST && p->hp==10);
  assert(savegame());
  int ticks=s.runs.best[0].ticks;
  closeworld();front();
  assert(openworld(basepath,10,1,0)==1 && s.runs.best[0].ticks==ticks && !movedOnLoad);
  printf("PASS fresh Haven 1701, gather stone, refill pits, build Bell Yard, run %d ticks, full save and reopen in %d ticks\n",ticks,s.tick);
  closeworld();
}
static void check_pad_sweep(float x,int y,float z,bool across,int samples) {
  Player *p=self();
  for(int power=0;power<4;power++) for(int a=-samples;a<=samples;a++) for(int b=-samples;b<=samples;b++) {
    p->pos=v(x+a*.12f,y,z+b*.12f);
    p->ground=1;p->vy=0;p->yaw=0;
    p->inv[BOOTS]=power&1;
    if(blocked(p->pos) || paw_floor(stood_on(p))!=SPRING_MAT)
      printf("Rejected takeoff %.2f %.2f %.2f\n",p->pos.x,p->pos.y,p->pos.z);
    assert(!blocked(p->pos) && paw_floor(stood_on(p))==SPRING_MAT);
    s.jump[0]=(JumpWindow){0};
    int t=0;
    float gx=x+(across ? 2 : 0),gz=z-(across ? 0 : 2);
    do {
      int flags=(power&2 ? SPRINT : 0) | (t ? 0 : JUMP);
      float speed=(power&1 ? .166f : .131f)*(power&2 ? 1.5f : 1);
      float dx=gx-p->pos.x,dz=p->pos.z-gz,n=fmaxf(speed,hypotf(dx,dz));
      act_tick((Cmd){.slot=-1,.bits=flags,.dx=dx/n,.dz=dz/n});
      assert(!blocked(p->pos));
    } while(!p->ground && ++t<60);
    if(p->pos.y!=y+3) printf("Takeoff %d %d %d from %.1f %d %.1f landed %.3f %.3f %.3f after %d ticks\n",
         power,a,b,x,y,z,p->pos.x,p->pos.y,p->pos.z,t);
    assert(p->ground && p->pos.y==y+3 && hypotf(p->pos.x-gx,p->pos.z-gz)<.02f);
  }
}
static void simultaneous_takeoff(void) {
  open_yard(11,KITE_JUMP);
  check_pad_sweep(64.5f,31,62.5f,false,4);
  // Also check a user-placed lip immediately adjacent to the mat.
  assert(change(idx(64,33,61),BOARD));
  check_pad_sweep(64.5f,31,62.5f,false,0);
  closeworld();
  open_yard(12,SKY_CROWN);
  check_pad_sweep(62.5f,31,62.5f,false,4);
  check_pad_sweep(64.5f,34,60.5f,true,4);
  closeworld();
  puts("PASS 976 simultaneous jump and stick starts, 81 positions per spring, four speeds, both tiers and custom lip");
}
static void clock_chord(void) {
  open_yard(13,BELL_YARD);
  Player *p=self();
  p->pos=v(64.5f,32,66.5f);
  // Stand on a real approach tower to aim at the upper clock face.
  put(64,30,66,BOARD);put(64,31,66,BOARD);
  p->slot=0;p->belt[0]=BOARD;p->inv[BOARD]=3;
  int k=idx(64,30,64),upper=k+W*W;
  Hit h=look_at(v(64.5f,30.98f,64.5f));
  assert(h.k==k && h.prev==upper);
  Cmd tap={.bits=DOWN|USE,.slot=-1},both={.slot=-1};
  quote_use(p,&tap);assert(over_clock(tap));
  merge(&both,tap);merge(&both,(Cmd){.slot=-1});
  assert(!(both.bits&DOWN) && over_clock(both));
  Hit other=h;other.prev=h.k+W;
  assert(!check_use(p,other,both));
  p->belt[0]=DIRT;assert(!check_use(p,h,both));
  p->belt[0]=BOARD;
  assert(check_use(p,h,both));
  act_tick(both);
  if(world[upper]!=BOARD) printf("Clock chord failed %s\n",p->note);
  assert(world[upper]==BOARD && p->inv[BOARD]==2 && !s.runs.run[0].mode);
  assert(change(upper,AIR));
  tap=(Cmd){.slot=-1,.bits=USE};
  quote_use(p,&tap);
  merge(&tap,(Cmd){.slot=-1,.bits=DOWN});
  assert(!over_clock(tap) && (tap.bits&DOWN));
  act_tick(tap);
  assert(s.runs.run[0].mode==RUN_WAIT && p->inv[BOARD]==2 && !world[upper]);
  tap=(Cmd){.slot=-1,.bits=USE};quote_use(p,&tap);act_tick(tap);
  assert(!s.runs.run[0].mode && strstr(p->note,"ENDED"));
  closeworld();
  puts("PASS B and L2 preserved across packet merging, changed face or held item refused, late B cannot turn a clock tap into a build");
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures();front();
  clock_chord();simultaneous_takeoff();
  round_trip();
  jump_courses();
  listen_run();
  legacy_and_wide();score_book();
  limit_cases();corrupt_cases();first_race();
}
