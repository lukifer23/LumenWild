// Exercise compact -> wide copies through the launcher without generating
// any test artifacts in a real profile. Also validate the terrain on disk.
#define main lumenwild_entry
#include "main.c"
#undef main
static U home[HOME_SIDE*HOME_SIDE*H];
static void photo(const char *name) { paint(); grab(basepath,name); assert(!done); }
static void intact(void) {
  for (int y=0;y<H;y++) for (int z=0;z<128;z++)
    assert(!memcmp(world+idx(0,y,z),home+(y*128+z)*128,128));
}
static void test_generation(void) {
  for(int i=1;i<=GEOLOGIES;i++) {
    D seed=4017+3472*i;
    int rules=(i-1)*3;
    D last=0;
    for(int pass=0;pass<2;pass++) {
      generate(seed,0);
      assert(W==128);
      memcpy(home,world,sizeof home);
      assert(expand_world(i,rules) && valid(&s));
      assert(!expand_world(i,rules) && W==256 && !blocked(self()->pos));
      intact();
      D h=digest(world,SZ);
      if (pass) assert(last==h);
      last=h;
      for(int n=0;n<3;n++) {
        for(int d=10;d<=60;d++) {
          int x=shore_x(n,64,d),z=shore_z(n,64,d);
          assert(shore_id(x,z)==n && shore_u(n,x,z)==64 && shore_d(n,x,z)==d);
          int y=16+(d>=18)+(d>=25)+(d>=36)+(d>=47);
          assert(!blocked(v(x+.5f,y+.01f,z+.5f)) && solid(at(x,y-1,z)));
        }
        assert(at(shore_x(n,64,64),21,shore_z(n,64,64))==LIGHTHOUSE);
      }
      assert(solar_tick()==1100/day_scale());
      s.tick=(rain_start()+380)*day_scale();
      assert(showers()==!(rules&FAIR_SKIES) && storm()==showers());
      s.tick=DAY*day_scale()-2;
      step(); assert(!s.days);
      step(); assert(s.days==1);
    }
  }
  puts("PASS six reproducible archipelagos, every home block, 18 roads, day and storm rules");
}
static void test_copy(void) {
  front();
  new_mode(1);
  assert(!s.far.layout && W==128);
  int k=idx(127,42,127);
  put(127,42,127,ROSE);
  self()->aim=k;
  s.p[2].inv[LAMP]=43;
  s.anglers[2].cell=idx(101,14,91);
  s.anglers[2].fish=8;
  s.vault[JADE]=72;
  set_pin(&s,2,128*128);
  s.lastFall[2]=(FallSite){127,41,127,FALL};
  s.pinX=126; s.pinZ=127;
  memcpy(home,world,sizeof home);
  dirty=true;
  assert(savegame());
  leave_island();
  button(0); assert(page==CREATE && occupied==PRIMARY && slot==1);
  D sum=preview_sum,live=digest(world,SZ);
  button(2);assert(page==COPY_SLOT && destination==2);
  button(2);assert(page==MAP_SETUP);
  button(14);button(1);assert(page==COPY_SLOT && !copyLayout);
  button(2);button(14);button(2);
  int choice=copyLayout;
  assert(choice && empty_slot(basepath,2));
  photo("expand");
  button(0);
  assert(page==CREATE && slot==2 && occupied==PRIMARY && info.far.layout==choice && cur==3);
  assert(W==128 && live==digest(world,SZ));
  assert(copy_slot_as(basepath,1,2,PRIMARY,sum,choice));
  assert(copy_slot_as(basepath,1,3,PRIMARY,sum+1,choice) && empty_slot(basepath,3));
  assert(copy_slot_as(basepath,2,3,PRIMARY,preview_sum,choice) && empty_slot(basepath,3));
  photo("saved-wide");
  button(0);
  assert(page==PLAY && W==256 && s.far.layout==choice);
  intact();
  assert(self()->aim==idx(127,42,127) && world[self()->aim]==ROSE);
  assert(s.anglers[2].cell==idx(101,14,91) && s.anglers[2].fish==8);
  assert(pin_column(&s,2)==idx(127,0,127)+1 && s.lastFall[2].x==127);
  assert(s.vault[JADE]==72 && s.p[2].inv[LAMP]==43 && s.pinX==126 && s.pinZ==127);
  for (int i=0;i<4;i++) assert(s.parcel[i] && world[s.parcel[i]]==PARCEL);
  button(4);
  photo("atlas");
  button(0);
  assert(marking);
  for(int i=0;i<32;i++) button(10);
  for(int i=0;i<256;i++) button(12);
  assert(markX==255 && markZ==255);
  button(8);
  photo("corner");
  button(0);assert(page==PLAY && pin_column(&s,0)==65536);
  s.lastFall[3]=(FallSite){255,15,255,DROWN};
  s.p[3].pos=v(255.5f,16,255.5f);
  put(255,40,255,JADE);
  dirty=true;
  assert(savegame());
  leave_island();
  button(6);button(0);
  assert(W==256 && page==PLAY && s.far.layout==choice && at(255,40,255)==JADE);
  assert(pin_column(&s,0)==65536 && s.lastFall[3].x==255 && s.p[3].pos.x>255);
  act_tick((Cmd){.op=MARK,.item=65537,.slot=-1});
  assert(pin_column(&s,0)==65536);
  act_tick((Cmd){.op=MARK,.item=0,.slot=-1});
  assert(!pin_column(&s,0));
  leave_island();
  button(0);button(13);
  assert(slot==1 && occupied==PRIMARY && preview_sum==sum && !info.far.layout);
  button(3);photo("library-home");button(12);photo("library-wide");
  assert(W==128);
  button(1); assert(page==CREATE);
  choose_row(entries()-1);
  assert(page==PLAY && W==128 && !s.far.layout);
  intact();
  leave_island();
  puts("PASS copy through launcher, original checksum, mixed library, crew, vault, parcels, pins and corner at 255/255");
}
static void test_page_copy(void) {
  int slot=80;
  assert(openworld(basepath,slot,1,8928)==0 && expand_world(3,0) && savegame());
  assert(begin_autosave() && !writer.stagedBytes);
  // A new edit to this page while the thread is running must apply to
  // the following write, never to the in-flight checkpoint.
  int a=idx(244,44,245),b=idx(4,47,15);
  nc=0;
  assert(change(a,BOARD));
  assert(finish_write(true)>0 && dirty);
  State before;
  assert(loadfile(savefile,&before)==1 && work[a]==AIR);
  assert(begin_autosave() && writer.stagedBytes==SAVE_PAGE);
  assert(change(a,ROSE) && change(b,LOG));
  assert(finish_write(true)>0);
  assert(loadfile(savefile,&before)==1 && work[a]==BOARD && work[b]==AIR);
  assert(begin_autosave() && writer.stagedBytes==SAVE_PAGE*2 && finish_write(true)>0);
  assert(loadfile(savefile,&before)==1 && !memcmp(world,work,SZ));
  assert(openworld(basepath,slot,1,0)==1 && at(244,44,245)==ROSE && at(4,47,15)==LOG);
  assert(begin_autosave() && !writer.stagedBytes && finish_write(true)>0);
  closeworld();
  puts("PASS sparse page copying, concurrent edits, in-flight and next checkpoint isolated");
}
static void test_rules(void) {
  seed=7193;
  button(10);
  assert(page==CREATE && newLayout && !occupied);
  photo("select");
  button(2);assert(page==MAP_SETUP);
  for(int i=0;i<4;i++) {button(12);button(14);}
  assert(draftRules==WORLD_RULES);
  photo("rules");
  button(2);choose_row(entries()-1);
  assert(W==256 && s.far.rules==WORLD_RULES && self()->inv[PICK]);
  for(int i=0;i<N;i++) assert(s.p[i].inv[BOARD]==64 && s.p[i].inv[LAMP]==15);
  leave_island();
  button(6);button(0);assert(s.far.rules==WORLD_RULES && self()->inv[LAMP]==15);
  leave_island();
  puts("PASS new-world setup, crew supplies exactly once and saved rules");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();
  test_generation();
  test_copy();
  test_rules();
  test_page_copy();
}
