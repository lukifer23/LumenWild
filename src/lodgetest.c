// Check actual fitted furniture, collisions, room changes and both copies
// of co-op commands. The private plateau leaves the world below intact.
#define LW_BEFORE_UNDERWAY true
#define main lumenwild_entry
#include "main.c"
#undef main
enum { DESK_Y=30 };
static int tile(int dx,int dz,int h) { return idx(64+dx,DESK_Y+h,64+dz); }
static void gaze(Player *p,V pos) {
  V d=add(pos,mul(eyes(p),-1));
  p->yaw=atan2f(d.x,-d.z);p->pitch=atan2f(d.y,hypotf(d.x,d.z));
}
static void stage_room(int file) {
  front();slot=file;
  assert(!open_snapshot(basepath,file,1,1701,0,0,true));
  openpage(PLAY);
  for(int x=54;x<=74;x++) for(int z=54;z<=74;z++)
    for(int y=DESK_Y-1;y<H;y++) put(x,y,z,y==DESK_Y-1 ? ROCK : AIR);
  refresh_sky();nc=0;
  s.trust[0]=3;
  for(int i=0;i<N;i++) in[i]=(Cmd){.slot=-1};
  Player *p=self();
  p->pos=v(64.5f,30.01f,69.5f);p->ground=1;p->vy=0;
  gaze(p,v(64.5f,29.975f,65.5f));
  assert(aim(p).prev==tile(0,1,0));
  Blueprint b=blueprint(INN);
  for(int j=1;j<ITEMS;j++) p->inv[j]=b.cost[j];
  build_or_use(p,aim(p),INN,0);
  assert(nc==b.n && world[tile(-1,0,0)]==BED && world[tile(1,0,0)]==CHEST);
  assert(!p->inv[BOARD] && !p->inv[BED] && !p->inv[CHEST] && !p->inv[LAMP]);
  nc=0;
  p->pos=v(64.55f,30.01f,64.61f);
  gaze(p,v(63.6f,30.57f,64.5f));
  assert(aim(p).k==tile(-1,0,0));
  assert(ready_room(aim(p).k,&(D){0})==ROOM_OK && valid(&s));
}
static Cmd invite(int j) {
  D desk;
  int k=tile(-1,0,0);
  assert(ready_room(k,&desk)==ROOM_OK && lodge_target(self(),aim(self()))==k);
  Cmd c=visit_card(k,j,INVITE_IN,desk);
  host_visit(self(),c);
  assert(s.guests[j].desk==desk && cot_owner(k)==j && desk_owner(tile(1,0,0))==j);
  return c;
}
static Cmd guest_command(int j,int action) {
  return visit_card(tile(-1,0,0),j,action,s.guests[j].desk);
}
static void inspect_room(void) {
  stage_room(1);
  Player *p=self();
  int k=tile(-1,0,0),d=tile(1,0,0),lane=W*W;
  D desk;
  assert(savegame() && committedHeader.magic==LIGHT_MAGIC);
  Head old=committedHeader;
  assert(ready_room(k,&desk)==ROOM_OK);
  Cmd c=visit_card(k,0,INVITE_IN,desk);
  for(int i=0;i<9;i++) {
    int spot=(int[]){k,d,k+lane,d+2*lane,tile(0,0,1),d-lane,d+3*lane,tile(0,0,3),k}[i];
    int block=(int[]){BOARD,AIR,GLASS,SEA,ROCK,AIR,AIR,AIR,ROCK}[i];
    int want=(int[]){ROOM_COT,ROOM_DESK,ROOM_HEAD,ROOM_HEAD,ROOM_PATH,ROOM_BASE,ROOM_ROOF,ROOM_ROOF,ROOM_COT}[i];
    int was=world[spot];
    assert(change(spot,block));
    assert(ready_room(k,&desk)==want);
    host_visit(p,c);
    assert(!lodge_started(&s) && change(spot,was));
  }
  assert(change(k+3*lane,BOARD) && change(d+3*lane,GLASS));
  assert(ready_room(k,&desk)==ROOM_DIM);
  assert(change(tile(0,1,1),LAMP) && ready_room(k,&desk)==ROOM_OK);
  V prev=p->pos;
  p->pos=perch(desk);
  assert(ready_room(k,&desk)==ROOM_BUSY);
  p->pos=prev;
  assert(ready_room(k,&desk)==ROOM_OK);
  Cmd entry=invite(0);
  host_visit(p,entry);assert(s.guests[0].revision==1);
  assert(ready_room(k,&desk)==ROOM_CLAIMED);
  V q=perch(s.guests[0].desk);
  assert(actor_collision(q,person,p,NULL) && !actor_collision(add(q,v(.9f,0,0)),person,p,NULL));
  assert(site_occupant(65,31,64,65,31,64) && !site_occupant(65,32,64,65,32,64));
  assert(player_contact(p,q));
  // Walk into the desk, aim through the guest at a wall and try both
  // triggers. Neither should change the back wall or start a swing.
  gaze(p,add(q,v(0,.54f,0)));
  assert(guest_in_view(p,aim(p))==0 && lodge_target(p,aim(p))==k);
  assert(change(tile(2,0,1),GLASS));
  assert(aim(p).k==tile(2,0,1) && design_obscured(p,aim(p)));
  // A late camera sample can cross the guest's outline without
  // changing the wall block under the reticle. Keep the original ray.
  int high=tile(2,0,2),orig=world[high];
  assert(change(high,GLASS));
  Player before=*p;
  assert(same_focus(p,aim(p),&before));
  bool tested=false;
  for(int i=1;i<=240 && !tested;i++) {
    Player after=before;
    after.pitch=p->pitch+.005f*i;
    Hit a=aim(&before),b=aim(&after);
    if(a.k>=0 && a.k==b.k && a.prev==b.prev && perch_view(&before,a,me)==0 &&
       perch_view(&after,b,me)<0) {
      tested=true;
      assert(!same_focus(&before,a,&after));
    }
    before=after;
  }
  assert(tested && change(high,orig));
  int edits=nc;
  for(int i=0;i<36;i++) { dig_action(p,aim(p),0);use(p,aim(p)); }
  assert(!p->mine && nc==edits && world[tile(2,0,1)]==GLASS);
  gaze(p,add(q,v(0,-.33f,0)));
  assert(aim(p).k==d && guest_in_view(p,aim(p))<0 && lodge_target(p,aim(p))==k);
  assert(valid_rooms(&s,(BlockRead){.blocks=world}));
  assert(!blocked(p->pos) && !player_contact(p,p->pos));
  assert(begin_autosave() && finish_write(true)==1 && committedHeader.magic==LODGE_MAGIC);
  char archive[728];
  snprintf(archive,sizeof archive,"%s.pre47-%08x",savefile,old.sum);
  State prior;
  assert(loadfile(archive,&prior)==1 && !lodge_started(&prior));
  closeworld();front();
  assert(openworld(basepath,1,1,0)==1 && !movedOnLoad && s.guests[0].desk==entry.meeting.desk);
  assert(change(tile(0,1,1),AIR) && !s.guests[0].cot && s.guests[0].revision==2);
  assert(change(tile(0,1,1),LAMP));
  host_visit(p,entry);assert(!s.guests[0].cot);
  gaze(p,v(63.6f,30.57f,64.5f));invite(0);
  assert(change(d,AIR) && !s.guests[0].cot);
  assert(!actor_collision(q,person,p,NULL));
  assert(change(d,SHELF));invite(0);
  assert(savegame() && valid(&s));closeworld();
  puts("PASS Lodge plan, furnished checks, lamp and roof, two triggers, sight, occupancy, shelf, saved guest and archive");
}

static void help_friends(void) {
  stage_room(2);
  Player *p=self();
  int k=tile(-1,0,0);
  assert(!style_visible(INNKEEPER) && !outfit_ready(INNKEEPER) && valid(&s));
  for(int j=0;j<LODGERS;j++) {
    invite(j);
    assert(style_visible(INNKEEPER) && !unlocked(TIDE_WELL+j));
    for(int n=0;n<HOME_ORDERS+EXCHANGES*2;n++) {
      const Wish *w=guest_wish(j);
      assert(w->a && w->na && w->out && w->count && w->a!=w->out && w->b!=w->out);
      assert(w->a<ITEMS || n==1);
      Cmd c=guest_command(j,GRANT_WISH);
      memset(p->inv,0,sizeof p->inv);
      if(n==1) {
        for(int i=0;i<4;i++) assert(change(tile(i-1,3,0),j==CRESS ? DIRT : i<w->nb ? w->b : BOARD));
        assert(!wish_check(p,j).done);
      } else {
        p->inv[w->a]=w->na-1;
        if(w->nb) p->inv[w->b]=w->nb;
      }
      host_visit(p,c);
      assert(s.guests[j].orders==(D)n);
      if(n==1) {
        for(int i=0;i<w->na;i++) {
          int material=w->a;
          if(material==MUSIC_BOX) material=MUSIC_ON;
          if(material==SPROUT && i%3) material=i%3==1 ? BLOOM : FRUIT;
          assert(change(tile(i-1,3,1),material));
        }
        if(j==CRESS) {
          assert(!wish_check(p,j).done && wish_check(p,j).first==4 && !wish_check(p,j).second);
          for(int i=0;i<4;i++) assert(change(tile(i-1,4,0),SEA));
        }
      } else p->inv[w->a]++;
      assert(wish_check(p,j).done);
      p->inv[w->out]=1000-w->count;
      int stash[ITEMS];memcpy(stash,p->inv,sizeof stash);
      host_visit(p,c);
      assert(s.guests[j].orders==(D)n && !memcmp(stash,p->inv,sizeof stash));
      p->inv[w->out]=999-w->count;
      D before=digest(world,SZ);
      host_visit(p,c);
      assert(s.guests[j].orders==(D)n+1 && p->inv[w->out]==999 && before==digest(world,SZ));
      if(n!=1) assert(!p->inv[w->a] && (!w->nb || !p->inv[w->b]));
      int score=p->score;
      p->inv[w->out]=0;
      host_visit(p,c);
      assert(s.guests[j].orders==(D)n+1 && !p->inv[w->out] && score==p->score);
      assert(unlocked(TIDE_WELL+j)==(n+1>=HOME_ORDERS));
      if(n==1) {
        nc=0;
        for(int i=0;i<4;i++) for(int y=0;y<2;y++) assert(change(tile(i-1,3,y),AIR));
        assert(change(k,AIR) && !s.guests[j].desk && s.guests[j].orders==2);
        assert(change(k,BED));invite(j);
      }
      nc=0;assert(valid(&s));
    }
    host_visit(p,guest_command(j,SEE_OFF));
    assert(!s.guests[j].cot && friends_home(&s)==j+1 && unlocked(TIDE_WELL+j));
    assert(outfit_ready(INNKEEPER)==(j+1==LODGERS));
  }
  command(p,DRESS,INNKEEPER);
  assert(s.outfit[0]==INNKEEPER && savegame() && committedHeader.magic==LODGE_MAGIC);
  closeworld();front();
  assert(openworld(basepath,2,0,0)==1 && !movedOnLoad && s.outfit[0]==INNKEEPER && outfit_ready(INNKEEPER));
  for(int j=0;j<LODGERS;j++) assert(unlocked(TIDE_WELL+j) && s.guests[j].orders==9);
  closeworld();
  puts("PASS four lodge stories, persistent room improvements, 24 repeat orders, capacity, duplicate visit, four gifts and Innkeeper");
}

static void lodge_wire(void) {
  stage_room(3);
  Peer peer={.fd=-1,.id=1};
  Player *p=self();
  Cmd c=invite(2);
  for(int n=0;n<=(int)sizeof(Cmd);n++) if(n!=VISIT_CMD) assert(!handle(&peer,2,(U*)&c,n));
  for(int i=0;i<11;i++) {
    Cmd bad=c;
    switch(i) {
      case 0:bad.item=-1;break;
      case 1:bad.item=LODGERS*VISIT_ACTIONS;break;
      case 2:bad.surface=SZ;break;
      case 3:bad.slot=0;break;
      case 4:bad.bits=ACT;break;
      case 5:bad.dx=.75f;break;
      case 6:bad.pit=NAN;break;
      case 7:bad.meeting.desk=0;break;
      case 8:bad.meeting.desk=UINT32_MAX;break;
      case 9:bad.meeting.revision=UINT32_MAX;break;
      case 10:bad.op=0;break;
    }
    assert(!handle(&peer,2,(U*)&bad,VISIT_CMD));
  }
  Cmd order=guest_command(2,GRANT_WISH);
  assert(handle(&peer,2,(U*)&order,VISIT_CMD));
  merge(in+1,(Cmd){.bits=USE|DIG,.slot=5});
  assert(!memcmp(in+1,&order,sizeof order));
  in[1]=(Cmd){.slot=-1};
  for(int n=0;n<17;n++) {
    State bad=s,parsed;
    Lodger *g=bad.guests+2;
    switch(n) {
      case 0:g->revision=0;break;
      case 1:g->revision=UINT32_MAX;break;
      case 2:g->orders=999;break;
      case 3:g->desk=0;break;
      case 4:g->cot=0;break;
      case 5:g->cot=g->desk;break;
      case 6:g->desk=0xffffff;break;
      case 7:g->cot=255;break;
      case 8:g->desk+=65536;break;
      case 9:g->desk+=2;break;
      case 10:g->desk--;break;
      case 11:bad.guests[0]=*g;break;
      case 12:bad.outfit[0]=INNKEEPER;break;
      case 13:g->recipient=1;break;
      case 14:bad.p[0].pos=perch(g->desk);break;
      case 15:g->recipient=UINT32_MAX;break;
      case 16:g->revision=2;break;
    }
    int nbytes=checkpoint_bytes(packet,&bad,world);
    assert(!decode(packet+16,nbytes-16,&parsed,LODGE_MAGIC));
  }
  // A duplicate, delayed or simultaneous visit never pays twice.
  p->inv[BUSH]=6;
  p->inv[WOOL]=0;
  int sum=p->score;
  V start=p->pos;
  p->pos=v(64.5f,30,67.5f);gaze(p,v(63.6f,30.6f,64.5f));
  assert(change(tile(0,2,1),GLASS));assert(aim(p).k==tile(0,2,1));
  host_visit(p,order);assert(!p->inv[WOOL]);
  assert(change(tile(0,2,1),AIR));
  p->pos=start;gaze(p,v(63.6f,30.6f,64.5f));
  s.p[1].pos=v(64.55f,30.01f,63.72f);s.p[1].active=1;
  gaze(s.p+1,v(63.6f,30.7f,64.42f));
  assert(!blocked(s.p[1].pos) && lodge_target(s.p+1,aim(s.p+1))==tile(-1,0,0));
  s.p[1].inv[BUSH]=4;
  int prior=s.p[1].inv[WOOL];
  in[0]=in[1]=order;
  step();
  assert(s.guests[2].orders==1 && s.guests[2].recipient==1);
  assert(p->score==sum+25 && p->inv[BUSH]==4 && p->inv[WOOL]==2);
  assert(s.p[1].inv[WOOL]==prior && s.p[1].inv[BUSH]==4);
  nc=0;
  State before=s;
  me=client=joined=1;
  int k=tile(1,0,0);
  for(int trial=0;trial<6;trial++) {
    nc=0;
    if(trial==0) s.guests[2]=(Lodger){0};
    if(trial==1) s.guests[2].recipient=2;
    if(trial==2) { s.guests[2].orders=0;s.guests[2].revision=3;s.guests[2].recipient=0; }
    if(trial==3) { world[k]=AIR;changes[nc++]=k; }
    if(trial==4) { s.guests[2].revision++;s.guests[2].orders+=3; }
    if(trial==5) { world[k]=AIR;changes[nc++]=k;leave_room(&s.guests[2]); }
    State sent=s;
    int bytes=encode_tick();s=before;world[k]=CHEST;
    assert(handle(&peer,3,packet+16,bytes-16)==(trial==5));
    assert(!memcmp(&s,trial==5 ? &sent : &before,sizeof s));
    assert(world[k]==(trial==5 ? AIR : CHEST));
  }
  me=client=joined=0;s=before;world[k]=CHEST;s.p[1].active=0;
  assert(valid(&s));
  closeworld();
  puts("PASS compact visit guards, 17 malformed saves, wall, two offers in one tick, single payout, atomic room retirement");
}


static void room_navigation(void) {
  stage_room(4);
  Player *p=self();
  D pin=pin_column(&s,me);
  int k=tile(-1,0,0);
  GuestEvents events={0};
  lodge_feedback(&events);
  unsigned prior=emitted;
  button(3);freeze=0;
  assert(page==GUESTBOOK && stay.mode==ROOM_OFFER && stay.j==0);
  button(3);assert(stay.mode==CHECK_ROOM);
  button(1);button(14);button(14);button(14);
  assert(stay.j==CRESS);
  button(0);lodge_feedback(&events);
  assert(stay.mode==ROOM_VISIT && s.guests[CRESS].desk && emitted==prior);
  button(0);assert(notice[0] && !s.guests[CRESS].orders);
  button(3);paint();assert(stay.tasks);
  button(2);assert(stay.mode==ROOM_RELEASE);
  button(0);assert(stay.mode==ROOM_RELEASE);
  button(1);button(1);freeze=0;assert(page==PLAY);
  lodge_feedback(&events);
  assert(emitted==prior+14);
  p->inv[DIRT]=6;
  button(4);button(14);button(14);
  assert(page==MAP && cur==2);
  button(3);freeze=0;
  assert(page==GUESTBOOK && stay.mode==ROOM_DIRECTORY && stay.j==CRESS);
  State before=s;
  for(int i=0;i<LODGERS;i++) { paint();button(14); }
  button(3);paint();button(6);button(0);
  assert(page==MAP && !cur && selectedPlace==GUEST_ROUTE+CRESS && !memcmp(&s,&before,sizeof s));
  Place spot=place(selectedPlace);
  WalkGoal goal=atlas_goal(selectedPlace,spot);
  assert(spot.name && goal.x==63 && goal.z==64 && goal.y==31 && goal.reach==1);
  paint();grab(basepath,"lodge-map");
  button(3);assert(stay.mode==ROOM_DIRECTORY);
  button(2);assert(page==MAP && tracking==TRACK_PLACE+selectedPlace && pin_column(&s,me)==(int)pin);
  button(1);freeze=0;
  assert(page==PLAY && remember_route());tracking=0;
  restore_route(false);assert(tracking==TRACK_PLACE+GUEST_ROUTE+CRESS);
  button(3);freeze=0;button(0);
  assert(stay.mode==ROOM_PAID && s.guests[CRESS].orders==1 && p->inv[DIRT]==3 && p->inv[BEAN]==4);
  button(1);freeze=0;
  assert(savegame());
  Head home=committedHeader;
  Lodger old=s.guests[CRESS];
  closeworld();
  assert(!copy_slot_as(basepath,4,5,PRIMARY,home.sum,1));
  front();
  assert(openworld(basepath,5,1,0)==1 && W==256 && !movedOnLoad && valid_rooms(&s,(BlockRead){.blocks=world}));
  assert(!memcmp(&old,s.guests+CRESS,sizeof old) && cot_owner(tile(-1,0,0))==CRESS &&
         desk_owner(tile(1,0,0))==CRESS && p->inv[BEAN]==4);
  openpage(PLAY);tracking=TRACK_PLACE+GUEST_ROUTE+CRESS;
  button(4);assert(selectedPlace==GUEST_ROUTE+CRESS);
  button(8);paint();assert(chartZoom);button(7);assert(page==CROSSINGS);
  button(1);openpage(PLAY);freeze=0;
  button(3);button(2);button(6);
  assert(page==PLAY && !s.guests[CRESS].cot && s.guests[CRESS].orders==1);
  lodge_feedback(&events);
  assert(!place(GUEST_ROUTE+CRESS).name && !tracking);
  assert(savegame());closeworld();front();
  assert(openworld(basepath,4,1,0)==1 && W==128 && !movedOnLoad && k==tile(-1,0,0));
  assert(committedHeader.sum==home.sum && !memcmp(&old,s.guests+CRESS,sizeof old));
  openpage(PLAY);button(3);assert(stay.mode==ROOM_VISIT);
  int beforeCount=s.guests[CRESS].orders;
  assert(change(tile(1,0,0),AIR));
  room_reply(millis());
  assert(stay.mode==ROOM_MOVED && s.guests[CRESS].orders==(D)beforeCount);
  button(1);assert(page==PLAY);
  closeworld();
  puts("PASS guest register, hints, co-op-safe confirmation, Atlas and route, lamp sparks, 128 to 256 copy, goodbye, original intact");
}


static void build_gift(int shape) {
  front();slot=6+shape-TIDE_WELL;
  assert(!open_snapshot(basepath,slot,1,1701,0,0,true));
  openpage(PLAY);
  for(int x=58;x<71;x++) for(int z=58;z<72;z++)
    for(int y=29;y<H;y++) put(x,y,z,y==29 ? ROCK : AIR);
  refresh_sky();nc=0;
  for(int n=0;n<N;n++) in[n]=(Cmd){.slot=-1};
  s.guests[shape-TIDE_WELL]=(Lodger){.orders=3,.revision=5};
  Player *p=self();
  p->pos=v(64.5f,30.01f,69.5f);p->ground=1;p->vy=0;
  gaze(p,v(64.5f,29.975f,65.5f));
  Blueprint b=blueprint(shape);
  memset(p->inv,0,sizeof p->inv);
  for(int j=1;j<ITEMS;j++) p->inv[j]=b.cost[j];
  assert(use_material(required_material(shape)));
  use_shape(shape,b.n+2*(shape==SUN_ORGAN));
  for(int j=1;j<ITEMS;j++) assert(!p->inv[j]);
  assert(valid(&s));
}
static void gift_checks(void) {
  build_gift(TIDE_WELL);
  Player *p=self();
  p->slot=6;p->inv[BEAN]=2;
  p->pos=v(64.5f,31.02f,65.57f);
  assert(p->belt[p->slot]==BEAN && !blocked(p->pos));
  int pool=tile(0,0,1);
  gaze(p,v(64.5f,31.98f,64.5f));
  assert(cast_cell(p,aim(p))==pool);
  use_shape(SINGLE,0);
  assert(s.anglers[0].cell==pool && p->inv[BEAN]==1);
  while(s.anglers[0].timer>REEL_TICKS) act_tick((Cmd){.slot=-1});
  int kind=s.tides.bag[0].line;
  use_shape(SINGLE,0);
  assert(basket(&s,0,kind)>0);
  for(int i=-1;i<=1;i+=2) {
    int tank=tile(i,-1,1);
    p->pos=v(64.5f+i*2,30.01f,63.51f);
    gaze(p,v(64.5f+i,31.55f,63.5f));
    assert(!blocked(p->pos) && aim(p).k==tank && can_tend(p,aim(p)));
    if(i==1) keep_fish(0,kind,1);
    command(p,TEND_TANK,tank_request(tank,-1,kind));
    assert(tank_fish(tank)==kind);
  }
  assert(valid(&s) && savegame());closeworld();front();
  assert(openworld(basepath,6,1,0)==1 && tank_fish(tile(-1,-1,1))==kind && tank_fish(tile(1,-1,1))==kind);
  closeworld();

  build_gift(SUN_ORGAN);
  int lamp=tile(0,1,2),boxCell=tile(0,-1,1);
  assert(light_control(boxCell) && world[boxCell]==MUSIC_ON);
  p->pos=v(65.5f,31.01f,64.54f);
  gaze(p,v(64.5f,32.48f,65.5f));
  assert(!blocked(p->pos) && aim(p).k==lamp);
  use_shape(SINGLE,3);
  assert(!light_control(boxCell) && world[boxCell]==MUSIC_BOX);
  assert(look_at(v(64.5f,31.21f,63.5f)).k==boxCell);
  inscribe(p,(Cmd){.op=WRITE_SONG,.item=GLASS_SONG,.surface=boxCell,.slot=-1,.song=song_example(2,0)});
  assert(s.songs[GLASS_SONG].revision==1);
  gaze(p,v(64.5f,32.48f,65.5f));
  use_shape(SINGLE,1);use_shape(SINGLE,1);use_shape(SINGLE,3);
  assert(light_control(boxCell) && world[boxCell]==MUSIC_ON);
  assert(valid(&s) && savegame());closeworld();

  build_gift(SONGBIRD);
  assert(world[tile(1,0,0)]==SHELF);
  p->pos=v(64.55f,30.01f,64.61f);
  gaze(p,v(63.6f,30.57f,64.5f));invite(NOLL);
  assert(s.guests[NOLL].desk && savegame());closeworld();

  build_gift(HERB_RANGE);
  int fruit=tile(0,1,1);
  p->pos=v(64.5f,30.01f,66.57f);
  gaze(p,v(64.5f,31.51f,65.5f));
  assert(watered(fruit) && aim(p).k==fruit);
  grow(fruit);grow(fruit);
  assert(world[fruit]==FRUIT);
  use_shape(SINGLE,1);
  assert(p->inv[FRUIT]>0);
  p->inv[BOARD]=1;
  int oven=tile(-1,1,1);
  gaze(p,v(63.5f,31.52f,65.5f));
  assert(aim(p).k==oven);
  use_shape(SINGLE,1);
  assert(world[oven]==BAKING && !p->inv[BOARD]);
  for(int i=0;i<400 && world[oven]!=READY;i++) act_tick((Cmd){.slot=-1});
  assert(world[oven]==READY);
  use_shape(SINGLE,1);
  assert(p->inv[FOOD]>=2 && valid(&s) && savegame());closeworld();
  puts("PASS cast and reel in Tide Well, two live tanks, switch and score on Sun Organ, invite at Nest, harvest and bake on Herb Range");
}

int main(int argc,char **argv) {
  setvbuf(stdout,NULL,_IONBF,0);
  assert(argc==2 && strlen(argv[1])<sizeof basepath && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();tune();front();
  inspect_room();
  help_friends();
  lodge_wire();
  room_navigation();
  gift_checks();
  return 0;
}
