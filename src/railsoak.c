// Optional headless stress check. Never opens the player's profile.
// cc -std=c11 -O2 -DHEADLESS railsoak.c -lm -o build/railsoak
#define main lumen_entry
#include "main.c"
#undef main

static void island_pair(D seed,int mode,int layout) {
  generate(seed,mode);
  if(layout) assert(expand_world(layout,0));
  State copy=s;
  memcpy(work,world,SZ);
  const char *why=restore_line(&copy,work);
  if(why) fprintf(stderr,"Upgrade refused for %u mode %d layout %d: %s\n",seed,mode,layout,why);
  assert(!why && valid(&copy) && valid_line_blocks(&copy,work));
  for(int j=0;j<M;j++) {
    Mob *g=copy.crit+j;
    if(!g->hp || !dist(g->pos,s.crit[j].pos)) continue;
    assert(g->kind==2 || (g->kind==1 && j<HERD && g->hp<=3 && !copy.herd[j].order));
    int k=idx(fl(g->pos.x),fl(g->pos.y),fl(g->pos.z));
    assert(k>=W*W && k+W*W<SZ && !work[k] && !work[k+W*W] && solid(work[k-W*W]));
    if(g->kind==1) assert(open_pasture(work,k,W));
  }
  generate_world(seed,mode,true);
  if(layout) assert(expand_world(layout,0));
  assert(valid(&s) && valid_line_blocks(&s,world) && !memcmp(world,work,SZ));
  RailMap map=line_map(seed);
  for(int xi=-1;xi<=1;xi+=2) for(int zi=-1;zi<=1;zi+=2) {
    int x=xi<0 ? map.west : map.east,z=zi<0 ? map.north : map.fork;
    for(int side=-1;side<=1;side++) {
      assert(at(x+xi*4,5,z+side)==(side ? TILES : LAMP));
      assert(at(x+side,5,z+zi*4)==(side ? TILES : LAMP));
      assert(at(x+xi*3,5,z+side)==AIR && at(x+side,5,z+zi*3)==AIR);
    }
  }
  for(int j=0;j<M;j++) if(s.crit[j].hp && s.crit[j].pos.y<=12)
    assert(!terrain_overlap(s.crit[j].pos,body(s.crit+j)));
}

// Share the track, but draw the test commands from a separate random
// stream, so simulation changes don't change the input sequence.
static void traffic(void) {
  D rng=120412;
  int busy=0,bends=0,reverse=0,fast=0,checks=0,trips=0;
  enum { ISLANDS_TESTED=96, TICKS=2400 };
  for(int i=0;i<ISLANDS_TESTED;i++) {
    D seed=i ? hash(i+67)%1000000 : 1701;
    generate_world(seed,1,true);
    if(i%5==0) assert(expand_world(i%6+1,0));
    RailMap map=line_map(seed);
    for(int id=0;id<2;id++) {
      Player *p=s.p+id;
      p->active=p->ground=1;
      p->pos=v(LINE_X+.5f,LINE_Y,(id ? map.north : LINE_Z)+.5f);
      p->yaw=id ? PI : 0;
      board_cart(p);
      assert(riding(id));
    }
    for(int j=0;j<TICKS;j++) {
      V before[2];
      for(int id=0;id<2;id++) {
        before[id]=s.p[id].pos;
        D r=advance_random(&rng);
        Cart *c=s.railway.cart+id;
        int action=r%9 ? CART_FAST : 0;
        if(!c->cruise && !c->speed && (r%3 || !j)) action|=CART_GO;
        if((r>>8)%55==0 || (c->stuck==TRACK_BUSY && r%9==2)) {
          action=CART_FLIP;
          reverse++;
        }
        if(r%97==0) action|=CART_BRAKE;
        if(!c->turn && (r>>16)%19==0)
          action|=(int[]){CART_LEFT,CART_RIGHT,CART_AHEAD}[(r>>10)%3];
        in[id]=(Cmd){.op=DRIVE_CART,.item=action,.slot=-1};
      }
      step();
      assert(valid(&s) && valid_line_blocks(&s,world));
      assert(!overlaps(s.p[0].pos,cartBody,s.p[1].pos,cartBody));
      for(int id=0;id<2;id++) {
        Cart *c=s.railway.cart+id;
        V after=s.p[id].pos;
        assert(riding(id) && dist(before[id],after)<.412f);
        assert(!cart_obstacle(s.p+id,after) && c->stuck!=TRACK_BLOCKED);
        busy+=c->stuck==TRACK_BUSY;
        bends+=c->enter!=c->exit;
        fast+=c->speed==CART_TOP;
      }
      if(j%117==0) {
        State again;
        int size=pack(packet,(U*)&s,sizeof s);
        assert(unpack(packet,size,(U*)&again,sizeof again) && !memcmp(&s,&again,sizeof s));
        checks++;
      }
    }
    trips+=s.railway.log[0].trips+s.railway.log[1].trips;
  }
  assert(busy && bends && reverse && fast && trips);
  printf("PASS %d paired ticks, %d busy, %d turning, %d reversals, %d at top speed, %d state checks, %d trips\n",
    TICKS*ISLANDS_TESTED,busy,bends,reverse,fast,checks,trips);
}

int main(int argc,char **argv) {
  const D examples[]={1701,0,1,2,8917,8001,912,42,44,45,46,47};
  if(argc>2 || (argc==2 && strcmp(argv[1],"--sweep"))) return 2;
  int count=argc>1 ? 16384 : 128;
  for(int i=0;i<N;i++) peers[i].fd=-1;
  for(int i=0;i<count;i++) {
    D seed=i<LEN(examples) ? examples[i] : hash(i)%1000000;
    island_pair(seed,i%4,i%11==1 ? i%6+1 : 0);
  }
  printf("PASS %d matching islands, free approaches, clear wildlife and eight bend signs each\n",count);
  traffic();
}
