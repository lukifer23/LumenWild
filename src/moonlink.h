#pragma once
// Use the receiver and server tick, including held controls on the host.
// Leave the file on disk at its last clean three-colony checkpoint.
static void moon_wait(void) {
  for(int i=0;i<MOON_SLIDE_TICKS;i++) act_tick((Cmd){.slot=-1});
}
static Cmd best_moon(int id) {
  MoonGame *b=s.hollow.game+id;
  U depth[MOON_NODES];
  MoonHint h=moon_route(moonMaps+id,b->cell,b->petals,depth);
  assert(h.direction>=0);
  return moon_order(id,1+moon_direction(h.direction,moon_mirror(&s,id)));
}
static void moon_link(void) {
  Peer peer={.id=1};
  Player *guest=s.p+1;
  stand_at(0,64,6,111);
  Player *p=self();
  p->pitch=0;
  assert(aim(p).k<0);
  freeze=0;button(3);assert(page==MOON_BOARD);
  button(1);p->pitch=-.46f;
  assert(near_moon(add(p->pos,v(0,-.1f,0)))<0);
  assert(near_moon(add(p->pos,v(0,4,0)))<0);
  assert(near_moon(add(p->pos,v(8,0,0)))<0);
  *guest=*p;guest->pos.z+=1;
  assert(near_moon(guest->pos)==0 && !blocked(guest->pos));
  MoonGame *b=s.hollow.game;
  Cmd again=moon_order(0,MOON_AGAIN),bad=again;
  assert(!handle(&peer,2,(U*)&again,BASIC_CMD));
  assert(!handle(&peer,2,(U*)&again,SONG_CMD));
  for(int i=0;i<11;i++) {
    bad=again;
    if(i==0) bad.bits=USE;
    if(i==1) bad.item=-1;
    if(i==2) bad.item=0;
    if(i==3) bad.item=7;
    if(i==4) bad.item=MOON_BOARDS*8+1;
    if(i==5) bad.surface=0x7fffffffu;
    if(i==6) bad.slot=1;
    if(i==7) bad.dx=.5f;
    if(i==8) bad.dz=-1;
    if(i==9) bad.yaw=.1f;
    if(i==10) bad.pit=NAN;
    assert(!handle(&peer,2,(U*)&bad,QUOTED_CMD));
  }
  assert(!in[1].op && valid(&s));
  Cmd other=moon_order(1,MOON_AGAIN);
  assert(!moon_turn(guest,other));
  assert(handle(&peer,2,(U*)&again,QUOTED_CMD));
  act_tick(again);
  assert(b->revision==again.surface+1 && !b->author && !b->slides && b->best);
  moon_wait();
  Cmd a=best_moon(0);
  stand_at(0,64,6,115);
  p->pitch=-1.12f;
  p->yaw=(a.item-1)*PI*.5f+PI*.5f;
  Hit h=aim(p);
  assert(moon_focus(p,h)==0);
  Cmd tap={.slot=-1,.bits=USE};quote_use(p,&tap);
  assert(check_use(p,h,tap));
  assert(handle(&peer,2,(U*)&a,QUOTED_CMD));
  act_tick((Cmd){.slot=-1});
  assert(b->author==1 && b->slides==1 && b->revision==a.surface+1 && valid_moons(&s));
  moon_wait();
  assert(!check_use(p,aim(p),tap));
  assert(handle(&peer,2,(U*)&a,QUOTED_CMD));
  act_tick(tap);
  assert(b->revision==a.surface+1 && valid_moons(&s));
  State otherSeat=s;
  switch_owner(&otherSeat,1);
  assert(otherSeat.hollow.game[0].author==0 && valid_moons(&otherSeat));
  switch_owner(&otherSeat,1);
  assert(!memcmp(&s.hollow,&otherSeat.hollow,sizeof s.hollow));
  int score=p->score,score2=guest->score;
  for(int i=1;i<moonMaps[0].par;i++) {
    Cmd slide=best_moon(0);
    assert(handle(&peer,2,(U*)&slide,QUOTED_CMD));
    act_tick(slide);
    assert(!b->author && b->revision==slide.surface+1 && b->slides==i+1);
    moon_wait();
  }
  assert(moon_done(moonMaps,*b) && b->best==moonMaps->par && wings(&s)==3);
  assert(score==p->score && score2==guest->score && !moon_turn(p,moon_order(0,MOON_UNDO)));
  guest->active=0;
  in[1]=(Cmd){.slot=-1};
  puts("PASS floor map at eye level, 13 bad orders, guest replay, simultaneous moves, stale L2, guest copy, no repeat payout");
}
