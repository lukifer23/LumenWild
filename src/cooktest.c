#define main lumenwild_entry
#include "main.c"
#undef main
static int stove(void) { return idx(46,18,66); }
static void cook_setup(int rank) {
  s.tick=1800;
  s.trust[0]=rank;
  openpage(PLAY);
  Player *p=self();
  p->pos=v(44.5f,18,66.5f);p->yaw=PI*.5f;p->pitch=-.38f;
  p->inv[BUSH]=p->inv[FRUIT]=p->inv[BOARD]=p->inv[BEAN]=p->inv[FOOD]=9;
  p->inv[PICK]=0;
  p->slot=p->ttl=0;
  p->hp=6;p->food=3;
  assert(aim(p).k==stove() && valid(&s));
}
static Serving order(int d,int stars) {
  Serving a={.oven=stove(),.dish=d,.number=s.cook[me].served};
  for(int i=0;i<stars;i++) a.mark[i]=flip_target(&a,i);
  assert(flip_count(&a)==stars);
  return a;
}
static void record_plate(const char *name,D now) {
  State before=s;
  if (page==COOKBOOK) cook_panel(now);else paint();
  grab(basepath,name);
  assert(!memcmp(&before,&s,sizeof s));
}
static void snapshots(int step,D now) {
  char path[42];
  snprintf(path,sizeof path,"%d-%d-%d",W,kitchen.order.dish,step);
  record_plate(path,now);
}
static void choose(int d) {
  assert(page==PLAY);
  button(3);
  assert(page==COOKBOOK && kitchen.screen==MENU_CARD);
  for(int j=0;j<DISHES && kitchen.order.dish!=d;j++) button(14);
  assert(kitchen.order.dish==d);
}
static void check_controls(void) {
  Player *p=self();
  Hit h=aim(p);
  assert(pie_yield(stove())==2 && interaction(p,h,-1,-1).action==Y_SNACK);
  s.trust[0]=2;
  assert(interaction(p,h,-1,-1).action==Y_COOK);
  int pane=idx(46,19,61);
  assert(change(pane,AIR) && interaction(p,h,-1,-1).action==Y_SNACK);
  assert(change(pane,GLASS));
  for(int stage=BAKING;stage<=READY;stage++) {
    assert(change(stove(),stage));
    assert(interaction(p,h,-1,-1).action!=Y_COOK);
  }
  assert(change(stove(),OVEN));
  State before=s;
  for(int half=0;half<=1;half++) {
    frameRate=half ? FPS_HALF : FPS_NATIVE;
    choose(BERRY_BUN);
    int frames=0;
    Cadence c={0};
    for(int i=0;i<550;i++) frames+=frame_due(&c,1+i*1000,55000,55,true);
    assert(frames==(half ? 275 : 550));
    cook_button(0,600);
    D t=600;
    while (!pan_in_band(t)) t++;
    while (pan_in_band(t+1)) t++;
    assert(!pan_in_band(t+32));
    pan_present(t);
    cook_button(0,t+32);
    assert(flip_star(&kitchen.order,0));
    button(1);button(1);
  }
  frameRate=FPS_NATIVE;
  choose(REEF_POT);
  button(0);assert(kitchen.screen==MENU_CARD && strstr(notice,"HARVEST"));
  button(12);button(0);assert(kitchen.screen==MENU_CARD && strstr(notice,"MARKET"));
  button(12);button(3);
  assert(kitchen.order.dish==BERRY_BUN && kitchen.slow);
  cook_button(0,0xffffff80u);
  assert(kitchen.screen==AT_STOVE && !kitchen.step && pan_span(0)==2700);
  cook_button(0,180);
  assert(kitchen.step==1);
  cook_button(0,185);
  assert(kitchen.step==1);
  button(1);
  assert(kitchen.screen==MENU_CARD);
  button(1);
  assert(page==PLAY);
  choose(SUN_TOAST);button(0);
  sleep_controls(true);
  assert(page==PAUSED && !memcmp(&before,&s,sizeof s));
  sleep_controls(false);
  openpage(PLAY);
  p->inv[BUSH]=1;
  choose(BERRY_BUN);button(0);
  assert(kitchen.screen==MENU_CARD && strstr(notice,"MISSING"));
  button(1);p->inv[BUSH]=9;
  assert(!memcmp(&before,&s,sizeof s));
}
static void timing_round(int stars,bool slow,D time,bool cancel) {
  Kitchen *p=&kitchen;
  State before=s;
  assert(p->screen==MENU_CARD);
  if (slow!=p->slow) button(3);
  snapshots(0,time);
  cook_button(0,time);
  assert(p->screen==AT_STOVE && !p->step && p->slow==slow);
  for(int i=0;i<FLIPS;i++) {
    assert(p->step==i);
    int mark=flip_target(&p->order,i);
    D hit=time+(i ? TOSS_MS : 0)+pan_span(i)*mark/100;
    assert(pan_in_band(hit));
    pan_sound(hit);
    snapshots(1+i,hit);
    time=i<stars ? hit : time+(i ? TOSS_MS : 0);
    cook_button(0,time);
    cook_button(0,time+50);
    assert(p->step==i+1 && page==COOKBOOK);
    assert(flip_star(&p->order,i)==(i<stars));
  }
  assert(p->screen==TASTE && flip_count(&p->order)==stars);
  snapshots(4,time+TOSS_MS+10);
  assert(!memcmp(&before,&s,sizeof s));
  if(cancel) {
    cook_button(1,time+TOSS_MS);
    button(1);assert(page==PLAY && !memcmp(&before,&s,sizeof s));
    return;
  }
  int d=p->order.dish;
  milestone=dirty=false;
  cook_button(0,time+TOSS_MS+1);
  assert(page==PLAY && dirty && milestone);
  Cook saved=s.cook[0];
  assert(saved.stars==stars && saved.left==30*meal_seconds(stars));
  assert(saved.best[d]==stars+1 && nourished(0,d) && valid(&s));
  assert(saved.served==before.cook[0].served+1);
  assert(self()->hp==min(10,before.p[0].hp+2) && self()->food==min(10,before.p[0].food+5));
  assert(!serve_meal(self(),&p->order) && !memcmp(&saved,s.cook,sizeof saved));
  assert(self()->inv[BOARD]==before.p[0].inv[BOARD]-1);
  assert(strstr(self()->note,"ALREADY"));
}
static void check_progression(bool wide) {
  int file=wide ? 2 : 1;
  // Exercise the old pre-cookbook formats even after new islands
  // started arriving with the Prism Vaults already installed.
  assert(!open_snapshot(basepath,file,1,1701,0,0,false));
  if (wide) { new_line();refresh_sky();assert(expand_world_kind(1,0,true,false)); }
  cook_setup(1);
  check_controls();
  assert(!dishes_served(&s) && !outfit_ready(PASTRY_CHEF));
  assert(savegame());
  Head old=committedHeader;
  assert(old.magic==(wide ? RAIL_MAGIC : SKY_MAGIC));
  D terrain=digest(world,SZ);
  choose(BERRY_BUN);
  timing_round(2,true,1100,true);
  assert(savegame() && committedHeader.sum==old.sum);
  choose(BERRY_BUN);
  timing_round(0,false,0xffffff00u,false);
  assert(self()->inv[BUSH]==7 && self()->inv[BEAN]==8);
  assert(!outfit_ready(PASTRY_CHEF));
  command(self(),DRESS,PASTRY_CHEF);
  assert(!s.outfit[0] && strstr(self()->note,"SERVE"));
  assert(begin_autosave() && finish_write(true)==1 && committedHeader.magic==COOK_MAGIC);
  char path[700];
  snprintf(path,sizeof path,"%s.pre41-%08x",savefile,old.sum);
  State prior;
  assert(loadfile(path,&prior)==1 && !dishes_served(&prior) && prior.p[0].inv[BUSH]==9);
  assert(openworld(basepath,file,0,1)==1 && !badmain && valid(&s) && nourished(0,BERRY_BUN));
  openpage(PLAY);
  choose(SUN_TOAST);
  timing_round(1,true,2200,false);
  assert(self()->inv[FOOD]==8 && self()->inv[FRUIT]==8);
  s.trust[0]=3;
  keep_fish(0,SUNFIN,2);keep_fish(0,LEAFSKIP,1);
  s.tides.landed[LEAFSKIP]=1;
  s.tides.best[LEAFSKIP]=21;
  choose(REEF_POT);
  assert(!kitchen.order.fish);
  button(2);
  assert(kitchen.order.fish==LEAFSKIP);
  timing_round(2,true,0xfffffe8bu,false);
  assert(!basket(&s,0,LEAFSKIP) && basket(&s,0,SUNFIN)==2 && self()->inv[BEAN]==7);
  s.trust[0]=4;
  choose(MOON_TART);timing_round(3,false,5400,false);
  assert(self()->inv[FRUIT]==6 && self()->inv[BUSH]==5);
  assert(self()->inv[BOARD]==5 && outfit_ready(PASTRY_CHEF) && dishes_served(&s)==4);
  assert(digest(world,SZ)==terrain && valid(&s));
  button(2);button(2);button(3);button(11);
  assert(page==STYLE && cur==style_count()-1 && style_id(cur)==PASTRY_CHEF);
  button(0);
  assert(s.outfit[0]==PASTRY_CHEF);
  record_plate(wide ? "chef-wide" : "chef",0);
  button(1);button(1);
  assert(page==PLAY);
  assert(savegame() && openworld(basepath,file,1,1)==1);
  assert(valid(&s) && !badmain && s.cook[0].left==6300 && s.outfit[0]==PASTRY_CHEF);
  assert(loadfile(path,&prior)==1 && !prior.cook[0].served);
  assert(savegame());
  FILE *f=fopen(savefile,"wb");
  assert(f && fwrite("torn",1,4,f)==4 && !fclose(f));
  assert(openworld(basepath,file,0,1)==1 && badmain && s.cook[0].served==4 && outfit_ready(PASTRY_CHEF));
  assert(savegame() && openworld(basepath,file,1,0)==1 && !badmain && valid(&s));
  assert(loadfile(path,&prior)==1 && !prior.cook[0].served && digest(world,SZ)==terrain);
  closeworld();
  printf("PASS %d wide v%d island, rank locks, slow and normal timing, wrap, free cancel through last flip, fish selection, apron, archive and torn save recovery\n",W,wide ? 16 : 7);
}
static void meal_effects(void) {
  generate(1701,0);
  cook_setup(4);
  Player *p=self();
  int k=stove();
  Serving bun=order(BERRY_BUN,1);
  assert(serve_meal(p,&bun));
  assert(change(k,FRUIT));
  assert(!bee_garden(k));
  p->inv[FRUIT]=995;
  act_tick((Cmd){.bits=USE,.slot=-1});
  assert(world[k]==FRUIT && p->inv[FRUIT]==995);
  p->inv[FRUIT]--;
  act_tick((Cmd){.bits=USE,.slot=-1});
  assert(world[k]==AIR && p->inv[FRUIT]==999 && p->inv[BEAN]==9);
  assert(change(k,RIPE));
  p->inv[BUSH]=997;
  act_tick((Cmd){.bits=USE,.slot=-1});
  assert(world[k]==RIPE && p->inv[BUSH]==997);
  p->inv[BUSH]--;
  act_tick((Cmd){.bits=USE,.slot=-1});
  assert(world[k]==CANE && p->inv[BUSH]==999);
  assert(change(k,OVEN));
  Serving toast=order(SUN_TOAST,2);
  assert(cost(p,ROCK)==21 && serve_meal(p,&toast) && cost(p,ROCK)==15 && !nourished(0,BERRY_BUN));
  p->inv[PICK]=1;
  assert(cost(p,ROCK)==5);
  p->inv[PICK]=0;
  assert(change(k,ROCK));
  for(int i=0;i<14;i++) act_tick((Cmd){.slot=-1,.bits=DIG});
  assert(world[k]==ROCK && p->mine==14);
  act_tick((Cmd){.slot=-1,.bits=DIG});
  assert(!p->mine && world[k]==AIR);
  assert(change(k,OVEN));
  keep_fish(0,SUNFIN,1);
  Serving pot=order(REEF_POT,3);
  assert(serve_meal(p,&pot) && cost(p,ROCK)==21);
  assert(!s.anglers[0].fish);
  State dry=s;
  for(int z=76;z<=84;z++) for(int x=62;x<=70;x++)
    for(int y=22;y<=27;y++) put(x,y,z,y==22 ? ROCK : x==68 ? GLASS : SEA);
  for(int fins=0;fins<2;fins++) {
    float baseline=0;
    for(int on=0;on<2;on++) {
      s=dry;
      p->pos=v(63.5f,23.5f,80.5f);p->yaw=0;
      if (!on) s.cook[0]=(Cook){0};
      if (fins) s.fitted[0]|=FINS;
      act_tick((Cmd){.slot=-1,.dx=1});
      if (!on) baseline=p->pos.x;
      else assert(fabsf(p->pos.x-63.5f-(baseline-63.5f)*1.22f)<.0001f);
      for(int i=1;i<60;i++) act_tick((Cmd){.slot=-1,.dx=1,.bits=SPRINT});
      assert(p->pos.x>67 && p->pos.x<67.8f && !blocked(p->pos));
      assert(s.anglers[0].airUsed==(on ? 30 : 60));
    }
  }
  s=dry;
  assert(world[k]==OVEN && aim(p).k==k);
  Serving tart=order(MOON_TART,2);
  s.tick=((rain_start()+599)/300)*300;
  if (s.tick%1050==0) s.tick+=300;
  assert(storm());
  p->inv[COAT]=0;
  p->food=9;
  survival(p);assert(p->food==8);
  collect_lights(p);assert(!lightCount);
  assert(serve_meal(p,&tart));
  collect_lights(p);assert(lightCount==1);
  p->food=9;
  survival(p);assert(p->food==9);
  s.cook[1]=s.cook[0];
  s.cook[0].left=1;
  act_tick((Cmd){.slot=-1});
  assert(!nourished(0,MOON_TART) && !s.cook[0].left && !s.cook[0].stars && s.cook[1].left==5400);
  collect_lights(p);assert(!lightCount && valid(&s));
  puts("PASS fruit and cane room checks, 15-tick mining, faster swimming into glass with and without fins, doubled air, storm shelter, light and inactive seat");
}
static void rejections(void) {
  generate(1701,1);
  cook_setup(4);
  Player *p=self();
  Peer peer={.id=1};
  Serving good=order(MOON_TART,3);
  State initial=s;
  for(int i=0;i<7;i++) {
    Serving a=good;
    switch(i) {
      case 0:a.oven=SZ;break;
      case 1:a.dish=DISHES;break;
      case 2:a.reserved[1]=1;break;
      case 3:a.fish=1;break;
      case 4:a.dish=REEF_POT;a.fish=FISH_KINDS;break;
      case 5:a.mark[2]=101;break;
    }
    assert(!handle(&peer,SERVE_PACKET,(U*)&a,sizeof a-(i==6)));
    assert(!memcmp(&s,&initial,sizeof s));
  }
  int k=stove();
  Serving moved=good;moved.oven=idx(47,18,58);
  assert(!serve_meal(p,&moved));
  assert(change(k,BAKING) && !serve_meal(p,&good));
  assert(change(k,OVEN));
  int pane=idx(46,19,61);
  assert(change(pane,AIR) && !serve_meal(p,&good) && change(pane,GLASS));
  assert(change(idx(45,19,66),GLASS));
  assert(!serve_meal(p,&good));
  assert(change(idx(45,19,66),AIR));
  s.p[1].active=1;s.p[1].pos=v(45.5f,18,66.5f);
  assert(!serve_meal(p,&good));
  s.p[1]=initial.p[1];
  assert(!memcmp(p->inv,initial.p->inv,sizeof p->inv) && !dishes_served(&s));
  assert(serve_meal(p,&good) && valid(&s));
  for(int i=0;i<11;i++) {
    State t=s;
    Cook *c=t.cook;
    switch(i) {
      case 0:c->meal=5;break;
      case 1:c->left=0;break;
      case 2:c->best[MOON_TART]=3;break;
      case 3:c->left++;break;
      case 4:c->best[MOON_TART]++;break;
      case 5:c->served=0;break;
      case 6:c->best[SUN_TOAST]=1;break;
      case 7:t.trust[0]=3;break;
      case 8:t.outfit[0]=PASTRY_CHEF;break;
      case 9:c->stars=4;break;
      case 10:t.cook[1].stars=1;break;
    }
    assert(!valid(&t));
  }
  generate(1701,2);cook_setup(0);
  p=self();
  int x=46;
  for(int i=-1;i<=1;i++) put(x+i,20,66,GLASS);
  assert(pie_yield(k)==3);
  memset(p->inv,0,sizeof p->inv);
  for(int i=0;i<DISHES;i++) {
    Serving a=order(i,2);
    assert(serve_meal(p,&a) && valid(&s));
    assert(!p->inv[BOARD] && !s.anglers[0].fish);
  }
  puts("PASS moved, occupied, busy, unglazed and screened ovens refused, invalid meal packets and saves, four Creative dishes at a home kitchen");
}
#include "cookroute.h"
static void market_suppers(void) {
  front();
  market_kitchen(basepath);
  D hash=digest(world,SZ);
  Player *p=self();
  assert(!s.cook[0].served && !s.trust[0] && s.trust[1]==4);
  for(int d=0;d<DISHES;d++) {
    button(3);
    assert(page==COOKBOOK && kitchen.order.dish==d);
    if(d==REEF_POT) assert(kitchen.order.fish==MOON_EEL);
    timing_round(3,d==REEF_POT,1280+d*7000,false);
    assert(s.cook[0].served==(D)d+1 && s.cook[0].best[d]==4);
    if (d==SUN_TOAST) {
      assert(savegame() && openworld(basepath,5,0,0)==1 && !badmain && valid(&s));
      assert(!outfit_ready(PASTRY_CHEF) && s.cook[0].served==2);
      openpage(PLAY);
    }
  }
  assert(!p->inv[FOOD] && !s.anglers[0].fish && p->inv[FRUIT]==4 && p->inv[BUSH]==2);
  assert(p->inv[BOARD]==12 && p->inv[BEAN]==3 && p->inv[BOOTS]);
  button(2);button(2);button(3);button(11);button(0);
  assert(page==STYLE && s.outfit[0]==PASTRY_CHEF);
  button(1);button(1);
  assert(savegame() && openworld(basepath,5,0,1)==1 && !badmain && valid(&s));
  assert(s.outfit[0]==PASTRY_CHEF && nourished(0,MOON_TART) && hash==digest(world,SZ));
  closeworld();
  puts("PASS fresh Haven to night market, moon eel, four perfect dishes and chef outfit using earned supplies and a reload after two dishes");
}
#include "visitcases.h"
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();front();
  rejections();
  meal_effects();
  check_progression(false);check_progression(true);
  market_suppers();
  visit_rounds();
}
