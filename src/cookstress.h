#pragma once
// Rebuild each material and sky from the same seed and clock on every
// pass. The first two views differ only in village services. The last
// kitchen is deliberately denser than a generated island.
enum { YARD_PLAIN, YARD_MILL, YARD_RAIN, YARD_FAIR, YARD_TRAY, YARD_WALL,
       YARD_GREEN, YARD_MUSIC, YARD_CLOSE, YARD_GAME, YARD_COUNT };
static void yard_setup(int scene) {
  openpage(PLAY);close_builder();
  pattern=tracking=0;
  third=scene==YARD_RAIN || scene==YARD_FAIR;
  generate_world(1701,1,true);
  assert(expand_world(1,0));
  for(int j=0;j<N;j++) in[j]=(Cmd){.slot=-1};
  if (scene) s.trust[0]=s.trust[1]=scene==YARD_RAIN ? FRIENDS : 4;
  Player *p=self();
  p->pos=v(41.5f,18,68.5f);
  p->pitch=.245f;p->yaw=-.20f;p->ttl=0;
  if(third) {
    p->pos=v(85.5f,18,69.65f);
    p->pitch=.053f;p->yaw=0;
    Player *guest=s.p+1;
    guest->active=1;
    guest->pos=v(87.5f,18,65.5f);
    guest->yaw=-2.84f;guest->pitch=.06f;
    if (scene==YARD_FAIR) {
      s.cook[1]=(Cook){.served=4,.best={4,4,4,4}};
      s.outfit[0]=s.outfit[1]=PASTRY_CHEF;
      s.cook[1].meal=MOON_TART+1;
      s.cook[1].stars=3;
      s.cook[1].left=6300;
    }
    for(int i=8;i<10;i++) s.crit[i].pos.z=scene==YARD_FAIR ? 64.5f : 62.5f;
    put(88,18,66,READY);
  }
  if (scene==YARD_TRAY || scene==YARD_GAME) {
    p->pos=v(44.5f,18,66.5f);
    p->yaw=PI*.5f;p->pitch=-.38f;
    if (scene==YARD_TRAY) put(46,18,66,READY);
    else {
      p->inv[BUSH]=p->inv[FRUIT]=5;
      assert(can_cook(p,aim(p)));
      start_cooking(idx(46,18,66));
      kitchen.order.dish=MOON_TART;
      cook_button(0,millis());
      assert(kitchen.screen==AT_STOVE);
    }
  }
  if(scene==YARD_WALL) {
    p->pos=v(64.5f,30,74.5f);p->pitch=-.37f;p->yaw=0;
    for(int x=56;x<=72;x++) for(int z=63;z<=76;z++) {
      for(int y=29;y<H;y++) put(x,y,z,y==29 ? BLOCK : AIR);
      if (z>=74) continue;
      put(x,30,z,READY);
      put(x,32,z,GLASS);
    }
    refresh_sky();
  }
  if (scene>=YARD_GREEN && scene<=YARD_CLOSE) {
    s.cook[0]=(Cook){.served=4,.best={4,4,4,4}};
    s.favors=15;
    if (scene==YARD_CLOSE) {
      p->pos=v(89.5f,18,65.46f);p->pitch=-.18f;p->yaw=0;
      s.crit[9].pos=v(89.5f,18,64.5f);s.crit[9].a=PI;
    } else {
      // Two rows of complete, active builds. All six foreground
      // fixtures fit within the standard-detail animation radius.
      p->pos=v(64.5f,30,73.5f);p->pitch=scene==YARD_MUSIC ? .35f : .19f;p->yaw=0;
      for(int x=53;x<=75;x++) for(int z=60;z<=76;z++)
        for(int y=29;y<H;y++) put(x,y,z,y==29 ? BLOCK : AIR);
      for(int i=-2;i<=2;i++) for(int j=0;j<2;j++) {
        int shape=scene==YARD_GREEN ? MOSS_MILL : j ? PIE_SHOP : MOON_STAGE;
        Blueprint b=blueprint(shape);
        for(int n=0;n<b.n;n++) {
          int a=b.parts[n].block;
          put(64+3*i+b.parts[n].x,30+b.parts[n].y,70-4*j-b.parts[n].z,
              a==MUSIC_BOX ? MUSIC_ON : a==OVEN ? READY : a==SPROUT ? BLOOM : a);
        }
      }
      refresh_sky();
    }
  }
  assert(valid(&s) && !blocked(p->pos));
  memset(motion,0,sizeof motion);
  memset(lastMotion,0,sizeof lastMotion);
  cameraTrack.ready=false;
}
static D yard_start(int scene) {
  return scene==YARD_RAIN ? rain_start()+330 :
         scene==YARD_FAIR || scene==YARD_WALL || scene==YARD_MUSIC || scene==YARD_CLOSE ? 7200 : 1800;
}
static void yard_view(int scene,float turn) {
  Player *p=self();
  if (scene<=YARD_MILL) p->yaw=-.2f+.48f*sinf(turn);
  else if (scene==YARD_TRAY) p->yaw=PI*.5f+.34f*sinf(turn);
  else if (scene==YARD_GAME) {
    p->yaw=PI*.5f;
    D now=millis();
    if (kitchen.screen==AT_STOVE && pan_in_band(now)) cook_button(0,now);
    if (kitchen.screen==TASTE && now-kitchen.start>TOSS_MS+227) {
      cook_button(1,now);cook_button(0,now);
    }
  } else p->yaw=.39f*sinf(turn);
}
