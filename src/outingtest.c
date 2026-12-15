// Follow Outings by the normal input, aim, use and save paths. The
// separate reward sites supply exact stock to exercise every structure.
#define main lumenwild_entry
#include "main.c"
#undef main
static void shot(const char *name) { paint(); grab(basepath,name); assert(!done); }
static const Cmd waitCmd={.slot=-1},useCmd={.slot=-1,.bits=USE};
static void choose_trip(int i,int key) {
  assert(page==PLAY);
  button(6); button(14);
  assert(page==OUTINGS);
  for (int j=0;j<TRIP_COUNT && cur!=i;j++) button(12);
  assert(cur==i);
  if (key>=0) button(key);
}
static void recent(void) {
  leave_island(); button(6); button(0);
  assert(page==PLAY && !movedOnLoad && !badmain && !journal.showing);
  outing_feedback(); assert(!journal.showing);
}
static void first_catch(void) {
  seed=1701;
  new_mode(1);
  Player *p=self();
  outing_feedback();
  assert(!stamps() && !unlocked(TRAIL_TENT) && !unlocked(GLASS_SPIRE));
  act_tick((Cmd){.slot=-1,.op=MARK,.item=355});
  button(6); button(12);button(12); shot("camp");
  button(14);
  assert(page==OUTINGS && !cur);
  State before=s;
  D sum=digest(world,SZ);
  for(int i=0;i<TRIP_COUNT;i++) {
    assert(cur==i && !trip_done(i));
    char name[42];snprintf(name,sizeof name,"outing-%02d",i);
    TripCard c=trip_card(i);
    assert(c.total>0 && c.amount<=c.total && strlen(c.goal)<=20);
    for(int j=0;j<3;j++) assert(strlen(c.steps[j])<=26);
    shot(name);
    D a=digest((U *)pixels,sizeof pixels);
    outing_panel(s.tick+21);
    assert(digest((U *)pixels,sizeof pixels)!=a);
    paint();assert(digest((U *)pixels,sizeof pixels)==a);
    button(12);
  }
  assert(!memcmp(&s,&before,sizeof s) && sum==digest(world,SZ) && !cur);
  button(3); assert(journal.spread && !journal.reward);
  shot("locked"); button(10);button(0);
  assert(page==PLANS && cur==GLASS_SPIRE);
  button(0);assert(page==PLANS && strstr(notice,"STAMPS"));
  button(3);assert(page==PLANS && strstr(notice,"STAMPS"));
  button(1);assert(page==OUTINGS && journal.spread && journal.reward);
  button(1);assert(!journal.spread && cur==0);button(6);
  button(6);button(12);button(14);button(1);
  assert(page==PAUSED && cur==1);button(1);
  choose_trip(TRIP_FISH,0);
  assert(page==PLAY && tracked_trip()==TRIP_FISH);
  button(4); assert(page==MAP && selectedPlace==PIER && !mineMap); button(1);
  recent();
  assert(tracked_trip()==TRIP_FISH && pin_column(&s,0)==355);
  choose_trip(TRIP_FISH,0);assert(!tracking && page==PLAY);
  choose_trip(TRIP_FISH,2);
  assert(page==PLAY && tracked_trip()==TRIP_FISH && p->belt[p->slot]==BEAN);
  shot("pier-route");
  walk_to(64.5f,73.5f);
  walk_to(64.5f,83.3f);
  look_at(v(64.5f,18,86.5f));
  assert(cast_cell(p,aim(p))>=0);
  outing_feedback();
  act_tick(useCmd);assert(s.anglers[0].timer>REEL_TICKS);
  choose_trip(TRIP_FISH,2); assert(page==PLAY);
  while (s.anglers[0].timer>REEL_TICKS) act_tick(waitCmd);
  shot("bite");
  act_tick(useCmd);outing_feedback();
  assert(!tracking && trip_done(TRIP_FISH) && journal.showing && journal.latest==TRIP_FISH);
  shot("first-catch");
  recent();
  assert(!tracking && stamp_count()==1 && p->inv[BEAN]==1 && pin_column(&s,0)==355);
  choose_trip(TRIP_FISH,2);
  assert(page==TIDE_LOG);button(1);
  assert(page==OUTINGS && cur==TRIP_FISH);
  button(6);assert(page==PLAY);
  puts("PASS eight animated pages, camp controls, locked plans, waypoint, route, cast, reel, stamp, reload and no duplicate award");
}
static void roosts(bool record) {
  Player *p=self();
  choose_trip(TRIP_WINGS,2);
  assert(page==PLAY && p->belt[p->slot]==BUSH && tracked_trip()==TRIP_WINGS);
  approach_cave(); walk_to(68.5f,59.5f);
  assert(mine_here(p)>=0);
  for(int j=0;j<60;j++) {
    await_ground();
    int here=mine_here(p),wants=outing_mine(p);
    assert(here>=0);
    if (tracking==TRACK_PLACE+CAVES) {
      if (at_mine_exit(p)) break;
      wants=WANT_EXIT;
    }
    MinePlan *m=mine_plan(here,wants);
    assert(m->count && m->ore<0);
    if (m->roost && m->count==1) {
      int id=m->roost;
      assert(!bonded(s.crit+id));
      look_at(add(s.crit[id].pos,v(0,1,0)));
      assert(victim(p,4)==id);
      if (record && !glow_rank()) shot("offer");
      outing_feedback();
      act_tick(useCmd);
      assert(bonded(s.crit+id));
      outing_feedback();
      if (glow_rank()==1) {
        assert(tracked_trip()==TRIP_WINGS);
        if (record) {
          button(4);assert(page==MAP && mineMap);shot("second-roost");button(1);
          recent();assert(glow_rank()==1 && tracked_trip()==TRIP_WINGS);
        }
      } else assert(journal.showing && tracking==TRACK_PLACE+CAVES);
    } else {
      V q=mine_next(m);look_at(add(q,v(0,1,0)));
      if (record && j==1) shot("twin-descent");
      walk_to(q.x,q.z);
    }
  }
  assert(at_mine_exit(p) && glow_rank()==2 && tracking==TRACK_PLACE+CAVES);
  assert(p->inv[BUSH]==2 && !p->deaths && stamp_count()==(record ? 2 : 1));
  if (record) puts("PASS compass to both live roosts, return after first moth, switch sides, automatic exit and climb");
}
static void start_homestead(void) {
  Player *p=self();
  choose_trip(TRIP_HOME,0);
  assert(tracked_trip()==TRIP_HOME && !p->inv[COPPER]);
  for(int j=0;j<50;j++) {
    await_ground();
    if (at_mine_exit(p) && p->inv[COPPER]) break;
    int here=mine_here(p),wants=outing_mine(p);
    assert(here>=0 && wants==(p->inv[COPPER] ? WANT_EXIT : WANT_COPPER));
    MinePlan *m=mine_plan(here,wants);
    assert(m->count);
    V q=mine_next(m);
    if(mine_in_reach(m,eyes(p))) {
      int k=m->ore;
      assert(world[k]==COPPER && !p->inv[COPPER]);
      assert(look_at(q).k==k);
      shot("one-copper");
      assert(strstr(needle.line,"0/1"));
      harvest(k%W,k/(W*W),k/W%W,.5f);
    } else { look_at(add(q,v(0,1,0)));walk_to(q.x,q.z); }
  }
  assert(p->inv[COPPER]==1 && at_mine_exit(p));
  walk_to(68.5f,65.5f);walk_to(64.5f,65.5f);
  button(12);
  assert(page==BOOK && recipes[cur].out==CHEST);
  for(int n=0;n<LEN(recipes) && cur!=MAKE_DRILL;n++) button(12);
  button(2);button(1);assert(page==PLAY && pinnedRecipe==MAKE_DRILL);
  button(12);
  assert(page==BOOK && cur==MAKE_DRILL);button(1);
  choose_trip(TRIP_HOME,2);
  assert(page==BOOK && recipes[cur].out==CHEST && pinnedRecipe==MAKE_DRILL);
  button(0);button(1);
  assert(page==PLAY && p->inv[CHEST]==1 && p->inv[BOARD]==10);
  choose_trip(TRIP_HOME,2);
  assert(page==PLAY && p->belt[p->slot]==CHEST && !pattern);
  assert(look_at(v(64.5f,17.99f,69.5f)).prev==idx(64,18,69));
  act_tick(useCmd); outing_feedback();
  assert(at(64,18,69)==CHEST && s.deeds[4] && s.deeds[0]==1);
  choose_trip(TRIP_HOME,2);assert(page==PLANS && cur==WALL);
  button(0);
  assert(page==PLAY && pattern==WALL && p->belt[p->slot]==BOARD);
  look_at(v(64.5f,17.99f,68.5f));
  act_tick((Cmd){.slot=-1,.bits=USE|plan_bits(WALL,0)});
  assert(s.deeds[0]==7);
  button(6);button(9);assert(cur==WALL); button(11);button(11);button(0);
  assert(page==PLAY && pattern==SINGLE);
  walk_to(60.5f,65.5f);
  for(int x=58;x<63;x++) {
    if (x==62) assert(use_material(LAMP));
    stack_on(x,18,68,x==62 ? LAMP : BOARD);
    if (x!=62) assert(!unlocked(TRAIL_TENT));
  }
  outing_feedback();
  assert(stamp_count()==3 && !tracking && journal.showing && unlocked(TRAIL_TENT) && !unlocked(GLASS_SPIRE));
  shot("tent-earned");
  assert(strstr(needle.line,"TRAIL TENT"));
  recent();assert(stamp_count()==3 && !tracking && pinnedRecipe==MAKE_DRILL);
  choose_trip(TRIP_HOME,0);
  assert(page==OUTINGS && journal.spread);
  shot("tent-reward");button(0);assert(page==PLANS && cur==TRAIL_TENT);
  button(1);assert(page==OUTINGS && journal.spread && cur==TRIP_HOME);button(6);
  leave_island();
  puts("PASS single copper guidance, pinned drill, vault and block count, three-stamp plan unlock across save and restart");
}

// Use a Haven with the three recorded stamps, then the same construction
// commands, stair motion and rest flow a returning player would use.
static void reward_buildings(void) {
  Player *p=self();
  seed=1701;
  new_mode(1);
  assert(!unlocked(TRAIL_TENT) && !unlocked(GLASS_SPIRE));
  s.trust[0]=1;
  s.crit[WEST_MOTH].hp=s.crit[EAST_MOTH].hp=4;
  assert(stamp_count()==2 && !unlocked(TRAIL_TENT));
  p->inv[BOARD]=25; p->inv[WOOL]=4; p->inv[BED]=1;
  walk_to(64.5f,65.5f);
  Hit h=look_at(v(64.5f,17.99f,68.5f));
  assert(h.prev==idx(64,18,68));
  Plan no=facing_plan(p,h,TRAIL_TENT,0);assert(no.error && strstr(no.error,"STAMPS"));
  assert(valid(&s));
  s.tides.best[0]=shoal[0].small; s.tides.landed[0]=1;
  assert(stamp_count()==3);
  choose_trip(TRIP_HOME,-1);button(3);button(0);
  assert(page==PLANS && cur==TRAIL_TENT);
  shot("tent-cost");button(0);
  assert(page==PLAY && pattern==TRAIL_TENT);
  assert(look_at(v(64.5f,17.99f,68.5f)).prev==h.prev);
  // Test the farthest corner and the last layer of the ridge.
  int edge=idx(65,21,71);
  assert(change(edge,GLASS));
  Plan bad=plan_build(p,h,pattern);
  assert(bad.error && strstr(bad.error,"CLEAR"));
  assert(change(edge,AIR));
  Plan a=plan_build(p,h,pattern);
  assert(!a.error && a.n==31);
  act_tick((Cmd){.slot=-1,.bits=USE|plan_bits(pattern,0)});
  assert(nc==31 && !p->inv[BOARD] && !p->inv[WOOL] && !p->inv[BED]);
  int bed=idx(64,18,70);
  assert(world[bed]==BED && at(64,21,70)==WOOL && at(64,21,68)==LAMP && !at(63,20,70) && at(65,20,70)==SHELF);
  look_at(v(64.5f,19.6f,68.5f));shot("tent-built");
  walk_to(64.5f,69.25f);
  await_ground();
  h=look_at(v(64.5f,18.97f,70.5f));
  assert(h.k==bed);
  act_tick(useCmd);
  assert(own_cot(p,bed));
  s.tick=8411;
  Cmd c=useCmd;
  assert(rest_use(p,aim(p),&c,-1) && page==REST);
  button(0); assert(dozing && s.tick%DAY==MORNING);
  button(0); assert(page==PLAY && !dozing);
  spawn(p);
  await_ground();
  assert(!blocked(p->pos) && fl(p->pos.x)==64 && fl(p->pos.y)==19 && fl(p->pos.z)==70);
  look_at(v(64.5f,18.2f,64.5f));shot("tent-awake");
  assert(look_at(v(65.5f,20.5f,70.5f)).k==idx(65,20,70));
  act_tick(useCmd);
  assert(strstr(p->note,"GLASS") || strstr(p->note,"GABLE") || strstr(p->note,"FLEECE"));
  shot("reading");
  look_at(v(61.5f,20.f,70.5f));shot("tent-window");
  recent();
  assert(own_cot(p,bed));
  walk_to(64.5f,65.5f); await_ground();
  assert(!blocked(p->pos) && fl(p->pos.y)==18 && !p->deaths);
  puts("PASS trail tent includes a working cot, shelter, dry two-block respawn, rest, save and walkable exit");

  assert(stamp_count()==3);
  s.deeds[4]=1;s.deeds[0]=goals[0];
  s.book.best[0]=s.book.best[1]=s.book.best[2]=81;
  assert(stamp_count()==5 && !unlocked(GLASS_SPIRE));
  nc=0;
  for(int i=0;i<4;i++) assert(change(s.parcel[i],AIR));
  assert(stamp_count()==6 && unlocked(GLASS_SPIRE));
  p->inv[BOARD]=28; p->inv[STEPS]=5;p->inv[GLASS]=24;
  walk_to(61.5f,65.5f);
  choose_trip(TRIP_HOME,-1);button(3);
  assert(journal.reward);shot("spire-reward");button(0);
  assert(page==PLANS && cur==GLASS_SPIRE);
  shot("spire-cost");button(0);
  assert(page==PLAY && pattern==GLASS_SPIRE);
  h=look_at(v(61.5f,17.99f,68.5f));
  int high=idx(61,26,71);
  assert(h.prev==idx(61,18,68));
  assert(change(high,GLASS));
  assert(plan_build(p,h,pattern).error);
  assert(change(high,AIR));
  assert(!plan_build(p,h,pattern).error);
  act_tick((Cmd){.slot=-1,.bits=USE|plan_bits(pattern,0)});
  assert(nc==58 && !p->inv[BOARD] && !p->inv[GLASS] && !p->inv[STEPS] && p->inv[LAMP]==1);
  assert(world[high]==GLASS && at(61,23,71)==CLOCK_BLOCK);
  walk_to(61.5f,68.5f);
  for(int i=0;i<48 && p->pos.y<23;i++) act_tick((Cmd){.slot=-1,.bits=JUMP});
  assert(p->pos.y>=23 && !blocked(p->pos));
  walk_to(61.5f,69.5f);
  await_ground();
  assert(fl(p->pos.y)==23);
  h=look_at(v(61.5f,23.52f,71.5f));
  assert(h.k==idx(61,23,71));
  act_tick(useCmd);assert(strstr(p->note,"MARKET"));
  shot("forecast");
  look_at(v(64.5f,24.4f,69.5f));
  shot("glass-window");
  recent();assert(fl(p->pos.y)==23 && stamp_count()==6);
  walk_to(61.5f,68.5f);
  for(int j=0;j<52 && p->pos.y>18.01f;j++) act_tick((Cmd){.slot=-1,.bits=DOWN});
  assert(fl(p->pos.y)==18 && !blocked(p->pos));
  walk_to(61.5f,65.5f);
  walk_to(64.5f,65.5f);
  look_at(v(61.5f,22,69.5f));shot("glass-wall");
  assert(p->hp==10 && !p->deaths && valid(&s));
  leave_island();
  puts("PASS glass spire upper clearance, ladder up, weather clock, observation deck resume, climb down, no fall damage");
}

// Keep the encounter times of the crowded exit and the low tunnel.
// Ambient movement and the berries, including arrival times, matter.
static void stair_regressions(void) {
  const int seeds[]={312,429,684,685,753,1126,1288,1818,2071,2225,2537,2734,8591};
  for (int i=0;i<LEN(seeds);i++) {
    slot=20+i;
    assert(!openworld(basepath,slot,1,seeds[i]));
    openpage(PLAY);
    for(int t=0;t<(seeds[i]*59)%341;t++) act_tick(waitCmd);
    roosts(false);
    assert(!blocked(self()->pos) && valid(&s));
    closeworld();front();
  }
  puts("PASS thirteen previously blocked approaches, high shoulders, pairs of grazing animals and a landing under a low ceiling");
}
static void parcel_stamps(void) {
  button(6);button(0);assert(page==PLAY && stamp_count()==3 && pinnedRecipe==MAKE_DRILL);
  Player *p=self();
  for(int n=0;n<4;n++) {
    recall_camp();
    int i=next_parcel();
    assert(i>=0);
    int k=s.parcel[i],x=k%W,z=k/W%W;
    if (n==0) {
      choose_trip(TRIP_POST,2);
      assert(page==MAP && selectedPlace==PARCELS && tracked_trip()==TRIP_POST);
      shot("parcel-map");button(1);
    }
    follow_road(i,z);
    walk_to(x+.5f+(x<64 ? 2 : -2),z+.5f);
    await_ground();
    assert(look_at(center_of(k)).k==k && i==next_parcel());
    assert(tracked_trip()==TRIP_POST);
    outing_feedback();
    if (!n) shot("deliver");
    act_tick(useCmd);outing_feedback();
    assert(world[k]==LAMP && parcel_count()==n+1);
    if (n<3) assert(!journal.showing && tracked_trip()==TRIP_POST);
    else assert(!tracking && journal.showing && journal.latest==TRIP_POST);
    if (n==1) recent();
  }
  assert(stamp_count()==4 && p->inv[LOG]==2 && valid(&s));
  recall_camp();
  puts("PASS next lost parcel from camp, all four deliveries, mid-hunt save, Cinder and route completion");
}
static void study_subject(int id,int kind) {
  look_at(add(s.crit[id].pos,v(0,1,0)));
  choose_trip(TRIP_LENS,2);
  assert(page==FIELD_LENS && tracked_trip()==TRIP_LENS && !s.book.best[kind]);
  outing_feedback();
  for(int j=0;j<3;j++) {
    paint();
    if (film.sight.id==kind && film.sight.score>0) break;
    button(10);
  }
  if (film.sight.id!=kind) printf("ID %d expected %d found %d at %.2f from %.1f %.1f to %.1f %.1f\n",
      id,kind,film.sight.id,dist(self()->pos,s.crit[id].pos),self()->pos.x,self()->pos.z,s.crit[id].pos.x,s.crit[id].pos.z);
  assert(film.sight.id==kind && film.sight.score>0);
  if (kind==STUDY_MERCHANT) shot("pip-study");
  button(0);assert(s.book.best[kind]);
  outing_feedback();button(6);assert(page==PLAY);
}
static void tour_east(void) {
  Player *p=self();
  walk_to(65.5f,66.5f);walk_to(65.5f,63.5f);
  study_subject(10,STUDY_MERCHANT);
  assert(tracked_trip()==TRIP_LENS && trip_subject()!=10);
  walk_to(65.5f,64.5f);walk_to(85.5f,64.5f);
  choose_trip(TRIP_VILLAGE,0);
  assert(tracked_trip()==TRIP_VILLAGE && trip_farmer()==8);
  for (int z=65;z<=67;z++) {
    walk_to(85.5f,z+.5f);
    harvest(84,17,z,.5f);harvest(84,16,z,.5f);
  }
  assert(p->inv[ROCK]==3);
  choose_trip(TRIP_VILLAGE,2);
  assert(page==BOOK && recipes[cur].out==BLOCK);
  button(0);button(1);
  choose_trip(TRIP_VILLAGE,2);
  assert(page==PLAY && p->belt[p->slot]==BLOCK && p->inv[BLOCK]==4);
  walk_to(85.5f,64.5f);
  for(int j=0;j<2*DAY && (!market_hours() || fabsf(s.crit[8].pos.z-64.5f)>.01f || fabsf(s.crit[9].pos.z-64.5f)>.01f);j++)
    act_tick(waitCmd);
  walk_to(83.5f,64.5f);
  look_at(add(s.crit[8].pos,v(0,1,0)));
  shot("canal");
  assert(aimed_mob(p,aim(p))==8);
  outing_feedback();
  act_tick(useCmd);outing_feedback();
  assert(s.trust[1]==1 && !p->inv[BLOCK] && !tracking && journal.latest==TRIP_VILLAGE && stamp_count()==5);
  study_subject(8,STUDY_FARMER);
  walk_to(86.5f,64.5f);
  study_subject(9,STUDY_BAKER);
  assert(!tracking && journal.latest==TRIP_LENS && stamp_count()==6 && unlocked(GLASS_SPIRE));
  shot("spire-earned");
  recent();
  assert(studied(&s.book)==3 && stamp_count()==6 && !p->deaths);
  recall_camp();
  puts("PASS photograph Pip, repair the east canal, study Ivy and Kio in the market, six-stamp unlock with no gifts or fixture stock");
}
static void find_friend(void) {
  Player *p=self();
  choose_trip(TRIP_FRIEND,0);
  assert(page==PLAY && tracked_trip()==TRIP_FRIEND);
  int i=trip_grazer();
  assert(i>=0 && !companion(i));
  Mob *m=s.crit+i;
  Bond *b=s.herd+i;
  assert(use_material(BUSH));
  walk_to(64.5f,65.5f);walk_to(68.5f,65.5f);
  for(int j=0;j<130 && dist(p->pos,m->pos)>2;j++) act_tick(waitCmd);
  look_at(add(m->pos,v(0,.62f,0)));
  shot("friend");
  assert(paw_focus(p)==i);
  choose_trip(TRIP_FRIEND,2);
  assert(page==COMPANIONS && pasture.id==i && !pasture.remote && pasture.op[cur]==BEFRIEND);
  button(0);assert(page==PLAY && b->keeper==1 && b->walked==TRAIL_FULL);
  button(3);assert(page==COMPANIONS && pasture.op[cur]==SEEK_CACHE);
  button(0);assert(page==PLAY && b->order==SEARCHING);
  for(int n=0;n<180;n++) {
    V d=add(m->pos,mul(p->pos,-1));
    float yaw=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
    act_tick((Cmd){.slot=-1,.dz=fabsf(yaw)<.4f && dist(p->pos,m->pos)>2.12f ? .9f : 0,
                     .yaw=limit(yaw,-1,1)});
    if (b->order==POINTING && dist(p->pos,m->pos)<2.7f) break;
  }
  look_at(add(m->pos,v(0,.62f,0)));
  shot("herd-cache");
  if (b->order!=POINTING || paw_focus(p)!=i)
    printf("Search %d position %.1f %.1f grazer %.1f %.1f aim %d\n",b->order,p->pos.x,p->pos.z,m->pos.x,m->pos.z,paw_focus(p));
  assert(b->order==POINTING && paw_focus(p)==i);
  outing_feedback();
  act_tick(useCmd);outing_feedback();
  assert(stamp_count()==7 && journal.latest==TRIP_FRIEND && !tracking && p->inv[COPPER]==2);
  look_at(add(m->pos,v(0,.62f,0)));
  button(3);assert(page==COMPANIONS && pasture.op[cur]==WAIT_HERE);button(0);
  assert(page==PLAY && b->order==STAYING && !b->keeper);
  recall_camp();
  recent();
  assert(stamp_count()==7 && b->finds==1 && !journal.showing);
  puts("PASS wild grazer, local care shortcut, walking search, dig, two copper, seventh stamp, stay and reopen");
}
static void full_dawn(void) {
  Player *p=self();
  choose_trip(TRIP_DAWN,2);
  assert(page==BOOK && cur==MAKE_BOARD && tracking==3);
  button(0);button(0);button(1);
  assert(page==PLAY && p->inv[BOARD]==10);
  approach_cave();walk_to(68.5f,59.5f);
  for (int t=0;t<120;t++) {
    await_ground();
    if (at_mine_exit(p) && p->inv[CORE]) break;
    int needs=mine_needs(p);
    if (!needs) {
      int r=beacon_recipe(p);
      assert(r==MAKE_DRILL || r==MAKE_CORE);
      choose_trip(TRIP_DAWN,2);
      assert(page==BOOK && cur==r);
      button(0);button(1);
      assert(page==PLAY && p->inv[recipes[r].out]);
      continue;
    }
    MinePlan *m=mine_plan(mine_here(p),needs);
    assert(m->count);
    V q=mine_next(m);
    if (mine_in_reach(m,eyes(p))) {
      int k=m->ore;
      assert(look_at(q).k==k);
      harvest(k%W,k/(W*W),k/W%W,.5f);
    } else { look_at(add(q,v(0,1,0))); walk_to(q.x,q.z); }
  }
  assert(p->inv[CORE] && p->inv[PICK] && !p->deaths);
  recall_camp();
  assert(use_material(BOARD));
  for(int i=0;i<3;i++) {
    visit_shrine(i);
    assert(s.seals==i+1);
    recall_camp();
  }
  assert(look_at(v(64.5f,18.5f,64.5f)).k==idx(64,18,64));
  outing_feedback();
  assert(!trip_done(TRIP_DAWN));
  act_tick(useCmd);
  outing_feedback();
  assert(s.won && journal.latest==TRIP_DAWN && journal.showing && stamp_count()==8 && valid(&s));
  shot("dawn");
  for (int t=0;t<132;t++) act_tick(waitCmd);
  recent();
  assert(s.won && !journal.showing && stamps()==255 && pin_column(&s,0)==355 && !p->deaths);
  choose_trip(TRIP_DAWN,-1);
  shot("full-book");button(3);shot("crest");button(6);
  walk_to(64.5f,65.5f);walk_to(70.5f,65.5f);walk_to(70.5f,64.5f);
  walk_to(74.5f,64.5f);
  look_at(v(86.5f,18.1f,64.5f));
  for (int n=0;n<91;n++) act_tick(waitCmd);
  assert(!third);
  shot("gold-wrist");
  button(6);button(2);
  Player pose;
  assert(third && shoulder_view(&pose,p));
  shot("gold-pack");
  button(6);button(2);
  D total=s.tick;
  leave_island();
  printf("PASS all eight outings in one Haven from a new pack through dawn, %u ticks, zero deaths, v15 reopen and both crests\n",total);
}

// A notebook can outlive a profile update or restore. Exercise the
// compact route range and the pre-village, pre-mine and pre-mail goals.
static void routing_edges(void) {
  front();slot=38;
  assert(!openworld(basepath,slot,1,1701));
  openpage(PLAY);
  act_tick(waitCmd);
  Player *p=self();
  assert(!stamps() && trip_grazer()>=0 && paw_focus(p)<0);
  tracking=TRACK_PLACE+PIER;
  int initial=tracking;
  choose_trip(TRIP_FRIEND,2);
  assert(page==COMPANIONS && pasture.remote && pasture.outing && tracking==initial);
  int g=pasture.id;
  button(10);assert(pasture.id!=g && pasture.outing);
  button(9);assert(pasture.id==g && herd_outing(g));
  button(1);assert(page==OUTINGS && cur==TRIP_FRIEND && tracking==initial);
  button(2);button(2);
  assert(page==PLAY && tracked_trip()==TRIP_FRIEND && !p->mine && !next.op);
  choose_trip(TRIP_FRIEND,0);assert(!tracking && page==PLAY);
  int pin=MAKE_CORE;
  for(int i=0;i<TRIP_COUNT;i++) {
    tracking=trip_route(i);pinnedRecipe=pin;
    assert(remember_route());
    journal.showing=true;
    restore_route(false);
    assert(tracked_trip()==i && !journal.showing && pinnedRecipe==pin);
    outing_feedback();
    assert(!journal.showing && journal.observing);
  }
  for(int i=0;i<3;i++) {
    tracking=(int[]){TRIP_ROUTE-1,TRIP_ROUTE+TRIP_DAWN,255}[i];
    assert(remember_route());
    restore_route(false);
    assert(!tracking && pinnedRecipe==pin);
  }
  tracking=trip_route(TRIP_HOME);assert(remember_route());
  s.deeds[0]=goals[0];s.deeds[4]=1;restore_route(false);outing_feedback();
  assert(!tracking && !journal.showing && stamp_count()==1);
  tracking=trip_route(TRIP_VILLAGE);pinnedRecipe=MAKE_BOARD;
  assert(bench_focus(p)==pinnedRecipe);
  pinnedRecipe=-1;assert(bench_focus(p)==material_recipe(BLOCK));
  puts("PASS live grazer pages return to outings, all notebook routes, stale and out-of-range routes, recipe pins and quiet reload");

  State current=s;
  s.crit[6].kind=0;
  s.crit[WEST_MOTH].kind=s.crit[EAST_MOTH].kind=1;
  s.parcel[3]=0;
  assert(!strcmp(outing_name(TRIP_VILLAGE),"SEAL HUNT") &&
         !strcmp(outing_name(TRIP_WINGS),"SUN HARVEST") && !strcmp(outing_name(TRIP_POST),"FIRST DRILL"));
  assert(stamp_count()==1 && trip_action(TRIP_POST).item==MAKE_DRILL);
  s.seals=3;s.deeds[1]=goals[1];s.deeds[2]=1;
  assert(stamp_count()==4 && unlocked(TRAIL_TENT));
  s=current;
  assert(stamp_count()==1 && !unlocked(TRAIL_TENT));
  s.mode=2;
  assert(unlocked(TRAIL_TENT) && unlocked(GLASS_SPIRE) && stamp_count()==1);
  s=current;
  choose_trip(TRIP_FISH,-1);
  D now=s.tick;
  freeze=0;trigger_edge(0);trigger_edge(1);
  assert(!next.bits && !p->mine && s.tick==now);
  button(1);button(1);assert(page==PLAY);
  // A stale notification must never bleed across the title screen.
  s.trust[0]=1;outing_feedback();
  assert(journal.showing);
  front();outing_feedback();
  assert(!journal.showing && !journal.observing);
  closeworld();
  puts("PASS legacy goals, Creative access without stamps, no triggers through the album, silent title");
}
int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();front();
  first_catch();roosts(true);start_homestead();
  parcel_stamps();tour_east();
  find_friend();full_dawn();
  reward_buildings();stair_regressions();routing_edges();
}
