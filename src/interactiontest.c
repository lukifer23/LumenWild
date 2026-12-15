// Exercise the same selector used by the reticle, button handler and
// hardware controller, including overlapping actions on custom tracks.
#define main lumenwild_entry
#include "main.c"
#undef main

static void room(void) {
  generate(1701,1);
  openpage(PLAY);
  next=(Cmd){.slot=-1};
  s.tick=3100;
  for(int x=30;x<=49;x++) for(int z=54;z<=74;z++) for(int y=17;y<=25;y++)
    put(x,y,z,y==17 ? GRASS : AIR);
  for(int i=0;i<M;i++) if(i!=6) s.crit[i].hp=0;
  s.crit[6].pos=v(39.5f,18,63.5f);
  s.crit[6].a=PI;
  self()->pos=v(39.5f,18,66.5f);
  self()->yaw=0;
  self()->pitch=-.04f;
  self()->ttl=0;
}
static int choice(void) {
  Player *p=self(); Hit h=aim(p);
  int i=attack_target(p,h);
  return interaction(p,h,i,i<0 ? cast_cell(p,h) : -1).action;
}
static void across_track(void) {
  room();
  Player *p=self();
  put(39,17,66,RAIL);put(39,17,67,RAIL);
  p->food=2;p->belt[p->slot]=BLOCK;p->inv[BLOCK]=4;
  assert(track_under(p) && choice()==Y_TRADE);
  for(int i=0;i<2;i++) {
    third=i;
    paint(); grab(basepath,i ? "shoulder" : "trader");
    button(3); assert(page==TALK && speaker==6 && !next.op && !(next.bits&ACT));
    button(1); assert(page==PLAY);
  }
  third=0;
  put(39,19,65,GLASS);
  assert(choice()==Y_BOARD && resident_contact(p,aim(p))<0);
  put(39,18,65,LAMP);
  assert(choice()==Y_TANK);
  button(3); assert(page==TIDE_LOG && tide.tank==idx(39,19,65));
  button(1); assert(page==PLAY && !next.op && !(next.bits&ACT));
  put(39,18,65,OPEN_DOOR);put(39,19,65,OPEN_TOP);
  p->pos.z=68.5f; put(39,17,68,RAIL);
  assert(aimed_mob(p,aim(p))<0 && choice()==Y_TRADE);
  button(3); assert(page==TALK && speaker==6); button(1);
  p->pos.z=66.5f;
  put(39,18,65,AIR);put(39,19,65,AIR);
  s.crit[6].hp=0;
  s.crit[0]=(Mob){.kind=1,.hp=3,.pos={39.5f,18,63.5f}};
  p->pitch=-.29f;
  assert(choice()==Y_GRAZER && paw_focus(p)==0);
  button(3);assert(page==COMPANIONS && !next.op);button(1);assert(page==PLAY);
  p->yaw=PI;
  assert(choice()==Y_BOARD);
  button(3);assert(next.op==BOARD_CART && !(next.bits&ACT));
  drive_cart(p,next);assert(riding(0) && p->food==2);
  assert(choice()==Y_NONE);
  button(3);assert(next.op==DRIVE_CART && (next.item&CART_TOOT));
  puts("PASS Y on rails, trade through open door, glass, tank, grazer, turn to board, whistle");
}
static void eat(void) {
  room();
  self()->yaw=PI;
  self()->hp=8;self()->food=6;
  assert(choice()==Y_SNACK);
  button(3);assert(next.bits&ACT);
  act_tick(next);
  assert(self()->hp==10 && self()->food==10);
  begin_ring();
  // Y opens the Watch selector until the first swing. Return to the
  // ring and start it with the same R2 command used by the game.
  button(3);
  assert(on_watch() && watchRun.choosing && !(next.bits&ACT));
  button(2);
  assert(training && !on_watch() && !arena.ticks);
  Cmd strike={.slot=-1,.bits=DIG};
  assert(practice_input(&strike));
  act_tick(strike);ring_progress();
  assert(arena.ticks==1);
  self()->hp=6;self()->food=6;
  int before=self()->inv[BUSH];
  button(3);assert(next.bits&ACT);
  act_tick(next);
  assert(self()->inv[BUSH]==before-1 && self()->hp==8 && self()->food==10);
  front();
  puts("PASS Y still eats in play and in the practice ring");
}
static void orbit(void) {
  room();
  Player *p=self(),cam,old={0}; Mob *m=s.crit+6;
  int selections=0;
  float peak=0,slow=10;
  for(int n=0;n<12;n++) {
    p->pos.z=m->pos.z+.62f+.31f*n;
    p->pitch=-.06f;
    for(int i=-256;i<=256;i++) {
      p->yaw=i*.012f;
      Player before=*p;
      assert(shoulder_view(&cam,p));
      assert(!memcmp(&before,p,sizeof *p));
      if (i>-256) {
        float turn=remainderf(cam.yaw-old.yaw,2*PI);
        peak=fmaxf(peak,turn);slow=fminf(slow,turn);
        assert(dist(old.pos,cam.pos)<.06f && fabsf(old.pitch-cam.pitch)<.01f);
      }
      old=cam;
      Hit h=aim(p);
      if(aimed_mob(p,h)!=6) continue;
      selections++;
      Lens l=lens(&cam);AimPixel a=aim_pixel(&cam,p,h,m,false);
      V d=add(l.forward,add(mul(l.right,(a.x-160)/focal),mul(l.up,(120-a.y)/focal)));
      float depth=target_range(l.eye,d,m,10);
      assert(depth>0 && body_range(l.eye,d,p->pos,person,depth)<0);
      assert(trace(l.eye,d,depth,BODY_RAY).k<0);
    }
  }
  assert(peak<.021f && slow>.003f && selections>400);
  printf("PASS 6156 shoulder poses, %d projected contacts clear, turns %.3f to %.3f rad\n",selections,slow,peak);
  p->pos=v(39.5f,18,66.5f);p->pitch=p->yaw=0;
  // A close wall behind the head forces a safe first-person fallback.
  for(int i=0;i<4;i++) for(int j=-1;j<=1;j++) put(40,18+i,66+j,GLASS);
  for(int i=0;i<4;i++) put(39,18+i,67,ROCK);
  assert(!shoulder_view(&cam,p) && !memcmp(&cam,p,sizeof *p));
  assert(choice()==Y_TRADE);
  puts("PASS camera blocked by glass and rock keeps interaction and original viewpoint");
}
// Move past a villager while turning toward the four walls and floor.
// The lens can still be converging on the near subject. Check each
// cursor against an independent projection of the selected block face.
static void walls(void) {
  room();
  Player *p=self(),cam;
  for(int i=-6;i<=6;i++) for(int y=18;y<=24;y++) for(int j=-6;j<=6;j++)
    if(abs(i)==6 || abs(j)==6) put(39+i,y,64+j,ROCK);
  int surfaces=0;
  for(int k=0;k<6;k++) for(int j=-8;j<=3;j++) for(int i=-132;i<=132;i++) {
    p->pos=v(39.5f,18,64.12f+k*.475f);p->yaw=i*.024f;p->pitch=j*.14f;
    Hit h=aim(p);
    if(h.k<0 || aimed_mob(p,h)>=0) continue;
    assert(shoulder_view(&cam,p));
    AimPixel a=aim_pixel(&cam,p,h,NULL,false);
    Lens l=lens(&cam);
    V d=add(add(eyes(p),mul(dir(p),h.t)),mul(l.eye,-1));
    float z=dot(d,l.forward);
    assert(z>0 && fabsf(a.x-160-focal*dot(l.right,d)/z)<.501f);
    assert(fabsf(a.y-120+focal*dot(l.up,d)/z)<.501f);
    surfaces++;
  }
  assert(surfaces>13000);
  printf("PASS %d projected wall and floor contacts within half a pixel on both axes\n",surfaces);
}
int main(int argc,char **argv) {
  assert(argc==2 && strlen(argv[1])<560 && !mkdir(argv[1],0700));
  strcpy(basepath,argv[1]);
  for(int i=0;i<N;i++) peers[i].fd=-1;
  textures();front();
  across_track();eat();orbit();walls();
}
