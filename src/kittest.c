// Compare bulk preparation with ordinary craft operations, including all
// intermediate items, stack remainders, shared stock and score.
#define main lumenwild_entry
#include "main.c"
#undef main
static void kit_bench(void) {
  generate_world(1701,1,true);
  for(int x=61;x<68;x++) for(int z=61;z<68;z++)
    for(int y=29;y<H;y++) put(x,y,z,y==29 ? ROCK : AIR);
  put(65,30,64,OVEN);
  put(63,30,64,CHEST);
  self()->pos=v(64.5f,30.01f,64.5f);
  self()->ground=1;
  refresh_sky();nc=0;
}
static void all_plans(void) {
  s.trust[0]=3;s.seals=3;s.favors=15;
  for(int i=0;i<LODGERS;i++) s.guests[i].orders=HOME_ORDERS;
  memset(s.book.best,1,sizeof s.book.best);
  s.deeds[0]=goals[0];s.deeds[2]=s.deeds[4]=1;
  s.parcel[0]=0;s.herd[0].finds=1;s.won=1;
  s.raid.ready=s.raid.held=1;
  for(int i=0;i<PLAN_COUNT;i++) assert(unlocked(i));
}
static Cmd kit_order(Kit k,const Bill *b) {
  return (Cmd){.op=PREPARE_KIT,.item=kit_id(k),.surface=kit_receipt(k,b),.slot=-1};
}
static void replay_kit(Player *p,Kit k,const Bill *cost) {
  int left[LEN(recipes)],vault[ITEMS],runs=cost->crafts;
  Player before=*p;
  memcpy(left,cost->batches,sizeof left);
  memcpy(vault,s.vault,sizeof vault);
  for(int t=1;t<ITEMS;t++) {
    assert(cost->take[t]>=0 && cost->take[t]<=s.vault[t]);
    if(cost->take[t]) {
      assert((k.options&FROM_VAULT) && p->inv[t]+cost->take[t]+cost->made[t]==cost->need[t]);
      p->inv[t]+=cost->take[t];
      s.vault[t]-=cost->take[t];
    }
  }
  // Replay in any executable order without using the list expansion.
  while(runs) {
    int n=runs;
    for(int i=0;i<LEN(recipes);i++) if(left[i] && craft_batches(p,i,true)) {
      int old=p->score;
      command(p,CRAFT,i);
      assert(p->score==old+5);
      left[i]--;runs--;
    }
    assert(runs<n);
  }
  Player expected=*p;
  *p=before;
  memcpy(s.vault,vault,sizeof vault);
  Cmd c=kit_order(k,cost);
  bool changed=cost->crafts || cost->pulls;
  assert(prepare_kit(p,c)==changed);
  assert(!memcmp(expected.inv,p->inv,sizeof p->inv) && expected.score==p->score);
  for(int t=1;t<ITEMS;t++) {
    assert(vault[t]-s.vault[t]==cost->take[t] && p->inv[t]>=cost->direct[t]);
    assert(p->inv[t]<=999);
  }
  int score=p->score;
  assert(!prepare_kit(p,c) && score==p->score);
}
static void full_catalog(void) {
  kit_bench();all_plans();
  Player *p=self();
  int total=0,fire=0,pull=0,peak=0;
  for(int a=0;a<PLAN_COUNT;a++) for(int t=1;t<ITEMS;t++) {
    Kit k={a,t,1,0};
    if(!valid_kit(k)) continue;
    Blueprint plan=layout(a,t);
    for(int x=0;x<16;x++) for(int count=1;count<=KIT_MAX;count++) {
      k.options=x;k.count=count;
      Kit back=kit_from(kit_id(k));
      assert(valid_kit(k) && !memcmp(&k,&back,sizeof k));
      p->score=0;
      for(int i=1;i<ITEMS;i++) {
        D seed=hash(kit_id(k)+i);
        p->inv[i]=count==1 ? 0 : seed%9;
        s.vault[i]=(seed>>8)%14;
      }
      Bill b=kit_bill(p,k,NULL);
      int missing=0;
      for(int i=1;i<ITEMS;i++) {
        assert(b.direct[i]==plan.cost[i]*count);
        assert(!b.lack[i] || kit_recipe(k,i)<0);
        p->inv[i]+=b.lack[i];
        missing+=b.lack[i];
        peak=max(peak,b.need[i]);
      }
      assert(b.missing==missing && !!b.first==!!b.missing);
      Bill exact=kit_bill(p,k,NULL);
      assert(!exact.overflow && !exact.missing && !memcmp(b.batches,exact.batches,sizeof b.batches));
      replay_kit(p,k,&exact);
      total++;fire+=exact.kiln;pull+=!!exact.pulls;
    }
  }
  printf("PASS %d build lists over %d plans and 1 to %d copies, %d oven and %d vault cases, peak need %d, identical to individual crafts\n",total,PLAN_COUNT,KIT_MAX,fire,pull,peak);
}
static void equip_catalog(void) {
  int selected=0;
  for(int creative=0;creative<2;creative++) {
    front();generate_world(1701,creative ? 2 : 1,true);all_plans();
    Player *p=self();
    for(int i=0;i<PLAN_COUNT;i++) for(int t=1;t<ITEMS;t++) {
      Kit k={i,t,1,0};
      if(!valid_kit(k)) continue;
      if(!creative) {
        memset(p->inv,0,sizeof p->inv);
        Bill b=kit_bill(p,k,NULL);
        for(int j=1;j<ITEMS;j++) p->inv[j]=b.direct[j];
      }
      Player before=*p;
      openpage(PLANS);cur=i;previewTurns=3;planItem=t;
      button(7);assert(kitDesk.open && kitDesk.shown.kit.material==t);
      button(0);
      assert(!kitDesk.open && page==PLAY && pattern==i && p->belt[p->slot]==t);
      assert(!memcmp(p->inv,before.inv,sizeof p->inv) && buildTurns==(i==SINGLE ? 0 : 3));
      selected++;
    }
  }
  printf("PASS %d plan and material combinations equipped with exact supplies or Creative, no charges before placement\n",selected);
}
static void pin_guards(void) {
  front();slot=7;
  assert(!open_snapshot(basepath,slot,1,1701,0,0,true));
  openpage(PLANS);cur=BRIDGE;previewTurns=2;button(7);button(3);
  assert(remember_route() && savegame());
  SavedList stored;
  char leaf[32];
  assert(list_file(leaf,&stored)==READABLE);
  Player original=*self();
  for(int i=0;i<9;i++) {
    SavedList f=stored;
    if(i==0) f.turns=4;
    if(i==1) f.seed++;
    if(i==2) f.mode=2;
    if(i==3) f.id|=1u<<20;
    if(i==4) f.drawing=1;
    if(i==5) f.geometry=23;
    if(i==6) f.id=kit_id((Kit){INN,BOARD,1,0});
    f.sum=list_digest(&f);
    if(i==7) f.sum++;
    assert(profile_write(leaf,&f,i==8 ? sizeof f-1 : sizeof f));
    restore_route(false);assert(!has_pin());
  }
  assert(profile_write(leaf,&stored,sizeof stored));
  restore_route(false);assert(showing_pin() && kitPin.turns==2);
  SavedList future=stored;
  future.version+=1u<<24;
  assert(profile_write(leaf,&future,sizeof future) && !remember_route());
  restore_route(false);assert(!has_pin());
  assert(profile_read(leaf,&stored,sizeof stored) && stored.version==future.version);
  assert(!memcmp(&original,self(),sizeof original) && savegame());
  closeworld();front();
  puts("PASS damaged, foreign, locked and truncated list pins ignored, newer revision protected, world save intact");
}
static void order_guard(void) {
  kit_bench();Player *p=self();
  memset(p->inv,0,sizeof p->inv);
  memset(s.vault,0,sizeof s.vault);
  Kit k={SKY_CROWN,BOARD,1,FROM_VAULT};
  Bill b=kit_bill(p,k,NULL);
  assert(b.lack[LOG]==12 && b.lack[ROCK]==6 && b.lack[COPPER]==1 && b.lack[WOOL]==2);
  for(int t=1;t<ITEMS;t++) s.vault[t]=b.lack[t];
  b=kit_bill(p,k,NULL);
  assert(b.pulls==21 && !b.missing);
  Cmd c=kit_order(k,&b);
  s.vault[WOOL]--;
  assert(!prepare_kit(p,c) && !p->inv[BOARD] && s.vault[LOG]==12);
  s.vault[WOOL]++;
  p->inv[LAMP]=1;
  assert(!prepare_kit(p,c) && !p->inv[BOARD] && s.vault[LOG]==12);
  p->inv[LAMP]=0;
  put(63,30,64,AIR);
  assert(!prepare_kit(p,c) && !p->inv[BOARD] && s.vault[LOG]==12);
  put(63,30,64,CHEST);
  assert(prepare_kit(p,c) && p->inv[BOARD]==55 && !s.vault[LOG]);
  assert(!prepare_kit(p,c));
  memset(p->inv,0,sizeof p->inv);
  k=(Kit){SINGLE,GLASS,7,FIRE_GLASS|FROM_VAULT};
  p->inv[LOG]=1;p->inv[SAND]=3;s.vault[GLASS]=4;
  b=kit_bill(p,k,NULL);
  assert(!b.take[GLASS] && b.made[GLASS]==9 && b.made[BOARD]==5);
  c=kit_order(k,&b);
  put(65,30,64,BAKING);
  assert(!prepare_kit(p,c) && p->inv[LOG]==1);
  put(65,30,64,OVEN);
  assert(prepare_kit(p,c) && p->inv[GLASS]==9 && p->inv[BOARD]==4 && s.vault[GLASS]==4);
  puts("PASS protected inputs, unchanged shared stock on stale order or moved station, exact rounded leftovers and repeat refusal");
}
static void kit_messages(void) {
  kit_bench();
  Player *p=s.p+1;
  *p=*self();p->pos.x+=.5f;p->active=1;
  Peer peer={.id=1};
  in[1]=(Cmd){.slot=-1};
  p->inv[BOARD]=0;p->inv[LOG]=4;
  Kit k={DECK,BOARD,2,0};
  Bill bill=kit_bill(p,k,NULL);assert(!bill.missing && bill.crafts==4);
  Cmd c=kit_order(k,&bill),drop={.slot=-1},action={.slot=4,.bits=USE|ACT|DIG};
  for(int a=0;a<256;a++) {
    Kit bad=k;
    bad.shape=a;
    if(a>=PLAN_COUNT) assert(!valid_kit(bad));
    bad=k;bad.material=a;
    assert(valid_kit(bad)==construction(a));
    bad=k;bad.options=a;assert(valid_kit(bad)==(a<16));
    bad=k;bad.count=a;assert(valid_kit(bad)==(a>0 && a<=KIT_MAX));
  }
  for(int i=0;i<=(int)sizeof(Cmd);i++) if(i!=QUOTED_CMD) assert(!handle(&peer,2,(U*)&c,i));
  for(int i=0;i<13;i++) {
    Cmd bad=c;
    switch(i) {
      case 0:bad.dx=.1f;break;case 1:bad.dz=.1f;break;
      case 2:bad.yaw=.1f;break;case 3:bad.pit=.1f;break;
      case 4:bad.bits=USE;break;case 5:bad.slot=1;break;
      case 6:bad.item=-1;break;case 7:bad.surface=0;break;
      case 8:bad.item|=1<<20;break;case 9:bad.item|=63;break;
      case 10:bad.item&=~(15<<12);break;case 11:bad.item|=15<<12;break;
      case 12:bad.item|=63<<6;break;
    }
    assert(!handle(&peer,2,(U*)&bad,QUOTED_CMD));
  }
  for(int after=0;after<2;after++) {
    in[1]=(Cmd){.slot=-1};
    if(!after) assert(handle(&peer,2,(U*)&action,BASIC_CMD));
    assert(handle(&peer,2,(U*)&c,QUOTED_CMD));
    if(after) assert(handle(&peer,2,(U*)&action,BASIC_CMD));
    assert(handle(&peer,2,(U*)&drop,BASIC_CMD));
    assert(!memcmp(&in[1],&c,sizeof c));
  }
  assert(prepare_kit(p,in[1]) && p->inv[BOARD]==20 && !p->inv[LOG]);
  assert(!prepare_kit(p,c) && self()->inv[BOARD]==16);
  printf("PASS 36-byte quote, 13 malformed orders, length checks, merged actions, no double payment\n");
}
static void guide_controls(void) {
  front();cur=3;button(0);
  assert(page==HELP && !cur && indexCursor<0);
  button(13);assert(cur==GUIDE_PAGES-1);button(14);
  button(2);assert(indexCursor==0);
  button(13);assert(indexCursor==GUIDE_PAGES-GUIDE_ROWS);
  button(14);assert(indexCursor==0);
  for(int i=0;i<GUIDE_PAGES;i++) {
    const Article *a=contents+i;
    assert(indexCursor==i && a->id>=0 && a->id<GUIDE_PAGES && guide_position(a->id)==i);
    assert(a->art>0 && a->art<MATERIALS && strlen(a->name)<=19 && strlen(a->tip)<=24);
    for(const char *c=a->name;*c;c++) assert(*c==' ' || strchr(alphabet,*c));
    for(const char *c=a->tip;*c;c++) assert(*c==' ' || strchr(alphabet,*c));
    paint();
    button(0);assert(cur==a->id && indexCursor<0);paint();
    button(2);assert(indexCursor==i);button(12);
  }
  assert(!indexCursor);button(1);assert(indexCursor<0 && cur==contents[GUIDE_PAGES-1].id);
  button(1);assert(page==TITLE && cur==3);
  openpage(PAUSED);cur=2;button(0);button(2);button(14);button(14);button(12);button(0);
  assert(page==HELP && cur==30 && indexCursor<0);
  button(1);assert(page==PAUSED && cur==2);
  front();
  printf("PASS index via title and pause, four tabs, all %d topics, readable headings, cancel and resume focus\n",GUIDE_PAGES);
}
static void index_controls(void) {
  front();kit_bench();openpage(PLANS);
  cur=BRIDGE;button(2);key(SDL_SCANCODE_TAB);
  assert(previewTurns==1 && catalogOrigin==BRIDGE);
  button(13);assert(cur==SINGLE);
  int visits=0;
  Player p=*self();
  for(int i=0;i<LEN(planSets);i++) {
    int first=planSets[i].start;
    for(int j=first;j<set_end(i);j++) {
      assert(cur==j && set_of_plan(cur)==i && set_end(i)-first<=8);
      paint();visits++;
      button(7);
      if(unlocked(cur)) {
        assert(kitDesk.open && kitDesk.shown.kit.shape==cur);
        button(1);
      } else assert(!kitDesk.open && notice[0]);
      assert(catalogOrigin==BRIDGE);
      button(12);
    }
    assert(cur==first);
    button(14);
  }
  assert(cur==SINGLE && visits==PLAN_COUNT && !memcmp(p.inv,self()->inv,sizeof p.inv));
  button(1);assert(cur==BRIDGE && previewTurns==1 && catalogOrigin<0);
  button(6);freeze=0;trigger_edge(0);trigger_edge(0);assert(cur==FIRE_PLAN);trigger_edge(0);
  assert(cur==CLOCK_TILE && catalogOrigin==BRIDGE);
  button(11);assert(cur==DECK_TILE);button(0);
  assert(cur==DECK_TILE && catalogOrigin<0 && previewTurns==1);
  openpage(TITLE);
  printf("PASS plan index, %d sets and %d previews, hints and SEL+L1 on every row, cancel, triggers, confirm and rotation\n",LEN(planSets),visits);
}
static void kit_pages(void) {
  front();slot=3;
  assert(!open_snapshot(basepath,slot,1,1701,0,0,true));
  openpage(PLAY);
  Player *p=self();
  openpage(BAG);cur=BOARD-1;filtered=true;
  button(7);assert(page==PLANS && planBack.page==BAG);
  button(8);assert(page==MY_PLANS);
  button(1);assert(page==PLANS && planBack.page==BAG);
  button(1);assert(page==BAG && filtered && cur==BOARD-1);
  openpage(PLANS);cur=SKY_CROWN;
  button(2);assert(previewTurns==1);
  button(3);assert(page==BOOK && planReturn==SKY_CROWN);
  int recipe=cur;
  key(SDL_SCANCODE_F);assert(kitDesk.open && kitDesk.shown.turns==1);
  button(10);button(10);assert(kitDesk.shown.kit.count==3);
  button(3);assert(showing_pin());
  paint();assert(kitDesk.open);
  button(1);assert(!kitDesk.open && page==BOOK && cur==recipe);
  button(1);assert(page==PLANS && cur==SKY_CROWN && previewTurns==1);
  button(7);assert(showing_pin() && kitDesk.shown.kit.count==3);
  button(6);assert(page==PLAY && !kitDesk.open && kitPin.kit.count==3);
  int id=kit_id(kitPin.kit);
  assert(remember_route() && savegame());
  closeworld();front();
  assert(!kitPin.kit.count && openworld(basepath,3,1,0)==1);
  restore_route(false);
  assert(id==kit_id(kitPin.kit) && kitPin.turns==1);
  openpage(VAULT);button(7);assert(showing_pin());
  button(2);assert(!showing_pin() && (kitDesk.shown.kit.options&FROM_VAULT));
  button(9);button(9);assert(kitDesk.shown.kit.count==1);
  Bill bill=kit_bill(p,kitDesk.shown.kit,NULL);
  for(int t=1;t<ITEMS;t++) s.vault[t]=bill.lack[t];
  int x=fl(p->pos.x),z=fl(p->pos.z);
  put(x-2,fl(p->pos.y),z,CHEST);
  button(0);assert(kitDesk.quote);paint();
  button(1);assert(!kitDesk.quote && kitDesk.open && p->inv[BOARD]==16);
  button(0);assert(kitDesk.quote);
  s.vault[ROCK]--;
  paint();button(0);
  assert(!kitDesk.quote && kitDesk.open && p->inv[BOARD]==16);
  s.vault[ROCK]++;
  button(3);button(0);assert(kitDesk.quote && showing_pin());button(0);
  assert(p->inv[BOARD]==56 && p->inv[BLOCK]==8 && s.vault[ROCK]==0);
  button(0);assert(page==PLAY && pattern==SKY_CROWN && buildTurns==1 && !kitPin.kit.count);
  assert(remember_route());restore_route(false);assert(!kitPin.kit.count);
  openpage(PLANS);cur=BRIDGE;
  button(7);assert(kitDesk.open && kitDesk.shown.kit.material==BOARD);
  freeze=0;trigger_edge(1);trigger_edge(1);
  assert(kitDesk.shown.kit.material==GLASS && p->inv[GLASS]==0);
  button(14);assert(kitDesk.shown.kit.options==FIRE_GLASS);
  button(3);assert(showing_pin());
  openpage(BOOK);cur=1;button(2);
  assert(!kitPin.kit.count && pinnedRecipe==1 && !kitDesk.open);
  assert(remember_route());restore_route(false);assert(!kitPin.kit.count && pinnedRecipe==1);
  closeworld();front();
  puts("PASS filtered Pack, Plans, recipe return, rotation, pin and reopen, vault opt-in and stale receipt, absent glass, recipe pin replaces list");
}
static Design filled_box(int a) {
  Design d={.width=5,.height=3,.length=4};
  for(int y=0;y<3;y++) for(int z=0;z<4;z++) for(int x=0;x<5;x++)
    d.blocks[d.n++]=tile_offset(x,y,z)|(a<<9);
  assert(d.n==PLAN_CELLS);return d;
}
static void large_orders(void) {
  kit_bench();
  Kit k={SINGLE,0,KIT_MAX,0};
  Player *p=self();memset(p->inv,0,sizeof p->inv);
  Design d=filled_box(BED);
  Bill b=kit_bill(p,k,&d);
  assert(b.full==WOOL && b.lack[WOOL]==1080 && b.need[BOARD]==2160 && b.lack[LOG]==432);
  assert(strstr(kit_blocked(p,k,&b),"FEWER"));
  p->inv[WOOL]=999;p->inv[LOG]=432;
  s.vault[WOOL]=82;k.options=FROM_VAULT;
  b=kit_bill(p,k,&d);
  assert(!b.full && !b.missing && b.pulls==81 && b.crafts==972);
  Cmd c=kit_order(k,&b);c.design=d;
  Peer peer={.id=1};
  assert(!handle(&peer,2,(U*)&c,QUOTED_CMD));
  assert(handle(&peer,2,(U*)&c,sizeof c));
  Cmd bad=c;bad.design.blocks[1]=bad.design.blocks[0];
  assert(!handle(&peer,2,(U*)&bad,sizeof bad) && !prepare_kit(p,bad));
  bad=c;bad.item=kit_id((Kit){SINGLE,BED,1,0});
  assert(!handle(&peer,2,(U*)&bad,sizeof bad));
  bad=c;bad.design=filled_box(CHEST);
  assert(!prepare_kit(p,bad) && p->inv[LOG]==432 && s.vault[WOOL]==82);
  assert(prepare_kit(p,c) && p->inv[BED]==540 && !p->inv[WOOL] && !p->inv[BOARD]);
  assert(!p->inv[LOG] && s.vault[WOOL]==1);
  assert(!prepare_kit(p,c) && s.vault[WOOL]==1);
  puts("PASS 60-cell drawing times nine, stack guidance, exact 1080 fleece from two stores, 972 batches, malformed and duplicate order guards");
}
static void captured_order(void) {
  front();slot=4;
  assert(!open_snapshot(basepath,slot,1,1701,0,0,true));
  openpage(PLAY);
  Player *p=self();
  for(int x=53;x<77;x++) for(int z=55;z<=78;z++)
    for(int y=29;y<H;y++) put(x,y,z,y==29 ? ROCK : AIR);
  int parts[12]={BRICK,TILES,GLASS,LAMP,STEPS,BOARD,BED,CHEST,BLOCK,BOARD,GRASS,OVEN};
  for(int j=0;j<12;j++) put(54+j%4,30,60+j/4,parts[j]);
  p->pos=v(64.5f,30,73.5f);p->yaw=0;p->pitch=-atan2f(1.57f,5.f);p->ground=1;
  memset(p->inv,0,sizeof p->inv);
  refresh_sky();nc=0;
  Drawing d={.name="STARRY HIDEAWAY"};
  assert(!copy_design(v(54,30,60),v(57,30,62),&d.form));
  Blueprint shape;assert(design_recipe(&d.form,&shape));
  personalSlot=15;openpage(PLANS);button(8);freeze=0;
  assert(page==MY_PLANS && store_drawing(&d));
  button(9);button(8);
  assert(desk.face==7);button(7);assert(kitDesk.open && kitDesk.shown.drawing==16);
  button(10);button(3);assert(showing_pin());
  int id=kit_id(kitPin.kit);
  paint();grab(basepath,"custom-01");
  button(1);button(6);freeze=0;
  assert(page==PLANS && kitPin.turns==7);
  assert(remember_route() && savegame());
  closeworld();front();assert(openworld(basepath,slot,1,0)==1);
  restore_route(false);
  assert(kit_id(kitPin.kit)==id && kitPin.turns==7 && kitPin.drawing==16);
  openpage(BOOK);button(7);assert(kitDesk.open && showing_pin());
  Bill b=kit_bill(p,kitPin.kit,&kitPin.copy.form);
  assert(!b.full && b.missing);
  for(int t=1;t<ITEMS;t++) p->inv[t]+=b.lack[t];
  button(0);assert(kitDesk.quote);button(16);button(16);
  paint();grab(basepath,"custom-02");
  button(0);
  for(int t=1;t<ITEMS;t++) assert(p->inv[t]>=2*shape.cost[t]);
  button(0);
  assert(!kitPin.kit.count && draftMode==STAMP_PLAN && page==PLAY && desk.face==7 && personalSlot==15);
  assert(!memcmp(&d,&desk.copy,sizeof d));
  int stock[ITEMS];memcpy(stock,p->inv,sizeof stock);
  Cmd c={.slot=-1,.bits=USE};
  draft_action(p,&c);assert((c.bits&PERSONAL_PLAN) && (c.bits&FLIP_PLAN));
  nc=0;
  place_design(p,aim(p),&c);
  assert(nc==shape.n);
  for(int t=1;t<ITEMS;t++) assert(p->inv[t]==stock[t]-shape.cost[t]);
  end_drafting();freeze=0;
  openpage(PLANS);button(8);freeze=0;
  button(7);button(3);assert(showing_pin());
  button(1);
  Drawing renamed=d;
  memset(renamed.name,0,sizeof renamed.name);strcpy(renamed.name,"GLASS HOME");
  assert(store_drawing(&renamed) && !strcmp(kitPin.copy.name,"GLASS HOME"));
  assert(remember_route());button(7);assert(showing_pin());
  PlanBook book;assert(read_plans(&book));
  Drawing other={.name="OTHER",.form=filled_box(GLASS)};
  assert(!write_drawing(&book,personalSlot,&other));
  button(0);
  assert(kitDesk.open && !kitPin.kit.count && !draftMode && strstr(kitDesk.hint,"CHANGED"));
  restore_route(false);assert(!kitPin.kit.count);
  closeworld();front();
  puts("PASS personal drawing, 12 components, mirror, saved pin, rename, two copies, exact placement charges, replacement drops stale pin");
}
static void supply_sounds(void) {
  front();slot=6;
  assert(!open_snapshot(basepath,slot,1,1701,0,0,true));
  openpage(PLAY);
  Player *p=self();
  sound=8;music=0;
  assert(!SDL_Init(SDL_INIT_AUDIO));
  SDL_AudioSpec spec={.freq=22050,.format=AUDIO_S16SYS,.channels=1,.samples=512,.callback=mix_audio};
  audio=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
  assert(audio);
  tune_samples();memset(voices,0,sizeof voices);
  unsigned first=voiceIndex;
  Kit k={BELL_YARD,BOARD,1,0};
  kitPin=(BuildPin){.kit=k};
  kit_feedback();assert(gathering.shortage==3 && voiceIndex==first);
  int cell=idx(62,15,65);
  Hit h={.k=cell};
  Bill b=kit_bill(p,k,NULL);
  put(62,15,65,ROCK);assert(kit_target(p,&b,h)==ROCK);
  put(62,15,65,ROOT);assert(!kit_target(p,&b,h));
  k=(Kit){SINGLE,STAR,1,0};b=kit_bill(p,k,NULL);
  put(62,15,65,STAR);
  assert(!kit_target(p,&b,h));
  p->inv[PICK]=1;assert(kit_target(p,&b,h)==STAR);
  p->inv[STAR]=999;assert(!kit_target(p,&b,h));
  put(62,15,65,DIRT);refresh_sky();
  for(int i=1;i<=3;i++) {
    p->inv[ROCK]=i;s.tick++;
    kit_feedback();kit_feedback();kit_feedback();
    assert(voiceIndex==first+2*(i==3));
  }
  int16_t pcm[22050];int peak=0,n=0;
  mix_audio(NULL,(Uint8*)pcm,sizeof pcm);
  for(int i=0;i<LEN(pcm);i++) {
    if(i<2300) assert(!pcm[i]);
    n+=pcm[i]!=0;peak=max(peak,abs(pcm[i]));
  }
  assert(n>620 && peak>650 && peak<31000);
  for(int i=0;i<180;i++) {s.tick++;kit_feedback();}
  assert(voiceIndex==first+2 && !gathering.lit);
  assert(savegame() && remember_route());
  closeworld();front();kit_feedback();
  assert(openworld(basepath,6,1,0)==1);
  restore_route(false);openpage(PLAY);kit_feedback();
  assert(kitPin.kit.shape==BELL_YARD && !gathering.lit && voiceIndex==first+2);
  sound=0;
  p->inv[ROCK]=1;s.tick++;kit_feedback();
  p->inv[ROCK]=3;s.tick++;kit_feedback();
  assert(voiceIndex==first+2 && gathering.lit);
  SDL_CloseAudioDevice(audio);audio=0;SDL_Quit();
  closeworld();front();
  printf("PASS visible supply checks, delayed completion PCM peak %d over %d samples, quiet reload, mute and no repeats\n",peak,n);
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures();front();
  guide_controls();index_controls();pin_guards();equip_catalog();order_guard();full_catalog();kit_messages();kit_pages();large_orders();captured_order();supply_sounds();
}
