#define main lumenwild_entry
#include "main.c"
#undef main
static void lay(int i,int x,int y,int z,int m) {
  put(px[i]+x,s.court[i]+y,pz[i]+outward(i)*z,m);
}
// The road test earns every relic through play. These fixtures isolate
// boundary cases that are hard to reproduce on an untouched island.
static void deck(int i) {
  assert(!s.hunt.area);
  for(int x=-6;x<=6;x++) for(int z=-7;z<=7;z++)
    for(int y=-2;y<=6;y++) lay(i,x,y,z,y<0 ? BLOCK : AIR);
  lay(i,0,0,0,LAMP);
  for(int j=0;j<M;j++) if (s.crit[j].kind<=2) s.crit[j].hp=0;
  for(int j=1;j<N;j++) s.p[j].active=0;
  s.p[0].pos=add(altar(i),v(0,0,3));
  s.p[0].yaw=s.p[0].pitch=s.p[0].vy=0;
  s.p[0].hp=s.p[0].food=10; s.p[0].hurt=0;
  s.p[0].ground=1; s.p[0].active=1; s.p[0].fly=0;
  refresh_sky();
}
static void area_checks(void) {
  generate(912,0);
  Player *p=self();
  Hunt *h=&s.hunt;
  for(int i=0;i<4;i++) {
    deck(i);
    assert(!locked_court(i) || boon(i));
    for(int item=-2;item<9;item++) if (item!=i) {
      command(p,CHALLENGE,item);
      assert(!h->area);
    }
    // Seal the summon sites and check that nothing is carved out.
    for(int z=-3;z<=3;z++) for(int x=-1;x<=1;x++) lay(i,x,1,z,BRICK);
    D sum=digest(world,SZ);
    command(p,CHALLENGE,i); assert(!h->area && digest(world,SZ)==sum);
    deck(i);
    command(p,CHALLENGE,i);
    Mob *m=s.crit+GUARDIAN;
    assert(challenging(0) && valid(&s) && visible_mob(m));
    assert(player_contact(p,m->pos) && !mob_blocked(m,m->pos));
    h->phase=RELEASING;
    h->timer=i==FROST ? cast_time[i]-7 : cast_time[i];
    h->origin=add(m->pos,v(0,.9f,0)); h->mark=p->pos;
    V safe=add(p->pos,(V[]){v(0,.75f,0),v(1,0,0),v(2,0,0),v(.82f,0,.82f)}[i]);
    assert(!inside_cast(h,safe));
    assert(exposed_to_cast(h,p->pos));
    lay(i,0,1,outward(i),GLASS);
    assert(!exposed_to_cast(h,p->pos) && attack_target(p,aim(p))<0);
    int hp=p->hp;
    hunt_tick(); assert(p->hp==hp && !h->struck);
    lay(i,0,1,outward(i),OPEN_TOP);
    assert(exposed_to_cast(h,p->pos) && attack_target(p,aim(p))==GUARDIAN);
    hunt_tick(); assert(p->hp==hp-2 && h->struck==1);
    p->hurt=0;
    while(h->phase==RELEASING) hunt_tick();
    assert(p->hp==hp-2 && s.impact[0].cause==GUARDIAN_HIT);
    assert(valid(&s) && h->phase==WEAK);
    int prior=m->hp;
    dig_action(p,aim(p),WISP_ONLY);
    assert(m->hp==prior-2 && h->points[0]==2);
    p->cool=0;
    command(p,CHALLENGE,4+((i+1)%4)); assert(h->area);
    V before=p->pos;
    command(p,CHALLENGE,i+4);
    assert(!h->area && !m->hp && !dist(before,p->pos));
    assert(!h->won && valid(&s));
  }
  puts("PASS all four dodges, glass cover, open doors, health loss once, bonus on a real hit, occupied summon, withdrawal");
}
static void last_chance(void) {
  generate(8678,1);
  int i=PEARL;
  deck(i); Hunt *h=&s.hunt;
  Player *p=self();
  command(p,CHALLENGE,i);
  V feet=p->pos;
  int tries=0;
  while (h->area && tries++<900) {
    step();
    assert(p->hp==10 && valid(&s));
  }
  assert(!h->area && strstr(p->note,"CHANCES") && !h->won && !dist(feet,p->pos));
  command(p,CHALLENGE,i);
  h->age=HUNT_LIMIT-1;
  step(); assert(!h->area && strstr(p->note,"TIME UP"));
  command(p,CHALLENGE,i);
  act_tick((Cmd){.slot=-1,.op=RECALL});
  assert(!h->area && !h->won && p->hp==10 && valid(&s));
  puts("PASS peaceful trial failure and expiry leave player in place, recall stops trial");
}
static void equipment(void) {
  generate(752,0);
  int i=WEIR;
  deck(i);
  Hunt *h=&s.hunt;
  h->entered=h->won=15;
  for(int n=0;n<4;n++) h->best[n]=661+n;
  h->cleared=s.tick;
  Player *p=self();
  Relics *r=&h->relic[0];
  act_tick((Cmd){.slot=-1,.bits=JUMP});
  for(int t=0;t<11;t++) act_tick((Cmd){.slot=-1});
  assert(!p->ground && p->vy<.05f && !r->leap);
  act_tick((Cmd){.slot=-1,.bits=JUMP});
  assert(r->leap && r->burst==15 && p->vy>.22f);
  act_tick((Cmd){.slot=-1});
  float vy=p->vy;
  act_tick((Cmd){.slot=-1,.bits=JUMP});
  assert(p->vy<vy && r->burst==13);
  await_ground();
  act_tick((Cmd){.slot=-1});
  assert(!r->leap);
  command(p,CHALLENGE,i);
  h->phase=WEAK; h->timer=20;
  Mob *m=s.crit+GUARDIAN;
  int hp=m->hp;
  dig_action(p,aim(p),WISP_ONLY);
  assert(m->hp==hp-3 && p->cool==7 && r->echo==12);
  p->cool=0;
  command(p,EQUIP_RELIC,ECHO);
  dig_action(p,aim(p),WISP_ONLY);
  assert(m->hp==hp-5 && p->cool==10);
  assert(!relic_on(0,ECHO) && relic_on(1,ECHO));
  command(p,CHALLENGE,i+4);
  for (int y=-1;y<3;y++) lay(i,0,y,3,SEA);
  for(int t=0;t<2*AIR_TICKS+129;t++) step();
  assert(get(eyes(p))==SEA && !s.anglers[0].airUsed && p->hp==10);
  command(p,EQUIP_RELIC,PEARL);
  for(int t=0;t<2*AIR_TICKS+61;t++) step();
  assert(s.anglers[0].airUsed==AIR_TICKS && p->hp<10);
  command(p,EQUIP_RELIC,PEARL);
  step(); assert(!s.anglers[0].airUsed);
  deck(i);
  p->hp=1; p->inv[BUSH]=2;
  V before=p->pos;
  s.journey.charm[0]=(Charm){.known=4,.equipped=TIDE_WARD};
  damage(p,3,GUARDIAN_HIT);
  assert(p->hp==1 && p->inv[BUSH]==2 && s.journey.charm[0].guard);
  p->hurt=0;
  damage(p,3,GUARDIAN_HIT);
  assert(p->hp==2 && !p->deaths && !dist(before,p->pos) &&
         p->inv[BUSH]==1 && r->briar==BRIAR_WAIT);
  command(p,EQUIP_RELIC,WEIR);
  command(p,EQUIP_RELIC,WEIR);
  p->hurt=0;
  damage(p,3,GUARDIAN_HIT);
  assert(down(0) && p->deaths==1 && p->inv[BUSH]==1 && !dist(before,p->pos));
  assert(s.lastFall[0].cause==GUARDIAN_HIT && valid(&s));
  openpage(PLAY); paint(); grab(basepath,"fall");
  act_tick((Cmd){.slot=-1,.op=RESPAWN});
  for(int t=0;t<BRIAR_WAIT;t++) relic_tick(p);
  assert(!r->briar && p->hp==10);
  puts("PASS double jump requires a second press, bonus melee, underwater air, ward then berry rescue, cooldown and deliberate respawn");
}
static void resume_tests(void) {
  for(int slot=1;slot<=3;slot++) {
    assert(openworld(basepath,slot,0,577+slot)==0);
    deck(FROST);
    if (slot==2) assert(expand_world_kind(1,LONG_DAYS,false,false));
    if (slot==3) s.journey.charm[0]=(Charm){.known=4,.equipped=TIDE_WARD};
    assert(savegame());
    assert(committedHeader.magic==(slot==1 ? SKY_MAGIC : slot==2 ? COAST_MAGIC : CHARM_MAGIC));
    Head old=committedHeader;
    char a[700]; snprintf(a,sizeof a,"%s.pre33-%08x",savefile,old.sum);
    assert(access(a,F_OK));
    command(self(),CHALLENGE,FROST);
    for(int t=0;t<62;t++) step();
    assert(s.hunt.phase==WINDUP && valid(&s));
    State before=s;
    D check=digest(world,SZ);
    assert(begin_autosave() && finish_write(true)==1 && committedHeader.magic==HUNT_MAGIC);
    State earlier;
    assert(loadfile(a,&earlier)==1 && !earlier.hunt.entered && earlier.seed==s.seed);
    assert(!memcmp(&old,packet,sizeof old));
    for(int t=0;t<42;t++) step();
    assert(openworld(basepath,slot,0,0)==1 && !movedOnLoad && digest(world,SZ)==check);
    assert(!memcmp(&s,&before,sizeof s));
    State bad=s;
    bad.hunt.area=5; assert(!valid(&bad));
    bad=s; bad.hunt.phase=99; assert(!valid(&bad));
    bad=s; bad.hunt.mark.x=NAN; assert(!valid(&bad));
    bad=s; bad.hunt.relic[3].off=8; assert(!valid(&bad));
    bad=s; bad.hunt.party=0; assert(!valid(&bad));
    bad=s; bad.crit[GUARDIAN].hp++; assert(!valid(&bad));
    assert(savegame() && savegame() && loadfile(a,&earlier)==1 && !memcmp(&old,packet,sizeof old));
    closeworld();
  }
  puts("PASS v7 v8 v9 upgrades, exact v10 mid-cast recovery on 128 and 256, archive survives rotation, malformed state rejected");
}
static void shared_relics(void) {
  int i=ECHO;
  assert(!openworld(basepath,4,1,903));
  deck(i); Hunt *h=&s.hunt;
  Player *owner=self(),*guest=s.p+1;
  Mob *m=s.crit+GUARDIAN;
  *guest=*owner;
  guest->pos.x+=.95f;
  command(guest,CHALLENGE,i);
  int original=m->hp;
  land_blow(owner,GUARDIAN,5,8,0);
  assert(m->hp==original && !challenging(0) && challenging(1));
  h->phase=WINDUP; h->timer=3;
  h->origin=add(m->pos,v(0,.92f,0)); h->mark=owner->pos;
  command(owner,CHALLENGE,i);
  assert(h->party==3 && h->struck==1 && m->hp==original+22 && valid(&s));
  while(h->phase!=WEAK) hunt_tick();
  assert(h->vitality[0]==3 && !s.impact[0].cause);
  command(owner,CHALLENGE,i+4);
  command(owner,CHALLENGE,i);
  assert(!challenging(0) && h->roster==3 && h->party==2 && m->hp==original+22);
  command(guest,CHALLENGE,i+4);
  assert(!h->area && !m->hp && !h->won);
  command(guest,CHALLENGE,i);
  command(owner,CHALLENGE,i);
  assert(h->party==3);
  h->struck=2;
  h->vitality[1]=1;
  h->points[1]=2;
  h->relic[1].off=1;
  h->best[0]=500;
  h->entered|=1; h->won=1;
  State before=s;
  assert(valid(&s));
  me=1;
  assert(!crew_copy(5) && !memcmp(&before,&s,sizeof s));
  me=0;
  Peer peer={.id=1,.fd=-1};
  release(&peer);
  assert(!challenging(1) && challenging(0) && valid(&s));
  assert(savegame());
  assert(openworld(basepath,5,1,0)==1 && valid(&s));
  assert(h->party==1 && h->struck==1 && h->vitality[0]==1 && h->points[0]==2 && h->relic[0].off==1);
  assert(!dist(s.p[0].pos,before.p[1].pos) && !s.p[1].active);
  m->hp=1;
  int score=self()->score;
  land_blow(self(),GUARDIAN,1,0,0);
  assert(!h->area && h->won==3 && self()->score==score+200);
  command(self(),CHALLENGE,i);
  m->hp=1; h->age=900;
  land_blow(self(),GUARDIAN,1,0,0);
  assert(!h->area && h->won==3 && self()->score==score+200 && h->best[i]==1);
  assert(valid(&s) && savegame());
  assert(openworld(basepath,4,1,0)==1 && challenging(0) && h->vitality[0]==3 && valid(&s));
  closeworld();
  puts("PASS guest first, late join immunity, no rejoin exploit, disconnect, guest copy becomes owner, single reward, independent records");
}
static void first_trigger(void) {
  generate(676389,1); deck(ECHO); openpage(PLAY);
  Player *p=self(); Hunt *h=&s.hunt;
  int k=court_cell(ECHO,0,0,0);
  look_at(center_of(k));
  assert(aim(p).k==k);
  button(3); assert(page==GUARDIANS);
  button(0); assert(h->area && page==PLAY);
  manualAim=true;
  Cmd c={.slot=-1,.bits=DIG};
  guide_strike(p,&c,-1,false,true);
  assert(c.bits & WISP_ONLY);
  assert(!c.yaw && !c.pit);
  for(int n=0;n<25;n++) dig_action(p,aim(p),DIG);
  assert(!p->mine && world[k]==LAMP);
  manualAim=false;
  stroke=(Stroke){0};
  for(int n=0;n<20;n++) {
    c=(Cmd){.slot=-1,.bits=DIG};
    guide_strike(p,&c,attack_target(p,aim(p)),false,true);
    act_tick(c);
    assert(!p->mine && world[k]==LAMP);
  }
  assert(s.crit[GUARDIAN].hp<h->capacity && stroke.following);
  stroke=(Stroke){0};
  look_at(center_of(k));
  assert(aim(p).k==k && attack_target(p,aim(p))<0);
  c=(Cmd){.slot=-1,.bits=DIG|DOWN};
  guide_strike(p,&c,-1,false,true);
  assert(!(c.bits&CONTACT_MASK));
  p->cool=0;
  while(world[k]==LAMP && p->mine<cost(p,LAMP)) {
    int n=p->mine;
    dig_action(p,aim(p),c.bits);
    assert(p->mine>n || world[k]!=LAMP);
  }
  assert(!world[k]);
  puts("PASS R2 at altar follows the guardian, manual mode holds still, ordinary miss leaves build intact, crouch plus R2 mines");
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<540 && !mkdir(argv[1],0700));
  for(int j=0;j<N;j++) peers[j].fd=-1;
  strcpy(basepath,argv[1]); textures(); front();
  area_checks(); last_chance(); equipment(); resume_tests(); shared_relics(); first_trigger();
}
