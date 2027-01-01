// Rebuild historic maps without using a saved profile. The reference land
// checksums come from unmodified generators at the six revisions below.
#define main lumen_entry
#include "main.c"
#undef main
#include "classicfixture.h"

static void original_layouts(void) {
  // f1c86b9, 6cacbb0, bf66091, 25c9af8, e7ec81f and 626a15e.
  static const D seeds[]={1702,17,78920};
  static const D features[]={0,1,3,7,15,15};
  static const D reference[][6]={
    {0x4892341b,0x341375aa,0x7bb57e3f,0x16d8b287,0x043a158e,0x47c302ed},
    {0xab914464,0x2ab065cd,0xb12f2960,0x4ba7a2ec,0x0c3ac07c,0x14201691},
    {0x0f08c69b,0xc8989869,0x4609da78,0x58c84647,0xe102e2f3,0x1a243db7}
  };
  for(int n=0;n<LEN(seeds);n++) for(int v=0;v<LEN(features);v++) {
    fixture_world(seeds[n],features[v],v==5,v==5);
    D sum=digest(world,SZ);
    if(sum!=reference[n][v]) printf("Historic terrain %u generation %d got %08x\n",seeds[n],v,sum);
    assert(sum==reference[n][v]);
    assert(classic_roads(world,W)==(v==5));
    D want=available_trails(&s);
    assert(want==(ALL_TRAILS^features[v]));
    State t=s;
    memcpy(work,world,SZ);
    assert(!restore_trails(&t,work,want,NULL) && valid(&t) && t.trails==want);
    assert(!available_trails(&t) && home_projects(&t)==ALL_TRAILS && terrain_style(&t)==VALE);
    assert(t.seed==s.seed && t.rng==s.rng && t.tick==s.tick && !memcmp(t.p,s.p,sizeof s.p));
    assert(!restore_line(&t,work) && valid(&t) && valid_line_blocks(&t,work));
    assert(!memcmp(t.p,s.p,sizeof s.p) && digest(world,SZ)==sum);
  }
  puts("PASS 18 reference islands from six historical generators and their new railway copies");
}
static void prove_routes(int runs) {
  for(int pass=0;pass<runs;pass++) {
    D seed=pass==0 ? 1702 : hash(pass)%1000000;
    int stage=pass%6,features=(int[]){0,1,3,7,15,15}[stage];
    fixture_world(seed,features,stage==5,stage==5);
    if(pass&1) assert(expand_world_kind(1+pass%GEOLOGIES,0,true,false));
    State t=s;
    memcpy(work,world,SZ);
    assert(!restore_trails(&t,work,available_trails(&s),NULL) && valid(&t));
    assert(!restore_line(&t,work) && valid_line_blocks(&t,work));
    int n=checkpoint_bytes(packet,&t,work);
    Head h;memcpy(&h,packet,sizeof h);
    assert(h.magic==TRAIL_MAGIC && decode(packet+16,n-16,NULL,h.magic));
    assert(terrain_style(&s)==VALE && valid(&s));
    for(int i=0;i<4;i++) {
      if(i) act_tick((Cmd){.slot=0,.op=RECALL});
      assert(locked_court(i));
      visit_shrine(i);
      assert(boon(i) && s.seals==i+1 && !blocked(self()->pos));
      act_tick((Cmd){.slot=0,.op=RECALL});
      int k=s.parcel[i],x=k%W,z=k/W%W;
      assert(world[k]==PARCEL);
      follow_road(i,z);
      walk_to(x+.5f+(x<64 ? 2 : -2),z+.5f);
      await_ground();
      assert(look_at(center_of(k)).k==k);
      act_tick((Cmd){.slot=0,.bits=USE});
      assert(parcel_count()==i+1 && world[k]==LAMP);
    }
    assert(valid(&s) && s.seals==4);
  }
  printf("PASS %d classic worlds, %d earned seals and %d parcels with existing parties on both widths\n",
         runs,runs*4,runs*4);
}

static U reference_home[HOME_CELLS];
static void choices(void) {
  // Later copies may bring back a second activity. The order must not
  // change the terrain, duplicate loot or enable the modern forest.
  fixture_world(945,0,false,false);
  s.p[2].inv[JADE]=21;
  s.p[1].inv[BOARD]=73;
  s.vault[GLASS]=44;
  s.herd[1]=(Bond){.order=STAYING,.name="SAGE",.finds=8};
  put(107,42,114,WOOL);
  put(21,33,71,BOARD);
  s.crit[1].pos=v(65.5f,18,68.5f);
  assert(valid(&s));
  State old=s,t=s;
  memcpy(work,world,SZ);
  assert(!restore_trails(&t,work,ALL_TRAILS,NULL));
  memcpy(reference_home,work,HOME_CELLS);
  D original=digest(world,SZ);
  int count=0;
  for(D first=1;first<=ALL_TRAILS;first++) {
    t=s;memcpy(work,world,SZ);
    assert(!restore_trails(&t,work,first,NULL) && valid(&t) && t.trails==first);
    D next=available_trails(&t);
    assert(next==(ALL_TRAILS^first) && restore_trails(&t,work,first,NULL));
    if(next) assert(!restore_trails(&t,work,next,NULL));
    assert(valid(&t) && t.trails==ALL_TRAILS && !memcmp(work,reference_home,HOME_CELLS));
    assert(!memcmp(t.p,old.p,sizeof old.p) && !memcmp(t.vault,old.vault,sizeof old.vault));
    assert(!memcmp(t.herd,old.herd,sizeof old.herd) && !memcmp(t.crit+1,old.crit+1,sizeof *t.crit));
    count++;
  }
  assert(!memcmp(&s,&old,sizeof s) && digest(world,SZ)==original);
  assert(!restore_line(&t,work) && valid_line_blocks(&t,work));
  assert(restore_trails(&t,work,1u<<5,NULL) && restore_trails(&t,work,0,NULL));
  assert(!available_trails(&t));
  State bad=t;bad.trails|=32;assert(!valid(&bad));
  bad=t;bad.lagoon=0;assert(!valid(&bad));
  bad=t;bad.crit[8].kind=1;assert(!valid(&bad));
  bad=t;bad.crit[EAST_MOTH].kind=1;assert(!valid(&bad));
  bad=t;bad.crit[FERN].hp=3;assert(!valid(&bad));
  bad=t;bad.court[2]=0;assert(!valid(&bad));
  bad=t;bad.parcel[3]=0;assert(!valid(&bad));
  generate_world(1702,1,true);
  assert(!available_trails(&s) && restore_trails(&s,world,ADD_COURTS,NULL));
  printf("PASS %d optional project combinations, second copies, tamper checks and a named friend\n",count);
}
static void blocked_project(State old,D project) {
  assert(valid(&old));
  memcpy(work,world,SZ);
  TrailSurvey report={0};
  const char *why=restore_trails(&old,work,project,&report);
  assert(why && report.blocked==project);
}
static void protection(void) {
  for(int wide=0;wide<=1;wide++) {
    fixture_world(803,0,false,false);
    if(wide) assert(expand_world(6,0));
    D original=digest(world,SZ);
    State old=s;
    int k=idx(64,17,72);
    assert(world[k]!=BOARD);
    U was=world[k];
    world[k]=GLASS;blocked_project(s,ADD_LAGOON);
    world[k]=was;
    // A player harvest can leave air exactly where a future lamp,
    // floor or branch would go. It deserves the same protection.
    k=idx(43,17,64);
    assert(world[k] && world[k]!=TILES);
    was=world[k];world[k]=AIR;blocked_project(s,ADD_TOWNS);world[k]=was;
    // Empty space at eye height inside a future cottage matters even
    // where the natural map and the new empty room are both air.
    k=idx(39,19,60);was=world[k];world[k]=SHELF;
    blocked_project(s,ADD_TOWNS);world[k]=was;
    old.p[2].pos=v(64.5f,17,72.5f);old.p[2].active=0;
    blocked_project(old,ADD_LAGOON);
    old.p[2].active=1;blocked_project(old,ADD_LAGOON);
    old=s;old.p[3].homeX=64;old.p[3].homeY=18;old.p[3].homeZ=72;
    blocked_project(old,ADD_LAGOON);
    old=s;old.p[1].pos=v(64.5f,18,61.5f);blocked_project(old,ADD_TOWNS);
    old=s;old.herd[FERN]=(Bond){.name="PINTO",.order=STAYING};
    blocked_project(old,ADD_GROVE);
    old=s;old.herd[WEST_MOTH]=(Bond){.name="CLOVE",.order=STAYING};
    blocked_project(old,ADD_ROOSTS);
    old=s;old.herd[0]=(Bond){.name="DAWN",.order=STAYING};
    old.crit[0].pos=v(43.5f,17,64.5f);
    blocked_project(old,ADD_TOWNS);
    old=s;old.herd[0]=(Bond){.name="SALT",.order=STAYING,.home=paw_tile(43,18,64)};
    blocked_project(old,ADD_TOWNS);
    old=s;old.mode=0;old.tick=DAY*3/4;old.crit[12].pos=v(43.5f,17,64.5f);
    blocked_project(old,ADD_TOWNS);
    old.tick=1100;memcpy(work,world,SZ);
    assert(!restore_trails(&old,work,ADD_TOWNS,NULL));
    assert(dist(old.crit[12].pos,v(43.5f,17,64.5f))>.9f && valid(&old));
    assert(digest(world,SZ)==original);
  }
  puts("PASS construction, mined air, active and offline crew, homes, pets and nearby night wisps protected");
}
static void progress(void) {
  fixture_world(1714,ADD_TOWNS|ADD_ROOSTS|ADD_LAGOON|ADD_GROVE,false,false);
  put(px[FROST],33,56,BOARD);
  assert(!classic_roads(world,W));
  blocked_project(s,ADD_COURTS);
  puts("PASS a lone plank on the old road alignment is protected as a build");
  fixture_world(1714,ADD_TOWNS|ADD_ROOSTS|ADD_LAGOON|ADD_GROVE,true,true);
  s.trust[0]=4;s.trust[1]=2;
  s.crit[EAST_MOTH].hp=4;
  s.crit[FERN].hp=FOUND_ORE;
  s.crit[FERN].pos.z=dig_stop;
  s.seals=2;
  // Keep one old lamp and a player-built cover at the other shrine.
  put(px[ECHO],ground[px[ECHO]+pz[ECHO]*W],pz[ECHO],LAMP);
  put(px[PEARL],ground[px[PEARL]+pz[PEARL]*W],pz[PEARL],GLASS);
  put(68,FLOOR_Y,FORK_Z-2,AIR);
  put(40,18,66,READY);
  put(54,GROVE_Y,DIG_Z,AIR);
  put(px[0],21,56,WOOL);
  assert(expand_world_kind(2,0,true,false));
  put(241,44,174,JADE);
  s.p[1].inv[WOOL]=17;
  s.p[2].pos=v(247.5f,30,167.5f);
  s.p[3].pos=v(238.5f,31,185.5f);
  set_pin(&s,2,W*W);
  State t=s;
  memcpy(work,world,SZ);
  assert(valid(&t) && !restore_trails(&t,work,ADD_COURTS,NULL));
  assert(!memcmp(t.p,s.p,sizeof s.p) && t.trust[0]==4 && t.trust[1]==2);
  assert(t.crit[FERN].hp==FOUND_ORE && t.crit[EAST_MOTH].hp==4);
  assert(!memcmp(&t.far,&s.far,sizeof s.far) && t.seals==2 && pin_column(&t,2)==W*W);
  int n=checkpoint_bytes(packet,&t,work);
  assert(decode(packet+16,n-16,NULL,TRAIL_MAGIC));
  assert(bells_lit(ECHO)==3 && bells_lit(PEARL)==1 && boon(ECHO) && boon(PEARL));
  assert(locked_court(FROST) && locked_court(WEIR));
  assert(world[court_cell(ECHO,0,0,0)]==LAMP && world[court_cell(PEARL,0,0,0)]==GLASS);
  assert(at(241,44,174)==JADE && at(px[0],21,56)==WOOL && at(40,18,66)==READY);
  assert(at(68,FLOOR_Y,FORK_Z-2)==AIR && at(54,GROVE_Y,DIG_Z)==AIR);
  puts("PASS old seal rewards, village progress, companions, depleted ore, road edits and far shores retained");
}
static void classic_photo(const char *name) {
  paint();
  grab(basepath,name);
  assert(!done);
}
static void saved_generations(void) {
  static const int expected[]={2008,2016,2084,2196,2260,2388,2488,2500,2516,2704,
                               2848,3088,3220,3272,3276,3280,3328,3616,3696,4004,4080,4416,4564,4752,4764,4840,5276};
  _Static_assert(LEN(expected)==LEN(save_formats),"check every saved prefix");
  const char *tags="456789ABCDEFGHIJKLMNOPQRSTU";
  for(int i=0;i<LEN(expected);i++) {
    D magic=((D)tags[i]<<24)|0x004e574cU;
    assert(magic==save_formats[i].magic && state_size(magic)==expected[i]);
    fixture_world(4600+i,i<2 ? 0 : 7,false,false);
    if(magic==LAND_MAGIC) raise_world(4600+i,1,false,MIREFEN);
    if(magic>=TRAIL_MAGIC && magic!=LAND_MAGIC) {
      State t=s;
      memcpy(work,world,SZ);
      assert(!restore_trails(&t,work,ADD_COURTS,NULL));
      s=t;memcpy(world,work,SZ);refresh_sky();
    }
    if(magic>=BRACE_MAGIC) s.brace[0].worn=1;
    if(magic==RUN_MAGIC) s.runs.built=1;
    if(magic>=REEF_MAGIC) { assert(settle_cove(0));s.reef.home=1;s.reef.site[0][0]=0; }
    if(magic>=POST_MAGIC) {
      put(66,24,70,BOARD);put(66,25,70,BOARD);put(66,26,70,LAMP);
      s.posts[11]=(TrailPost){paw_tile(66,24,70),3,"OLD QUAY",7,8,4,2};
    }
    if(magic>=LODGE_MAGIC) s.guests[1]=(Lodger){.orders=2,.revision=4};
    if(magic>=SONG_MAGIC) {
      s.songs[PLANK_SONG]=(Song){.revision=1,.pages=2,.speed=2};
      set_pitch(s.songs+PLANK_SONG,REED_LEAD,31,7);
    }
    if(magic>=LIGHT_MAGIC) { s.lightworks=HAS_LIGHTWORKS;put(73,20,69,BEND_S); }
    if(magic>=MOON_MAGIC) assert(expand_world(1,0));
    if(magic>=DARK_MAGIC) {
      s.wild.rules=DARK_READY|DARK_WILDS;s.wild.trophy[3][2]=8;s.wild.breed[16]=SPITTER;
      s.wild.glob[2]=(Glob){v(60,20,60),v(.1f,0,0),33,17,0,0};
    }
    if(magic==MAGIC) { install_underway(&s,world);s.under.wins[1]=4;s.under.gear[1]=5;s.under.best=900;s.under.rest=3; }
    s.p[1].inv[ICE]=31;
    s.vault[WOOL]=55;
    D sum=fixture_file(i+30,PRIMARY,magic),before=digest(world,SZ);
    char path[680];
    snprintf(path,sizeof path,"%s/isle%d.lw",basepath,i+30);
    State preview;
    memset(&preview,0xcd,sizeof preview);
    assert(loadfile(path,&preview)==1 && !memcmp(&preview,&s,sizeof s));
    Head header;memcpy(&header,packet,sizeof header);
    assert(header.magic==magic && header.sum==sum && before==digest(work,SZ));
    assert(!decode(packet+16,expected[i],&preview,magic));
    assert(!decode(packet+16,header.len,&preview,magic^1u));
    assert(!decode(packet+16,header.len-1,&preview,magic));
  }
  assert(!save_format(0x3a4e574cU) && !save_format(MAGIC+0x01000000u));
  puts("PASS saved formats 4 through 29, exact field lengths, missing terrain, broken pairs and unknown tags");
}
static void controller_copy(void) {
  fixture_world(1702,0,false,false);
  put(64,18,71,GLASS);
  s.p[1].inv[STAR]=20;
  s.vault[ROSE]=43;
  D original=fixture_file(1,PRIMARY,PREVIOUS_MAGIC);
  front();slot=1;button(0);
  assert(page==CREATE && occupied==PRIMARY && preview_sum==original);
  classic_photo("original");
  button(2);
  assert(page==COPY_SLOT && destination==2 && !copyLine && !copyTrails && !copyLayout);
  assert(copy_projects(basepath,1,2,PRIMARY,original,0,false,ALL_TRAILS));
  assert(empty_slot(basepath,2));
  // Keep the live title island untouched through both the preview and
  // the final decompression of the new, much larger destination.
  State live=s;
  D terrain=digest(world,SZ),sky=skyRevision,revision=terrainRevision;
  button(4);
  assert(page==NEW_TRAILS && !renewal.shown && renewal.survey.blocked==ADD_LAGOON);
  classic_photo("review");
  button(0);assert(renewal.shown==ADD_TOWNS);
  button(12);button(14);assert(renewal.shown==(ADD_TOWNS|ADD_ROOSTS));
  button(12);button(0);assert(!(renewal.shown&ADD_LAGOON));
  classic_photo("protected-pier");
  button(1);
  assert(page==COPY_SLOT && !copyTrails && empty_slot(basepath,2));
  button(4);button(2);button(11);button(11);
  assert(page==NEW_TRAILS && cur==4 && renewal.shown==(ALL_TRAILS^ADD_LAGOON));
  classic_photo("four-roads");
  button(6);button(3);assert(page==COPY_SLOT && copyLine);
  button(4);button(12);button(13);button(6);
  assert(!copyLine && !(copyTrails&ADD_ROOSTS));
  button(4);button(2);button(11);button(0);
  assert(page==COPY_SLOT && copyTrails==(ALL_TRAILS^ADD_LAGOON));
  button(3);button(2);assert(page==MAP_SETUP);
  button(2);assert(copyLayout>0 && page==COPY_SLOT && copyLine);
  classic_photo("add-line");
  int fd=copy_lock(basepath,1);assert(fd>=0);
  button(0);assert(page==COPY_SLOT && notice[0] && empty_slot(basepath,2));
  close(fd);
  button(0);
  assert(page==CREATE && slot==2 && info.far.layout && info.cloud.site[0] && has_line(&info));
  assert(W==HOME_SIDE && digest(world,SZ)==terrain && !memcmp(&live,&s,sizeof live));
  assert(sky==skyRevision && revision==terrainRevision);
  classic_photo("independent-copy");
  button(0);
  assert(page==PLAY && W==256 && s.hollow.built && committedHeader.magic==MOON_MAGIC && !movedOnLoad);
  assert(s.trails==(ALL_TRAILS^ADD_LAGOON) && !s.lagoon && at(64,18,71)==GLASS);
  assert(s.p[1].inv[STAR]==20 && s.vault[ROSE]==43 && s.court[3] && has_line(&s));
  assert(terrain_style(&s)==VALE && valid_tanks(&s,world) && valid_line_blocks(&s,world));
  visit_shrine(FROST);
  assert(s.seals==1 && !crew_copy(3));
  assert(savegame() && openworld(basepath,2,1,0)==1 && !badmain && !movedOnLoad);
  assert(boon(FROST) && s.seals==1 && s.vault[ROSE]==43 && at(64,18,71)==GLASS);
  closeworld();
  assert(openworld(basepath,3,1,0)==1 && s.seals==1 && boon(FROST));
  closeworld();
  assert(openworld(basepath,1,1,0)==1 && !s.seals && !s.trails && !s.court[0]);
  assert(committedHeader.magic==PREVIOUS_MAGIC && committedHeader.sum==original && at(64,18,71)==GLASS);
  closeworld();
  puts("PASS Select to inspect, protect an old pier, cancel, add four sites, rail, expand, play and reopen");
}
static void versions(void) {
  fixture_world(17,7,false,false);
  D sum=fixture_file(8,PENDING,ISLAND_MAGIC);
  assert(!copy_projects(basepath,8,9,PENDING,sum,0,false,ADD_COURTS));
  assert(openworld(basepath,9,1,1)==1 && s.trails==ADD_COURTS && s.lagoon);
  closeworld();
  sum=fixture_file(11,BACKUP,MAGIC);
  front();slot=11;button(0);button(2);
  assert(page==COPY_SLOT && occupied==BACKUP && preview_sum==sum);
  button(4);button(2);button(6);
  assert(page==COPY_SLOT && copyTrails==ADD_GROVE);
  int to=destination;
  fixture_world(18,7,false,false);
  D other=fixture_file(11,BACKUP,ISLAND_MAGIC);assert(other!=sum);
  button(0);assert(page==COPY_SLOT && strstr(notice,"SOURCE CHANGED") && empty_slot(basepath,to));
  button(4);assert(page==COPY_SLOT && strstr(notice,"SOURCE CHANGED") && empty_slot(basepath,to));
  button(1);button(2);button(4);button(2);button(6);button(0);
  assert(page==CREATE && slot==to && info.seed==18 && info.trails==(ADD_GROVE|ADD_COURTS));
  slot=11;openpage(CREATE);assert(occupied==BACKUP && preview_sum==other);
  button(2);assert(!copyTrails && !copyLine && !copyLayout);button(0);
  assert(page==CREATE && occupied==PRIMARY && preview_sum==other && !info.trails);
  assert(openworld(basepath,slot,1,1)==1 && committedHeader.magic==ISLAND_MAGIC);
  closeworld();
  puts("PASS pending and backup sources, stale review rejected, ordinary copy preserves original file format");
}
int main(int argc,char **argv) {
  assert((argc==2 || argc==3) && !mkdir(argv[1],0700));
  for(int i=0;i<N;i++) peers[i].fd=-1;
  strcpy(basepath,argv[1]);
  textures();
  front();
  original_layouts();
  choices();
  protection();
  progress();
  saved_generations();
  controller_copy();
  versions();
  prove_routes(argc==3 ? atoi(argv[2]) : 6);
  return 0;
}
