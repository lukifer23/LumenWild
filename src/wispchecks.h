#pragma once
static void push_corners(void) {
  flat();
  int total=0;
  V at=v(96.5f,18.01f,32.5f);
  for(int kind=0;kind<3;kind++) for(int a=-1;a<=1;a+=2)
  for(int b=-1;b<=1;b+=2) for(int cross=0;cross<2;cross++) {
    Mob *m=test_wisp(11,92,32);
    float gap=body(m).radius;
    if(kind==0) { gap+=.5f;put(96,18,32,GLASS); }
    if(kind==1) { gap+=person.radius;s.p[1]=*self();s.p[1].pos=at; }
    if(kind==2) { gap+=body(m).radius;test_wisp(12,at.x,at.z); }
    V start=add(at,v(a*(gap+(cross ? .022f : -.048f)),0,b*(gap+(cross ? -.048f : .022f))));
    float x=cross ? -a : a,z=cross ? b : -b;
    V delta=v(.074246f*x,0,.074246f*z);
    m->pos=start;
    assert(!mob_blocked(m,start) && !mob_blocked(m,add(start,delta)));
    assert(mob_blocked(m,add(start,mul(delta,.5f))));
    land_blow(self(),11,1,9,atan2f(x,-z));
    assert(!dist(start,m->pos) && m->hp==2);
    put(96,18,32,AIR);s.p[1].active=0;s.crit[12].hp=0;
    land_blow(self(),11,1,9,atan2f(x,-z));
    assert(fabsf(dist(m->pos,start)-.945f)<.001f && m->hp==1);
    total++;
  }
  puts("PASS 24 grazing knockback paths, glass, second traveler, other wisp and full movement once clear");
  assert(total==24);
}
static void afterglow(void) {
  flat();
  Player *p=self();
  p->pitch=-.26f;
  Mob *a=test_wisp(11,96.5f,37.6f),*b=test_wisp(12,94.7f,38.1f);
  test_wisp(13,98.3f,38.1f);test_wisp(14,96.5f,42.1f);
  put(97,19,39,GLASS);put(97,18,39,GLASS);
  command(p,TUNE,GALE_BELL);
  resume_combat();
  unsigned before=emitted,count=hitCues;
  s.tick++;
  mine(p,aim(p));
  combat_feedback(true);
  assert(a->hp==1 && b->hp==1 && p->cool==13);
  for(int i=11;i<=14;i++) assert(wispPoses[i].loss==(i<=12 ? 2 : 0));
  assert(hitCues==count+1 && emitted==before+24);
  Mob q=*b;
  poseFraction=.1f;
  assert(wisp_pose(lens(p),&q,12)==1 && !dist(q.pos,b->pos));
  poseFraction=1;
  for(int repeat=0;repeat<5;repeat++) combat_feedback(true);
  assert(emitted==before+24 && hitCues==count+1);
  liveEffects=true;
  take("bell-impact");
  liveEffects=false;poseFraction=1;
  for(int i=1;i<=8;i++) {
    s.tick++;
    combat_feedback(true);
    q=*a;
    assert(fabsf(wisp_pose(lens(p),&q,11)-(8-i)*.125f)<.001f);
  }
  // Second sweep takes two wisps down. The two sheltered ones are intact.
  *a=(Mob){.kind=2,.pos=v(96.5f,18.01f,37.6f),.hp=1};
  *b=(Mob){.kind=2,.pos=v(94.7f,18.01f,38.1f),.hp=1};
  p->cool=0;
  resume_combat();s.tick++;mine(p,aim(p));
  combat_feedback(true);
  assert(!a->hp && !b->hp && !wispPoses[11].seen && !wispPoses[12].seen);
  assert(hitCues==count+2 && emitted==before+24+52);
  assert(p->inv[STAR]==4 && s.crit[13].hp==3 && s.crit[14].hp==3);
  p->hurt=0;damage(p,2,WISP);
  unsigned pain=hurtCues;
  lastHit[0]=lastPain=0;
  resume_combat();
  combat_feedback(true);
  for(int j=0;j<LEN(motes);j++) assert(!motes[j].color);
  assert(hitCues==count+2 && pain==hurtCues && emitted==before+76);
  puts("PASS Bell reaction and sparks on both losses and clears, glass and rear spared, six presents, silent resume");
}
static void glide_check(void) {
  flat();
  Player *p=self();
  Mob *m=test_wisp(11,94.5f,37.6f);
  m->a=PI-.04f;
  resume_combat();
  m->a=-PI+.04f;
  m->pos.x+=.08f;
  s.tick++;
  combat_feedback(true);
  State expected=s;
  for(int j=0;j<=8;j++) {
    Mob q=*m;
    poseFraction=j*.125f;
    assert(!wisp_pose(lens(p),&q,11));
    assert(fabsf(q.pos.x-(94.5f+.01f*j))<.0001f);
    assert(fabsf(fabsf(q.a)-PI)<.041f && !terrain_overlap(q.pos,body(m)));
  }
  assert(!memcmp(&s,&expected,sizeof s));
  // A diagonal step round a brick can be valid at each endpoint but
  // cut into the corner between them. Keep the resolved position.
  put(94,18,38,BRICK);
  m->pos=v(95.27f,18.01f,37.69f);
  assert(terrain_overlap(m->pos,body(m)));
  m->pos.z=37.67f;
  assert(!terrain_overlap(m->pos,body(m)));
  resume_combat();
  m->pos.x=95.33f;m->pos.z=37.73f;
  assert(!terrain_overlap(m->pos,body(m)));
  s.tick++;
  combat_feedback(true);
  Mob q=*m;
  poseFraction=.5f;
  assert(!wisp_pose(lens(p),&q,11) && !dist(q.pos,m->pos));
  p->pitch=-.26f;
  m->pos.x=96.13f;m->pos.z=37.6f;
  resume_combat();s.tick++;
  m->pos.x+=.10f;
  combat_feedback(true);
  q=*m;
  poseFraction=.1f;
  assert(!wisp_pose(lens(p),&q,11) && !dist(q.pos,m->pos));
  s.tick+=5;
  m->pos.x+=.07f;
  m->hp--;
  s.impact[0]=(Impact){.target=12,.hitTick=s.tick};
  assert(!watch_wisps(true) && !wispPoses[11].loss);
  q=*m;
  assert(!wisp_pose(lens(p),&q,11) && !dist(q.pos,m->pos));
  s.tick++;
  m->pos.x+=.05f;
  s.seed++;
  watch_wisps(true);
  q=*m;
  assert(!wisp_pose(lens(p),&q,11) && !dist(q.pos,m->pos));
  watch_wisps(false);
  assert(!wispPoses[11].seen);
  poseFraction=1;
  puts("PASS spirit interpolation, yaw wrap, aim ray and brick corner, skipped ticks, seed and menu reset");
}
static void rhythm_check(void) {
  for(int i=0;i<4;i++) for(int echo=0;echo<=1;echo++) {
    flat();
    Player *p=self();
    s.hunt.won=echo<<ECHO;
    s.journey.charm[0].equipped=i;
    Mob *m=test_wisp(11,96.5f,37.6f);
    int period=i==STAR_ROD ? 15 : i==GALE_BELL ? 13 : echo ? 7 : 10;
    assert(strike_period(0,false)==10 && strike_period(0,true)==period);
    spirit_strike(p,11);
    assert(p->cool==period && m->hp>0);
    for(int t=0;t<period;t++) {
      p->cool=period-t;
      combat_hud(11,(AimPixel){160,120});
      int ink=0;
      for(int x=121;x<199;x++) ink+=pixels[106][x]==TEAL;
      assert(ink==78*t/period);
    }
  }
  puts("PASS all eight charm and Echo combinations show the exact R2 recovery for every tick");
}
