#pragma once
static void save_boundary(void) {
  // Simulate power loss in a private test folder. Both saves are made
  // with a moving stone, first reset and then a slide.
  stand_at(0,64,6,115);
  act_tick(moon_order(0,MOON_AGAIN));
  assert(moon_moving(s.hollow.game) && savegame());
  D sum=committedHeader.sum;
  Hollows backup=s.hollow;
  moon_wait();act_tick(best_moon(0));
  assert(moon_moving(s.hollow.game) && savegame() && committedHeader.sum!=sum);
  D newer=committedHeader.sum;
  Hollows fresh=s.hollow;
  char path[640],pending[650];
  snprintf(path,sizeof path,"%s/isle1.lw",basepath);
  snprintf(pending,sizeof pending,"%s.new",path);
  closeworld();
  assert(!rename(path,pending));
  assert(openworld(basepath,1,1,0)==1 && !badmain && !movedOnLoad);
  assert(newer==committedHeader.sum && !memcmp(&fresh,&s.hollow,sizeof fresh));
  assert(access(pending,F_OK)<0 && errno==ENOENT);
  closeworld();
  assert(!truncate(path,38));
  assert(openworld(basepath,1,1,0)==1 && badmain && !movedOnLoad);
  assert(sum==committedHeader.sum && !memcmp(&backup,&s.hollow,sizeof backup));
  assert(moon_moving(s.hollow.game) && savegame());
  closeworld();
  assert(openworld(basepath,1,1,0)==1 && !badmain && valid(&s) && wings(&s)==3);
  assert(valid_hollows(&s,world) && !memcmp(&backup,&s.hollow,sizeof backup));
  openpage(PLAY);moon_wait();
  puts("PASS interrupted roll, completed .new, truncated primary, previous edition recovery and second reopen");
}
static void floor_checks(void) {
  State saved=s;
  int sites=0,empty=0;
  for(int i=0;i<3;i++) for(int d=105;d<=119;d++) for(int u=50;u<=78;u++)
    for(int y=5;y<=13;y++) if(moon_span(u,y,d)) {
      int k=moon_index(i,u,y,d);
      int m=world[k],replacement=m==AIR ? GLASS : AIR;
      assert(inside_hollow(&s,k) && !change(k,replacement));
      assert(world[k]==m && dig_limit(self(),k));
      assert(m==AIR || (moon_tile(m) && !build_surface(m)));
      sites++;empty+=m==AIR;
    }
  assert(valid_hollows(&s,world));
  for(int id=0;id<9;id++) {
    int k=moon_index(id/3,moon_center(id),8,115);
    assert(world[k]==AIR);
    world[k]=GLASS;
    assert(!valid_hollows(&s,world));world[k]=AIR;
    for(int n=0;n<12;n++) {
      State t=s;
      MoonGame *b=t.hollow.game+id;
      switch(n) {
        case 0:b->cell=49;break;
        case 1:b->before=4;break;
        case 2:b->petals=255;break;
        case 3:b->author=N;break;
        case 4:b->from=49;break;
        case 5:b->when=s.tick+1;break;
        case 6:b->revision=0x80000000u;break;
        case 7:b->action=7;break;
        case 8:b->best=moonMaps[id].par-1;break;
        case 9:b->slides=255;break;
        case 10:t.far.trials[id/3]&=~4;break;
        default:t.hollow.built=0;break;
      }
      assert(!valid_moons(&t));
    }
    State t=s;
    MoonGame *b=t.hollow.game+id;
    b->revision--;assert(!moons_continue(&t));
    b->revision++;b->author^=1;assert(!moons_continue(&t));
    b->revision++;b->best=0;assert(!moons_continue(&t));
  }
  // Alternate along an actual opening lane for more moves than fit in
  // the score byte. Continue to a valid goal without wrapping the record.
  stand_at(0,64,6,115);
  MoonGame *b=s.hollow.game;
  const MoonMap *a=moonMaps;
  int d=best_moon(0).item-1;
  for(int j=0;j<321;j++) {
    s.tick+=MOON_SLIDE_TICKS;
    Cmd c=moon_order(0,1+d);
    assert(moon_turn(self(),c) && valid_moons(&s));
    assert(!moon_done(a,*b) && b->slides==min(255,j+1));
    d=(d+2)%4;
  }
  s.tick+=MOON_SLIDE_TICKS;
  assert(moon_turn(self(),moon_order(0,MOON_UNDO)) && valid_moons(&s) && b->slides==254);
  while(!moon_done(a,*b)) {
    s.tick+=MOON_SLIDE_TICKS;
    assert(moon_turn(self(),best_moon(0)) && valid_moons(&s));
  }
  assert(b->best==a->par && b->slides==255);
  s=saved;
  printf("PASS %d protected tiles including %d clear spaces, 108 invalid saves, 27 stale updates, long rolls saturate and undo\n",sites,empty);
}
