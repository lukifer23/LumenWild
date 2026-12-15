#pragma once
// Shared test path. Run the real steering, movement and collision code
// from the depot or a high player-made circuit, with an optional lead cart.
enum { RIDE_DRIVER, RIDE_CHASE, RIDE_PAIR, RIDE_VIADUCT, RIDE_HIGH_PAIR, RIDE_STEPS, RIDE_GUIDE };
static void line_controls(int rider) {
  Cart *c=s.railway.cart+rider;
  if(!c->tie) return;
  int action=CART_FAST;
  if(!c->speed && !s.railway.log[rider].trips) action|=CART_GO;
  if(!c->turn && (c->clock || at_depot(c->tie))) {
    RailSwitch pick=next_switch(c);
    if(pick.suggested)
      action|=(int[]){0,CART_LEFT,CART_RIGHT,CART_AHEAD}[pick.suggested];
  }
  in[rider]=(Cmd){.slot=-1,.op=DRIVE_CART,.item=action};
}
static void line_step(void) {
  line_controls(0);line_controls(1);
  step();
}
static void line_setup(int scene) {
  openpage(PLAY);
  close_builder();
  pattern=tracking=0;
  third=scene==RIDE_CHASE || scene==RIDE_HIGH_PAIR;
  generate_world(1701,1,true);
  assert(expand_world(1,0));
  for(int i=0;i<N;i++) in[i]=(Cmd){.slot=-1};
  Player *p=self();
  if(scene>=RIDE_STEPS) {
    tracking=LINE_ROUTE;
    p->pos=v(70.5f,7,43.5f);p->pitch=-.53f;p->yaw=0;
    if(scene==RIDE_GUIDE) openpage(RAIL_BOOK);
    return;
  }
  bool surface=scene==RIDE_VIADUCT || scene==RIDE_HIGH_PAIR;
  if(surface) {
    for(int x=48;x<=75;x++) for(int z=55;z<=71;z++)
      if(x==48 || x==75 || z==55 || z==71)
        put(x,34,z,(x==65 || z==63) ? SUN_RAIL : RAIL);
    refresh_sky();
  }
  V origin=surface ? v(75.5f,35,69.5f) : v(LINE_X+.5f,LINE_Y,LINE_Z+.5f);
  if(scene==RIDE_PAIR || scene==RIDE_HIGH_PAIR) {
    Player *lead=p+1;
    lead->pos=origin;lead->active=lead->ground=1;lead->yaw=0;
    board_cart(lead);
    assert(riding(1));
    for(int j=0;j<17;j++) line_step();
    assert(dist(lead->pos,origin)>2);
  }
  p->pos=origin;p->ground=1;p->yaw=0;
  board_cart(p);
  assert(riding(0) && valid(&s) && valid_line_blocks(&s,world));
  memset(motion,0,sizeof motion);
  memset(lastMotion,0,sizeof lastMotion);
  cameraTrack.ready=false;
}
