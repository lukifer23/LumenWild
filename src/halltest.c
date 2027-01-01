// Local solvability, compatibility and movement tests. All files belong to
// this disposable profile. No art, saves or input events from a real user.
#define LW_BEFORE_UNDERWAY true
#define main lumenwild_entry
#include "main.c"
#undef main
#include "classicfixture.h"

static void fresh_vaults(D seed,int mode) {
  generate_world(seed,mode,true);
  nc=0;
  drive_receivers();
  assert(!nc && lightGrid.count==18 && valid_hall_blocks(&s,world));
  assert(s.lightworks==(HAS_HALLS|HAS_LIGHTWORKS));
}
static void solve_vault(int j) {
  VaultMap m=vault_map(s.seed,j);
  Player *p=self();
  int base=vault_door(j,W);
  assert(!room_clear(&s,j) && world[base]==DOOR && world[base+W*W]==DOOR_TOP);
  for(int i=0;i<m.count;i++) {
    int k=crystal_cell(m.mirror[i],W);
    for(int t=0;world[k]!=BEND_N+m.mirror[i].aim;t++) {
      int old=world[k],n=nc;
      assert(t<3 && !room_clear(&s,j));
      use_light(p,k);
      assert(nc==n+1+gold_turn(j,i) && world[k]==face_light(old,1));
      drive_receivers();
    }
    if(j==1 && i==1) {
      assert(world[crystal_cell(m.goal[0],W)]==SENSOR_ON && world[crystal_cell(m.goal[1],W)]==SENSOR);
      assert(!room_clear(&s,j) && world[base]==DOOR);
    }
  }
  assert(room_clear(&s,j) && !room_taken(&s,j));
  assert(world[base]==OPEN_DOOR && world[base+W*W]==OPEN_TOP);
  for(int i=0;i<m.lanes;i++) assert(lit_part(crystal_cell(m.goal[i],W)));
  int edits=nc;
  use_light(p,crystal_cell(m.mirror[0],W));
  assert(nc==edits);
  use_vault(p,base,j);assert(nc==edits && !room_taken(&s,j));
}
static void take_once(int j) {
  int k=vault_prize(j,W);
  Player *p=self(),before=*p;
  Blueprint b=vault_stock(j);
  use_vault(p,k,j);
  assert(room_taken(&s,j) && world[k]==EMPTY_CACHE && p->score==before.score+75+25*j);
  for(int i=1;i<ITEMS;i++) assert(p->inv[i]==before.inv[i]+(s.mode==2 ? 0 : b.cost[i]));
  Player q=s.p[1];int was=nc;
  use_vault(&s.p[1],k,j);
  assert(nc==was && !memcmp(q.inv,s.p[1].inv,sizeof q.inv) && s.p[1].score==q.score);
}
static void vault_variations(int n) {
  int variants[HALLS]={0};
  for(int i=0;i<n;i++) {
    D seed=hash(71+i)%999999+1;
    fresh_vaults(seed,i%4);
    if(!(i%7)) {
      assert(expand_terrain(&s,world,i%GEOLOGIES+1,0));
      W=side_of(&s);
      refresh_sky();
    }
    for(int h=0;h<HALLS;h++) {
      int j=((1+i/3%2)*h+i)%HALLS;
      VaultMap m=vault_map(seed,j);
      variants[j]|=1<<(m.lamp[0].z<room_z(j));
      for(int k=0;k<m.lanes;k++) {
        int source=crystal_cell(m.lamp[k],W);
        int was=nc;
        use_light(self(),source);
        assert(was==nc);
      }
      assert(!outfit_ready(LAMPLIGHTER));
      solve_vault(j);
      take_once(j);
      assert(claimed_rooms(&s)==h+1);
    }
    assert(outfit_ready(LAMPLIGHTER));
    command(self(),DRESS,LAMPLIGHTER);
    assert(s.outfit[0]==LAMPLIGHTER && valid(&s) && valid_hall_blocks(&s,world));
  }
  for(int j=0;j<HALLS;j++) assert(variants[j]==3);
  printf("PASS %d layouts, both orientations, 128 and 256, all modes and every cache order\n",n*HALLS);
}
static void budget_and_claims(void) {
  fresh_vaults(35017,1);
  Player *p=self();
  int chest=vault_prize(0,W),k=vault_door(0,W);
  assert(!change(chest,AIR) && !change(k,AIR) && !change(idx(50,4,53),ROCK));
  assert(dig_limit(p,chest) && reserved_site(50,4,53));
  assert(!outfit_ready(LAMPLIGHTER));
  use_vault(p,chest,0);
  assert(!nc && world[chest]==LIGHT_CACHE);
  VaultMap m=vault_map(s.seed,0);
  for(int i=0;i<m.count;i++) {
    int t=crystal_cell(m.mirror[i],W);
    assert(change(t,BEND_N+m.mirror[i].aim));
  }
  nc=LEN(changes)-2;
  drive_receivers();
  assert(!room_clear(&s,0) && world[k]==DOOR && world[k+W*W]==DOOR_TOP);
  nc=0;
  drive_receivers();
  assert(nc==3 && room_clear(&s,0) && world[k]==OPEN_DOOR && world[k+W*W]==OPEN_TOP);
  p->inv[BOARD]=997;
  int score=p->score;
  use_vault(p,chest,0);assert(nc==3 && p->score==score && p->inv[BOARD]==997 && !room_taken(&s,0));
  nc=LEN(changes);p->inv[BOARD]=996;
  use_vault(p,chest,0);assert(!room_taken(&s,0) && world[chest]==LIGHT_CACHE);
  nc=0;
  take_once(0);assert(p->inv[BOARD]==999);
  m=vault_map(s.seed,2);
  int gold=crystal_cell(m.mirror[0],W),mate=crystal_cell(m.mirror[1],W);
  int a=world[gold],b=world[mate];
  nc=LEN(changes)-1;
  use_light(p,gold);
  assert(nc==LEN(changes)-1 && world[gold]==a && world[mate]==b);
  nc=0;
  Hit hit={.k=gold-W*W};
  Cmd c={.bits=USE|QUOTED_USE,.slot=-1,.surface=use_quote(p,build_hit(p,hit,0))};
  use_light(&s.p[1],mate);
  assert(world[gold]==a && !check_use(p,hit,c));
  use_light(p,gold);
  assert(world[gold]==face_light(a,1) && world[mate]==face_light(b,2));
  puts("PASS fixed walls, simultaneous pair, stale guest turn, gate edit budget, full pack and single claim");
}



static void sight_and_plans(void) {
  fresh_vaults(1701,1);
  openpage(PLAY);freeze=0;
  Player *p=self();
  int j=0;
  solve_vault(j);
  p->ground=1;p->pos=v(39.72f,HALL_Y,room_z(j)+.5f);
  p->yaw=-PI*.5f;p->pitch=0;
  int cache=vault_prize(j,W);
  Hit hit=aim(p);
  assert(open_door(world[hit.k]) && vault_hit(p,hit).k==cache);
  Cmd take={.slot=-1,.bits=USE};
  quote_use(p,&take);
  p->pos.z=room_z(j)+.089f;
  hit=aim(p);
  assert(open_door(world[hit.k]) && vault_hit(p,hit).k!=cache && !check_use(p,hit,take));
  p->pos.z=room_z(j)+.5f;
  p->pos.x=42.5f;
  // A solved transparent handle must allow the same shot. No pickup
  // through its edges or through the surrounding brickwork.
  assert(vault_hit(p,aim(p)).k==cache);
  act_tick(take);
  assert(room_taken(&s,j));
  for(int z=38;z<=86;z++) for(int x=35;x<=53;x++) for(int y=2;y<=10;y++)
    if(hall_site(x,y,z)) assert(!tank_glass(idx(x,y,z)));
  button(4);assert(vaultPage && vaultRoom==0 && page==MAP);
  button(3);assert(page==PLANS && cur==BEAM_LAMP && vaultReturn==0);
  int start=set_of_plan(cur);
  for(int i=1;i<=LEN(planSets);i++) {
    trigger_edge(1);
    assert(cur==planSets[(start+i)%LEN(planSets)].start);
  }
  trigger_edge(0);assert(cur==RAIL_TIE);
  button(1);assert(page==MAP && vaultPage && vaultRoom==0);
  button(10);button(3);
  assert(vaultHint && vaultRoom==1);
  paint();grab(basepath,"hint");
  button(1);
  solve_vault(1);take_once(1);
  button(4);button(10);button(3);
  assert(page==PLANS && cur==SUN_ARCH && vaultReturn==1);
  paint();grab(basepath,"sun-arch");
  button(1);assert(page==MAP && vaultPage && vaultRoom==1);
  freeze=0;trigger_edge(1);
  assert(!vaultPage && mineMap);button(3);assert(!mineMap);
  button(1);
  tracking=VAULT_ROUTE+2;
  hideLights=true;prepare_hud();
  assert(!needle.guided && !needle.focus && needle.active);
  hideLights=false;
  puts("PASS actual door, post and cache sightlines, stale claim, lamp windows, hints, rewards to plans, nine sets, back and lights off");
}

static int walk_crystals(D seed) {
  generate_world(seed,1,true);
  openpage(PLAY);tracking=0;hideLights=false;
  Player *p=self();
  for(int i=0;i<36 && !p->ground;i++) act_tick((Cmd){.slot=-1});
  assert(p->ground);
  button(4);assert(page==MAP && !cur && !mineMap);
  selectedPlace=CAVES;button(3);assert(mineMap && !vaultPage);
  freeze=0;trigger_edge(1);assert(vaultPage && !vaultRoom);
  button(0);assert(page==PLAY && tracking==VAULT_ROUTE);
  int t=0,turns=0,wait=0;freeze=0;
  for(int j=0;j<HALLS;j++) while(!room_taken(&s,j)) {
    prepare_hud();
    assert(!p->deaths && p->hp>0 && !blocked(p->pos) && tracking==VAULT_ROUTE+j);
    int k=vault_target(j);
    V target=v(k%W+.5f,HALL_Y+1.5f,k/W%W+.5f);
    if(dist(target,eyes(p))<2.9f && below_roost(p) && p->ground) {
      Hit h=look_at(target);
      if(vault_hit(p,h).k==k) {
        Cmd c={.slot=-1,.bits=USE};
        quote_use(p,&c);
        int before=world[k];act_tick(c);
        assert(world[k]!=before);
        wait=0;turns++;
        continue;
      }
      prepare_hud();
    }
    if(++t>2600 || wait>104) {
      printf("STUCK %d %d at %.2f %.2f %.2f aim %d walk %d steps %d/%d %s\n",seed,j,
             p->pos.x,p->pos.y,p->pos.z,k,walkRoute.state,walkRoute.at,walkRoute.count,needle.line);abort();
    }
    if(walkRoute.state==WALK_SEARCH || !needle.guided) {
      wait++;
      act_tick((Cmd){.slot=-1});
      continue;
    }
    V q=walk_aim(p->pos);
    float amount=limit(hypotf(q.x-p->pos.x,q.z-p->pos.z)/.131f,0,1);
    act_tick((Cmd){.slot=-1,.dx=sinf(needle.angle)*amount,.dz=cosf(needle.angle)*amount});
    wait=0;
  }
  assert(turns>=9 && turns<=33 && valid(&s));
  assert(outfit_ready(LAMPLIGHTER) && claimed_rooms(&s)==3);
  for(int slow=0;slow<60;slow++) {prepare_hud(); if(needle.guided)break;act_tick((Cmd){.slot=-1}); }
  if(!needle.guided)printf("Exit walk %d %d %s\n",tracking,walkRoute.state,needle.line);
  assert(tracking==TRACK_PLACE+CAVES && needle.guided);
  int outside=0;
  while(!at_mine_exit(p)) {
    prepare_hud();
    V q=p->pos;
    if(needle.guided) q=walk_aim(p->pos);
    else if(!below_roost(p) && mine_here(p)>=0) {
      MinePlan *m=mine_plan(mine_here(p),WANT_EXIT);
      assert(m->count);q=mine_next(m);
    }
    float amount=limit(hypotf(q.x-p->pos.x,q.z-p->pos.z)/.131f,0,1);
    if(++outside>1000) {
      printf("EXIT STUCK %d at %.2f %.2f %.2f %s\n",seed,p->pos.x,p->pos.y,p->pos.z,needle.line);abort();
    }
    act_tick((Cmd){.slot=-1,.dx=sinf(needle.angle)*amount,.dz=cosf(needle.angle)*amount});
    assert(!blocked(p->pos) && !p->deaths);
  }
  return turns;
}

static void issue_leaves_original(void) {
  State before=s;
  D sum=digest(world,SZ);
  assert(restore_halls(&s,world));
  assert(!memcmp(&s,&before,sizeof s) && sum==digest(world,SZ));
}
static void old_islands(void) {
  generate_world(1701,1,false);
  int edit=idx(40,4,44);
  int old=world[edit];
  world[edit]=old==AIR ? BOARD : AIR;
  issue_leaves_original();
  D blocked=fixture_file(8,PRIMARY,TRAIL_MAGIC);
  const char *error=copy_projects(basepath,8,9,PRIMARY,blocked,0,false,ADD_HALLS);
  assert(error && strstr(error,"X40 Y4 Z44") && empty_slot(basepath,9));
  world[edit]=old;
  State clear=s;
  s.p[1].pos=v(39.5f,4,42.5f);
  assert(!s.p[1].active);
  issue_leaves_original();s=clear;
  s.p[1].mine=1;s.p[1].aim=edit;
  issue_leaves_original();s=clear;
  s.p[1].homeX=40;s.p[1].homeZ=44;s.p[1].homeY=10;
  issue_leaves_original();s=clear;
  s.herd[0].order=POINTING;s.herd[0].home=paw_id(40,4,44);
  issue_leaves_original();s=clear;
  s.anglers[0].timer=1;s.anglers[0].cell=edit;
  issue_leaves_original();s=clear;
  for(int i=0;i<LIGHT_LIMIT-17;i++) world[idx(i%80,40,i/80)]=SUN_E;
  s.lightworks=HAS_LIGHTWORKS;
  issue_leaves_original();
  world[idx((LIGHT_LIMIT-18)%80,40,(LIGHT_LIMIT-18)/80)]=AIR;
  assert(!restore_halls(&s,world));
  refresh_sky();
  assert(lightGrid.count==LIGHT_LIMIT && valid_hall_blocks(&s,world));
  issue_leaves_original();
  generate_world(1701,1,false);
  new_line();refresh_sky();
  s.p[1].inv[STAR]=47;s.vault[LOG]=105;
  put(40,23,44,GLASS);refresh_sky();
  D sum=fixture_file(1,PRIMARY,TRAIL_MAGIC),before=digest(world,SZ);
  front();slot=1;button(0);button(2);
  assert(page==COPY_SLOT && destination==2 && !copyHalls && hall_choice());
  freeze=0;trigger_edge(1);assert(copyHalls);
  paint();grab(basepath,"copy-vaults");
  button(1);button(2);assert(!copyHalls);
  freeze=0;trigger_edge(1);button(0);
  assert(page==CREATE && slot==2 && has_halls(&info) && has_line(&info));
  assert(openworld(basepath,1,1,0)==1 && !has_halls(&s) && digest(world,SZ)==before);
  assert(committedHeader.magic==TRAIL_MAGIC && committedHeader.sum==sum);
  closeworld();
  assert(openworld(basepath,2,1,0)==1 && has_halls(&s) && committedHeader.magic==LIGHT_MAGIC);
  assert(at(40,23,44)==GLASS && s.p[1].inv[STAR]==47 && s.vault[LOG]==105 && valid(&s));
  closeworld();
  fixture_world(1702,0,false,false);
  sum=fixture_file(3,PRIMARY,PREVIOUS_MAGIC);
  assert(copy_projects(basepath,3,4,PRIMARY,sum,0,false,ADD_HALLS) && empty_slot(basepath,4));
  assert(!copy_projects(basepath,3,4,PRIMARY,sum,1,true,ADD_HALLS|ALL_TRAILS));
  assert(openworld(basepath,4,1,0)==1 && W==256 && has_line(&s) && has_halls(&s));
  assert(valid_hall_blocks(&s,world) && s.trails==ALL_TRAILS && valid(&s));
  closeworld();
  puts("PASS copies refuse excavations, offline crew, cot, pet, mining, line and capacity conflicts. Original unchanged. Classic with all trails, rail and vaults expands");
}
static void checkpoint_vaults(void) {
  assert(!open_snapshot(basepath,5,1,6465,-1,0,true));
  assert(has_halls(&s));
  openpage(PLAY);
  solve_vault(1);take_once(1);
  VaultMap m=vault_map(s.seed,2);
  int k=crystal_cell(m.mirror[0],W);
  use_light(self(),k);drive_receivers();
  int old=world[k];
  assert(savegame() && committedHeader.magic==LIGHT_MAGIC);
  closeworld();
  assert(openworld(basepath,5,1,0)==1 && world[k]==old && room_taken(&s,1));
  assert(!room_clear(&s,2) && !room_taken(&s,0));
  solve_vault(2);take_once(2);solve_vault(0);take_once(0);
  command(self(),DRESS,LAMPLIGHTER);
  assert(begin_autosave() && finish_write(true));
  closeworld();
  assert(openworld(basepath,5,1,0)==1 && s.outfit[0]==LAMPLIGHTER && valid_hall_blocks(&s,world));
  assert(claimed_rooms(&s)==3 && s.lightworks==255);
  int n=snapshot(0);
  State t;
  assert(decode(packet+16,n-16,&t,MAGIC));
  t.lightworks&=~(HALL_TAKEN<<2);
  assert(!valid(&t));
  t=s;t.lightworks&=~(HALL_SOLVED<<1);
  assert(!valid(&t));
  world[k]=face_light(world[k],1);
  n=snapshot(0);assert(!decode(packet+16,n-16,&t,MAGIC));world[k]=BEND_N+m.mirror[0].aim;
  world[vault_prize(1,W)]=LIGHT_CACHE;
  n=snapshot(0);assert(!decode(packet+16,n-16,&t,MAGIC));world[vault_prize(1,W)]=EMPTY_CACHE;
  world[vault_door(0,W)+W*W]=DOOR_TOP;
  n=snapshot(0);assert(!decode(packet+16,n-16,&t,MAGIC));world[vault_door(0,W)+W*W]=OPEN_TOP;
  assert(valid(&s) && valid_hall_blocks(&s,world));
  openpage(STYLE);cur=style_row(LAMPLIGHTER);paint();grab(basepath,"lamplighter");
  for(int variant=0;variant<8;variant++) {
    s.railway.kind=variant&1 ? LANTERN_LINE : 0;
    s.cook[0].best[0]=variant&2 ? 1 : 0;
    s.lightworks=variant&4 ? 255 : 3;
    for(int row=0;row<style_count();row++) {
      int id=style_id(row);assert(id>=0 && style_visible(id) && style_row(id)==row);
    }
  }
  closeworld();
  puts("PASS saved half-turns, unlocked outfit, completed vaults, manual and worker saves. Invalid cache, gate, coat and rotations refused");
}

// Replay the host's actual update bytes as a guest. The rejected packet
// checks deliberately inspect both the map and state after each failure.
static void guest_tick(int bytes,bool ok) {
  Peer remote={.id=1,.fd=-1};
  D state=digest((const U*)&s,sizeof s),land=digest(world,SZ);
  client=joined=me=1;
  bool good=handle(&remote,3,packet+16,bytes-16);
  client=joined=me=0;
  assert(ok==good);
  if(!ok) assert(digest((const U*)&s,sizeof s)==state && digest(world,SZ)==land);
}
static void linked_vaults(void) {
  fresh_vaults(700141,1);
  s.p[1].active=1;
  VaultMap m=vault_map(s.seed,2);
  State before=s;
  memcpy(work,world,SZ);
  solve_vault(2);
  State solved=s;
  assert(room_clear(&s,2) && nc>=5);
  D land=digest(world,SZ);
  int n=encode_tick();
  memcpy(world,work,SZ);s=before;refresh_sky();
  // The last change is the top of the door. An omitted top and a
  // forged structural change must both leave the entire client intact.
  U *end=packet+16+5*nc;
  assert(*end==OPEN_TOP);*end=DOOR_TOP;guest_tick(n,false);
  *end=AIR;guest_tick(n,false);
  *end=OPEN_TOP;
  U old=packet[21];packet[21]=ROCK;guest_tick(n,false);packet[21]=old;
  guest_tick(n,true);
  assert(room_clear(&s,2) && digest(world,SZ)==land && !memcmp(&s,&solved,sizeof s));
  int k=vault_prize(2,W),mirror=crystal_cell(m.mirror[0],W);
  nc=0;
  use_vault(s.p+1,k,2);assert(nc==1 && world[k]==EMPTY_CACHE);
  State result=s;
  n=encode_tick();
  world[k]=LIGHT_CACHE;s=solved;refresh_sky();
  packet[21]=LIGHT_CACHE;guest_tick(n,false);
  packet[21]=EMPTY_CACHE;guest_tick(n,true);
  assert(world[k]==EMPTY_CACHE && !memcmp(&s,&result,sizeof s));
  // Late rotor change, reward rollback, invented cache and a dropped
  // hall flag are all illegal even when their prefix is well formed.
  D id=mirror;
  memcpy(packet+17,&id,sizeof id);packet[21]=face_light(world[id],1);
  guest_tick(n,false);
  id=idx(64,30,64);memcpy(packet+17,&id,sizeof id);packet[21]=LIGHT_CACHE;guest_tick(n,false);
  nc=0;s=solved;n=encode_tick();s=result;guest_tick(n,false);
  s.lightworks=HAS_LIGHTWORKS;n=encode_tick();s=result;guest_tick(n,false);
  assert(valid(&s) && valid_hall_blocks(&s,world));
  puts("PASS host and guest gate, paired turns and claim match. Partial door, forged wall, invented cache, stale turn and rollback rejected before edits");
}

int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  setvbuf(stdout,NULL,_IONBF,0);
  strcpy(basepath,argv[1]);
  for(int j=0;j<N;j++) peers[j].fd=-1;
  textures();front();
  bool extended=getenv("LW_VAULT_STRESS")!=NULL;
  old_islands();
  nc=0;checkpoint_vaults();
  budget_and_claims();linked_vaults();sight_and_plans();
  vault_variations(extended ? 256 : 18);
  int actions=0,runs=extended ? 64 : 4;
  for(int i=0;i<runs;i++) actions+=walk_crystals(i==3 ? 1750 : i==49 ? 1704 : 1701+i);
  printf("PASS %d camp-to-vault round trips, %d L2 actions without resets, path edits or deaths\n",runs,actions);
  return 0;
}
