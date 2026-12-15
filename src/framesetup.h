#pragma once
// Shared worlds for the offscreen renderer tests and the physical
// frame pacing run. All geometry is built in memory.
// 0 is a close conversation, 1..6 are the six courses, then a high
// crossing.
static void visit_port(int scene) {
  generate(1701,0);
  assert(expand_world(scene>3 && scene<=6 ? 2 : 1,0));
  Player *p=self();
  int i=scene ? (scene-1)%3 : 0;
  command(p,FERRY,i+1);
  third=false;
  if(!scene) {
    V q=s.cloud.guide[i].pos;
    p->pos=add(q,v(0,0,-1.16f)); p->pitch=-.21f;
    return;
  }
  command(p,SKY_TRIP,i+1);
  assert(aloft(me));
  Tile c=cloud_center(i);
  switch(port_kind(i)) {
    case SAFFRON: {
      CloudRun *r=s.cloud.run;
      r->dial[0]=0; r->dial[1]=1; r->dial[2]=3; r->marks=3;
      p->pos=deck_point(c,(Tile){-6,4},36);
      break;
    }
    case GLACIER: in[0]=(Cmd){.slot=-1,.dx=1}; break;
    case FEN: third=true; break;
    case REEF: p->pos=deck_point(c,(Tile){-2,4},33); p->pitch=0; break;
    case JADE_HILLS: third=true; break;
    case CINDER_RIFT: p->pos=deck_point(c,(Tile){-8,7},36); break;
  }
  assert(!blocked(p->pos));
}
// Scripted fishing and personal building scenes. The log and full
// display cases deliberately fill the screen for the entire sample.
static void tide_setup(int scene) {
  if(page!=PLAY || draftMode) openpage(PLAY);
  close_builder();
  draftMode=HAND_FREE;
  third=false;
  if(scene==5) { visit_port(4); return; }
  generate(1701,1);
  assert(expand_world(1,0));
  Player *p=self();
  if(scene==0) {
    p->pos=v(65.63f,18,83.4f);
    p->slot=6;p->pitch=-.288f;
    p->yaw=1.973f;
    p->inv[BEAN]=80;
    assert(cast_cell(p,aim(p))>=0);
  } else if(scene==1) {
    p->pos=v(64.5f,13,85.5f);p->pitch=0;
  } else if(scene==2) {
    p->pos=v(188.5f,11.96f,4.5f);p->pitch=.06f;
  } else if(scene==3) {
    p->pos=v(64.5f,18,70.5f);p->pitch=.27f;
    for(int j=0;j<TANK_LIMIT;j++) {
      int x=60+j%8,y=18+2*(j/8),kind=j%7;
      int k=idx(x,y+1,66);
      put(x,y,66,LAMP);put(x,y+1,66,GLASS);
      if (kind>=4) kind=log_kind(kind);
      s.tides.best[kind]=shoal[kind].small;s.tides.landed[kind]++;
      s.tides.tank[j]=k|((kind+1)<<TANK_SHIFT);
    }
  } else if(scene==4) {
    tide_open(GLASSRAY,-1);
  } else if(scene==6) {
    p->pos=v(64.5f,30,72.5f);p->pitch=-.342f;
    for(int x=53;x<77;x++) for(int z=52;z<78;z++)
      for(int y=29;y<H;y++) put(x,y,z,y==29 ? ROCK : AIR);
    p->inv[BOARD]=80;
    build_active();
    draftMode=STAMP_PLAN;
    desk.wide=true;desk.widen=1;
    Design *d=&desk.copy.form;
    *d=(Design){.width=5,.height=3,.length=4};
    for(int y=0;y<3;y++) for(int z=0;z<4;z++) for(int x=0;x<5;x++)
      d->blocks[d->n++]=tile_offset(x,y,z)|(BOARD<<9);
  }
  refresh_sky();
  assert(valid(&s) && valid_tanks(&s,world) && !blocked(p->pos));
}
// Set up a repeatable path near camp on a full 256-wide world. The
// second player and the sealed pen intentionally force two failed
// route searches at once. The den uses the actual construction plan.
static void pasture_setup(int scene) {
  if(page!=PLAY) openpage(PLAY);
  close_builder();
  draftMode=HAND_FREE;
  third=false;
  generate(1701,1);
  assert(expand_world(1,0));
  if(scene==7) return;
  for(int x=43;x<=59;x++) for(int z=61;z<=89;z++)
    for(int y=17;y<H;y++) put(x,y,z,y==17 ? GRASS : AIR);
  Player *p=self();
  p->pos=v(51.5f,18,72.5f);
  p->pitch=-.32f; p->yaw=0;
  for (int i=0;i<3;i++) {
    Mob *m=s.crit+i;
    m->a=PI;
    m->pos=v(51.5f+(i==2 ? -3 : i*3),18,70.5f);
    Bond *b=s.herd+i;
    *b=(Bond){.order=STAYING,.collar=2+i,.walked=TRAIL_FULL};
    snprintf(b->name,sizeof b->name,"%s",i==2 ? "MISO" : i ? "BISCUIT" : "BEE");
  }
  if(!scene) { p->pos.z=71.85f; p->pitch=-.61f; }
  if(scene==1) {
    start_leading(0,0);
    s.herd[0].walked=0;
    in[0].dz=-.94f;
  }
  if(scene==2) {
    p->pos.z=73.5f; p->pitch=-.305f;
    // Make a real search command from three blocks away.
    assert(paw_focus(p)==0);
    care_for(p,care_request(0,SEEK_CACHE,0));
    assert(s.herd[0].order==SEARCHING);
  }
  if(scene==3 || scene==4) {
    p->pos.z=75.5f;p->pitch=.026f;
    Blueprint den=blueprint(GRAZER_DEN);
    for(int i=0;i<3;i++) {
      Mob *m=s.crit+i;
      int x=fl(m->pos.x);
      for(int k=0;k<den.n;k++)
        put(x+den.parts[k].x,18+den.parts[k].y,71-den.parts[k].z,den.parts[k].block);
      m->pos.y=19;
      s.herd[i].order=AT_HOME;
      s.herd[i].home=paw_under(m->pos);
      s.herd[i].gifts=i;
      assert(sheltered_grazer(i));
    }
  }
  if(scene==5) {
    p->pos.z=74.5f;
    p->pitch=-.23f;
    s.p[1]=*p;s.p[1].pos.x+=3;
    for(int x=50;x<=55;x++) for(int z=73;z<=75;z++) if(z!=74 || x==50 || x==55)
      for(int y=18;y<21;y++) put(x,y,z,GLASS);
    for(int i=0;i<2;i++) {
      start_leading(i,i);
      assert(!paw_route(s.crit+i,LEADING,s.p[i].pos,false));
    }
  }
  if(scene==6) {
    assert(paw_focus(p)==0);
    grazer_open(0,false);
  }
  refresh_sky();
  assert(!blocked(p->pos) && valid(&s));
}
