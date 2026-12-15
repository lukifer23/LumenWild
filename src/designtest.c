// Exercise the geometry, bill and simulation without granting any
// knowledge, moving items into storage or completing a build in the UI.
#define main lumenwild_entry
#include "main.c"
#undef main
static V corner(int x,int y,int z) { return v(42+x,31+y,30+z); }
static void box_put(int x,int y,int z,int m) { put(42+x,31+y,30+z,m); }
static void clear_box(void) {
  for(int x=0;x<8;x++) for(int y=0;y<8;y++) for(int z=0;z<8;z++) box_put(x,y,z,AIR);
}
static Design sample_home(void) {
  clear_box();
  const int lower[][4]={{BOARD,OPEN_DOOR,BOARD,OVEN},{CHEST,BED,STEPS,SHELF},{DIRT,GRASS,READY,MUSIC_ON}};
  const int upper[][4]={{GLASS,OPEN_TOP,GLASS,LAMP},{AIR,AIR,STEPS,CLOCK_BLOCK},{FRUIT,RIPE,TRELLIS,GLASS}};
  for(int z=0;z<3;z++) for(int x=0;x<4;x++) {
    box_put(x+2,3,z+1,lower[z][x]);
    box_put(x+2,4,z+1,upper[z][x]);
  }
  Design d,other;
  assert(!copy_design(corner(0,0,0),corner(7,7,7),&d));
  assert(!copy_design(corner(5,4,3),corner(2,3,1),&other));
  assert(!memcmp(&other,&d,sizeof d) && d.n==22 && d.width==4 && d.height==2 && d.length==3);
  Blueprint b;
  assert(design_recipe(&d,&b));
  for(int i=0;i<ITEMS;i++) {
    int amount=i==BOARD?8:i==GLASS?3:i==STEPS||i==BRICK?2:
               i==BEAN||i==BUSH||i==CHEST||i==DIRT||i==GRASS||i==BED||i==LAMP;
    assert(b.cost[i]==amount);
  }
  assert(copy_design(corner(2,3,1),corner(5,3,3),&other));
  assert(copy_design(corner(2,4,1),corner(5,4,3),&other));
  return d;
}
static void integrity(void) {
  generate(5102,1);
  Design d=sample_home(),test;
  Blueprint b;
  test=d; test.n=61; assert(!design_recipe(&test,&b));
  test=d; test.n=0; assert(!design_recipe(&test,&b));
  test=d; test.width=8; assert(!design_recipe(&test,&b));
  test=d; test.blocks[4]=test.blocks[3]; assert(!design_recipe(&test,&b));
  test=d; test.blocks[4]=test.blocks[6]; assert(!design_recipe(&test,&b));
  test=d; test.blocks[d.n]=1; assert(!design_recipe(&test,&b));
  for(int m=0;m<128;m++) {
    test=(Design){1,1,1,1,{m<<9}};
    assert(design_recipe(&test,&b)==(building_part(m)&&!door(m)));
    if (design_recipe(&test,&b)) {
      int n=0;
      for(int i=1;i<ITEMS;i++) n+=b.cost[i];
      int extra=m==RUN_BELL ? BLOCK : m==SPRING_MAT ? WOOL :
                m==RUN_CLOCK || m==BELL_STOP || m==SENSOR ? LAMP : projector(m) || m==SUN_RAIL ? STAR :
                prism(m) ? GLASS : 0;
      assert(n==1+!!extra);
      if(track_block(m) || rail(m) || light_part(m)) assert(b.cost[BOARD]==1 && (!extra || b.cost[extra]==1));
    }
  }
  clear_box();
  assert(copy_design(corner(0,0,0),corner(7,7,7),&test));
  box_put(0,0,0,SEA); box_put(1,0,0,RELIC);
  assert(copy_design(corner(0,0,0),corner(7,7,7),&test));
  clear_box();
  for(int i=0;i<=60;i++) {
    box_put(i%8,i%8,i/8,LOG);
    const char *error=copy_design(corner(0,0,0),corner(7,7,7),&test);
    assert(!!error==(i==60));
    if (i==59) assert(test.n==60 && test.height==8 && test.width==8 && test.length==8);
  }
  assert(copy_design(corner(0,0,0),corner(8,0,0),&test));
  assert(copy_design(v(-1,3,3),v(2,3,3),&test));
  puts("PASS tight capture in both directions, live furniture, door pairs, exact ingredients, 128 material ids and extent limits");
}
static Hit ready_site(void) {
  close_builder();
  for(int x=52;x<76;x++) for(int z=55;z<78;z++)
    for(int y=29;y<H;y++) put(x,y,z,y==29 ? ROCK : AIR);
  refresh_sky();
  Player *p=self();
  p->pos=v(64.5f,30,73.5f); p->yaw=0; p->pitch=-atan2f(1.57f,5.f); p->ground=1;
  for(int i=1;i<ITEMS;i++) p->inv[i]=80;
  s.vault[FOOD]=22;
  Hit h=aim(p);
  assert(h.prev==idx(64,30,68));
  nc=0;
  build_active();
  return h;
}
static Cmd build_cmd(Hit h,Design d,int turns) {
  return (Cmd){.slot=-1,.bits=USE|PERSONAL_PLAN|plan_bits(SINGLE,turns)|(turns&4 ? FLIP_PLAN : 0),
               .surface=design_surface(h),.design=d};
}
static void custom_yards(void) {
  generate(925,1);
  for(int shape=BELL_YARD;shape<=SKY_CROWN;shape++) {
    clear_box();
    Blueprint b=blueprint(shape),bill;
    for(int i=0;i<b.n;i++) box_put(3+b.parts[i].x,b.parts[i].y,5-b.parts[i].z,b.parts[i].block);
    Design d;
    assert(!copy_design(corner(0,0,0),corner(7,7,7),&d));
    assert(design_recipe(&d,&bill) && d.n==b.n && !memcmp(b.cost,bill.cost,sizeof b.cost));
    for(int f=0;f<8;f++) {
      Hit h=ready_site();
      Cmd c=build_cmd(h,d,f);
      Plan r=design_site(self(),h,&d,f,&bill);
      assert(!r.error && r.n==d.n);
      in[0]=c;step();
      assert(nc==d.n && builder.at==1);
      int clock=-1;
      for(int i=0;i<r.n;i++) {
        assert(world[r.cells[i]]==r.blocks[i]);
        if(r.blocks[i]==RUN_CLOCK) clock=r.cells[i];
      }
      assert(clock>=0);
      RunCourse track=live_course(track_tile(clock));
      assert(track.count==b.cost[BLOCK] && track.springs==b.cost[WOOL]);
      for(int i=1;i<ITEMS;i++) assert(self()->inv[i]==80-b.cost[i]);
      nc=0;rewind_build(self(),false);
      assert(nc==d.n && !builder.at && !live_course(track_tile(clock)).layout);
      for(int i=1;i<ITEMS;i++) assert(self()->inv[i]==80);
    }
  }
  close_builder();
  puts("PASS three custom courses, all rotations and reflections, exact costs, restore original island");
}
static void contracts(void) {
  generate(925,1);
  Design d=sample_home();
  Player *p=self();
  for(int f=0;f<8;f++) {
    Hit h=ready_site();
    Blueprint b;
    Plan r=design_site(p,h,&d,f,&b);
    assert(!r.error && r.n==d.n);
    int dx=(int)(r.cells[0]%W)-64,dz=(int)(r.cells[0]/W%W)-68;
    assert(dx==((f&1)?0:(f&4 ? 1:-1)*(f&2 ? -1:1)));
    assert(dz==((f&1)?(f&4 ? 1:-1)*(f&2 ? -1:1):0));
    D old=digest(world,SZ);
    Cmd c=build_cmd(h,d,f);
    c.surface++;
    place_design(p,h,&c);
    assert(!nc && strstr(p->note,"TARGET"));
    c.surface--;
    nc=LEN(changes)-d.n+1;
    place_design(p,h,&c);
    assert(nc==LEN(changes)-d.n+1 && strstr(p->note,"BUSY"));
    nc=0;
    p->inv[CHEST]=0;
    place_design(p,h,&c);
    assert(!nc && strstr(p->note,"VAULT"));
    p->inv[CHEST]=80;
    assert(digest(world,SZ)==old && !builder.used);
    in[0]=c; step();
    assert(nc==d.n && builder.at==1 && !(in[0].bits&BUILD_MASK));
    for(int i=1;i<ITEMS;i++) assert(p->inv[i]==80-b.cost[i]);
    for(int i=0;i<d.n;i++) assert(world[r.cells[i]]==r.blocks[i]);
    D built=digest(world,SZ);
    assert(s.vault[FOOD]==22 && built!=old);
    nc=0; rewind_build(p,false);
    assert(!builder.at && nc==d.n && digest(world,SZ)==old);
    for(int i=1;i<ITEMS;i++) assert(p->inv[i]==80);
    nc=0; rewind_build(p,true);
    assert(builder.at && nc==d.n && digest(world,SZ)==built);
    for(int i=1;i<ITEMS;i++) assert(p->inv[i]==80-b.cost[i]);
    for(int i=0;i<d.n;i++) if (r.blocks[i]==SPROUT) change(r.cells[i],BLOOM);
    assert(!builder.used);
    nc=0; rewind_build(p,false); assert(!nc && s.vault[FOOD]==22);
  }
  puts("PASS all eight turns and mirrors, stale aim, tick budget, survival debit, vault stays put, undo redo and growth invalidate");
}
static void obstacles(void) {
  generate(914,2);
  Hit h=ready_site();
  Player *p=self();
  Design d={0};
  clear_box();
  for(int z=0;z<3;z++) for(int x=0;x<3;x++) for(int y=0;y<3;y++)
    if (x!=1 || z!=1 || y==2) box_put(x,y,z,BRICK);
  assert(!copy_design(corner(0,0,0),corner(2,2,2),&d));
  Cmd c=build_cmd(h,d,0);
  p->pos.z=63.5f; p->yaw=PI; assert(aim(p).k==h.k);
  s.p[1]=*p; s.p[1].pos=v(64.5f,30,69.5f);
  place_design(p,h,&c); assert(!nc && strstr(p->note,"PLAYER"));
  s.p[1].active=0;
  s.crit[0].kind=1; s.crit[0].hp=4; s.crit[0].pos=v(64.5f,30,69.5f);
  place_design(p,h,&c); assert(!nc && strstr(p->note,"GRAZER"));
  s.crit[0].hp=0;
  put(65,32,70,LEAF);
  place_design(p,h,&c); assert(!nc && strstr(p->note,"OCCUPIED   CANOPY   X65 Y32 Z70"));
  put(65,32,70,AIR);
  put(64,29,68,HEART);
  c.surface=design_surface(h);
  place_design(p,h,&c); assert(!nc);
  put(64,29,68,ROCK);
  c.surface=design_surface(h);
  p->inv[BRICK]=0;
  place_design(p,h,&c);
  assert(nc==25 && p->inv[BRICK]==0);
  assert(expand_world(2,0) && W==256);
  for(int x=0;x<W;x++) for(int z=90;z<93;z++) {
    put(x,29,z,ROCK);
    for(int y=30;y<33;y++) put(x,y,z,AIR);
  }
  for (int x=0;x<W;x++) {
    int k=idx(x,29,90);
    Blueprint b;
    Plan r=design_site(p,(Hit){.k=k,.prev=k+W*W,.side=1},&d,0,&b);
    assert(!!r.error==(x==0 || x==W-1));
    if(!r.error) for(int i=0;i<r.n;i++) assert(abs(r.cells[i]%W-x)<=1);
  }
  puts("PASS no hollow room around player or grazer, protected surface, occupied roof, creative and every wide east-west column");
}
// Widening must not reuse the skyline from a different position.
static void lens_tests(void) {
  generate(582,1);
  for(int x=56;x<=75;x++) for(int y=30;y<37;y++)
    put(x,y,67,y==36 ? BRICK : BOARD);
  refresh_sky();
  Player p=*self(),high=p;
  p.pos=v(64.5f,30.f,70.5f); p.yaw=p.pitch=0;
  high.pos=v(57.5f,45,83.5f);
  static D ref[3];
  for(int pass=0;pass<2;pass++) {
    if (pass) { start_worker(); assert(worker); }
    set_projection(195.f); view(&high);
    for(int i=0;i<3;i++) {
      set_projection(97.f+i*38);
      view(&p);
      D signature=digest((U *)pixels,sizeof pixels);
      if (!pass) ref[i]=signature;
      else assert(signature==ref[i]);
    }
  }
  stop_worker(); set_projection(195.f);
  puts("PASS identical wide-lens images with one and two render threads after a high camera view");
}
static void picture(const char *file) { paint(); grab(basepath,file); }
static void cross_world(void) {
  front();
  new_mode(2);
  assert(s.mode==2);
  key(SDL_SCANCODE_G);
  assert(page==PALETTE);
  key(SDL_SCANCODE_G);
  assert(page==MY_PLANS && !saved_drawing()->form.n);
  picture("blank");
  button(13); assert(personalSlot==15);
  button(14);
  key(SDL_SCANCODE_RETURN);
  assert(page==PLAY && draftMode==FIRST_MARK && !builder.on);
  // Reuse materials from the Creative world on a different island.
  put(63,18,69,BOARD); put(64,18,69,LOG); put(65,18,69,LAMP);
  refresh_sky();
  Hit h=look_at(v(63.5f,18.5f,69.5f));
  assert(h.k==idx(63,18,69));
  Cmd c={.bits=USE|DIG|ACT,.slot=-1};
  draft_action(self(),&c);
  assert(!c.bits && draftMode==BOX_MARK && desk.a.x==63);
  key(SDL_SCANCODE_G); assert(draftMode==FIRST_MARK);
  mark_corner(h);
  mark_corner(look_at(v(65.5f,18.5f,69.5f)));
  assert(desk.b.x==65);
  picture("corners");
  key(SDL_SCANCODE_Q); assert(desk.screen==REVIEW_PLAN && desk.copy.form.n==3);
  picture("review");
  button(1); assert(page==PLAY && draftMode==BOX_MARK);
  button(3); button(3);
  key(SDL_SCANCODE_O); key(SDL_SCANCODE_A); key(SDL_SCANCODE_K);
  picture("letters");
  key(SDL_SCANCODE_RETURN); key(SDL_SCANCODE_RETURN);
  assert(page==MY_PLANS && !strcmp(saved_drawing()->name,"OAK"));
  button(3); key(SDL_SCANCODE_MINUS); key(SDL_SCANCODE_2);
  key(SDL_SCANCODE_ESCAPE);
  assert(!strcmp(saved_drawing()->name,"OAK"));
  button(3); key(SDL_SCANCODE_MINUS); key(SDL_SCANCODE_2);
  key(SDL_SCANCODE_RETURN);
  assert(!strcmp(saved_drawing()->name,"OAK-2"));
  picture("file");
  button(1); assert(page==PALETTE); button(1); assert(page==PLAY && !draftMode);
  leave_island();
  new_mode(1);
  button(6); button(9); key(SDL_SCANCODE_G);
  assert(!strcmp(saved_drawing()->name,"OAK-2"));
  picture("missing");
  button(0);
  look_at(v(64.5f,17.99f,69.5f));
  assert(draftMode==STAMP_PLAN && builder.on && !self()->inv[LOG]);
  c=(Cmd){.slot=-1,.bits=USE};
  D before=digest(world,SZ);
  draft_action(self(),&c);
  act_tick(c);
  assert(!nc && digest(world,SZ)==before && strstr(self()->note,"CEDAR"));
  picture("short");
  give(self(),LOG,1);
  self()->ttl=0;
  picture("ready");
  act_tick(c);
  assert(nc==3 && at(63,18,69)==BOARD && at(64,18,69)==LOG && at(65,18,69)==LAMP);
  assert(self()->inv[LOG]==0 && self()->inv[BOARD]==15 && self()->inv[LAMP]==2);
  D built=digest(world,SZ);
  picture("built");
  button(2); button(2); assert(draftMode==FIRST_MARK);
  mark_corner(look_at(v(64.5f,18.5f,69.5f)));
  button(3); button(0); assert(page==MY_PLANS && desk.screen==REPLACE_PLAN);
  picture("replace");
  button(1); assert(desk.screen==REVIEW_PLAN && saved_drawing()->form.n==3);
  button(0); button(6);
  assert(saved_drawing()->form.n==1 && !*saved_drawing()->name);
  button(4); button(1); assert(saved_drawing()->form.n==1);
  button(4); key(SDL_SCANCODE_RETURN);
  assert(desk.screen==BROWSE_PLANS && !saved_drawing()->form.n && digest(world,SZ)==built);
  leave_plans();
  assert(page==PLAY && !draftMode);
  // Redo retains its own drawing even when the library slot is gone.
  build_active(); nc=0;
  rewind_build(self(),false);
  assert(nc==3 && digest(world,SZ)==before && self()->inv[LOG]==1);
  nc=0; rewind_build(self(),true);
  assert(nc==3 && digest(world,SZ)==built && !self()->inv[LOG]);
  button(4); leave_island();
  assert(page==TITLE);
  puts("PASS Creative to Haven, two visible corners, keyboard, names, shortages, replace and remove confirmations and independent history");
}
static void library(void) {
  PlanBook book,stale,other;
  assert(read_plans(&book) && book.source==-1);
  stale=book;
  Design d=sample_home();
  Drawing row={.name="RIVER LODGE",.form=d};
  assert(!write_drawing(&book,0,&row));
  assert(book.source==0 && book.book.revision==1);
  assert(write_drawing(&stale,0,&(Drawing){0}));
  for(int j=1;j<PLAN_SLOTS;j++) {
    snprintf(row.name,sizeof row.name,"RIVER LODGE %02d",j+1);
    assert(!write_drawing(&book,j,&row));
  }
  assert(read_plans(&other) && !memcmp(&book.book,&other.book,sizeof book.book));
  stale=book;
  assert(!write_drawing(&book,0,&(Drawing){0}));
  assert(!book.book.slots[0].form.n);
  char path[680];
  snprintf(path,sizeof path,"%s/plans.lock",basepath);
  int fd=open(path,O_RDWR); assert(fd>=0 && !flock(fd,LOCK_EX));
  assert(write_drawing(&book,0,&row)); close(fd);
  assert(read_plans(&other) && !other.book.slots[0].form.n);
  snprintf(path,sizeof path,"%s/%s",basepath,planFiles[book.source]);
  assert(!truncate(path,6));
  assert(read_plans(&other) && other.recovered && !memcmp(&other.book,&stale.book,sizeof other.book));
  assert(write_drawing(&book,4,&row) && write_drawing(&stale,1,&row));
  assert(!write_drawing(&other,3,&row) && !other.recovered && read_plans(&book));
  assert(!memcmp(&book.book,&other.book,sizeof book.book));
  Portfolio bad=book.book;
  bad.slots[2].form.blocks[0]=ROOT<<9;
  bad.sum=book_digest(&bad);
  assert(!valid_book(&bad));
  bad=book.book;
  memset(bad.slots[1].name,'Q',ISLE_NAME);
  bad.sum=book_digest(&bad);
  assert(!valid_book(&bad));
  assert(!unlink(path) && !symlink("plans.lock",path));
  assert(!read_plans(&other) && write_drawing(&book,0,&row));
  assert(!unlink(path));
  for(int j=0;j<2;j++) assert(profile_write(planFiles[j],&bad,sizeof bad));
  assert(!read_plans(&book) && write_drawing(&book,0,&row));
  puts("PASS 16 drawings, stale and locked views, removal, power-loss fallback, repair, bad names, forbidden blocks and symlink safety");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  strcpy(basepath,argv[1]); textures(); front();
  integrity(); custom_yards(); contracts(); obstacles(); library(); lens_tests();
  strcat(basepath,"/cross"); assert(!mkdir(basepath,0700)); cross_world();
}
