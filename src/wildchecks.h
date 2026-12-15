#pragma once
static void return_checks(void) {
  int local=0,away=0,all=0,by[2]={0};
  for(int layout=0;layout<=GEOLOGIES;layout++) {
    generate(7310+layout,0);
    if(layout) assert(expand_world(layout,0));
    s.tick=7100;
    Player *p=self();
    for(int i=0;i<M;i++) s.crit[i].hp=0;
    for(int ox=0;ox<W;ox+=HOME_SIDE) for(int oz=0;oz<W;oz+=HOME_SIDE) {
      s.p[1]=*p;
      s.p[1].pos=v(ox+58.5f,top(ox+58,oz+57),oz+57.5f);
      for(int kind=1;kind<=2;kind++) for(int trial=0;trial<96;trial++) {
        int j=kind==1 ? 0 : FIRST_WISP;
        Mob *m=s.crit+j;
        Mob old={.pos=v(ox+32.5f,18,oz+40.5f),.kind=kind};
        *m=old;
        D before=s.rng,after=before;
        advance_random(&after);advance_random(&after);
        return_wild(m);
        assert(s.rng==after);
        V q=m->pos;
        if(!m->hp) assert(m->wait==60);
        else {
          assert(m->hp==3 && m->wait==(kind==2 ? 16 : 0));
          assert(!mob_blocked(m,q) && get(q)==AIR && !hearth_shelter(q));
          if(kind==1) assert(natural_floor(paw_floor(paw_under(q))));
          else assert(dist(q,s.p[1].pos)>=5 && dist(q,p->pos)>=5);
          if(shore_id(fl(q.x),fl(q.z))==shore_id(ox,oz)) { local++;by[kind-1]++; }
          else away++;
        }
        int hp=m->hp;
        *m=old;s.rng=before;return_wild(m);
        assert(s.rng==after && m->hp==hp && !dist(m->pos,q));
        m->hp=0;
        all++;
      }
      // A clear pad where only the second seat can prohibit a spawn.
      for(int x=ox+16;x<=ox+22;x++) {
        put(x,18,oz+40,GRASS);
        for(int y=19;y<H;y++) put(x,y,oz+40,AIR);
      }
      Mob *m=s.crit+FIRST_WISP;
      s.p[1].pos=v(ox+16.5f,19,oz+40.5f);
      assert(!settle_mob(m,ox+20,oz+40));
      assert(settle_mob(m,ox+21,oz+40));
      assert(!dist(m->pos,v(ox+21.5f,19.001f,oz+40.5f)));
    }
  }
  assert(by[0]>2100 && by[1]>2300);
  // Force the entire last quadrant to be unavailable. Then take the
  // remaining ones away too. Retry must be bounded in both cases.
  for(int x=128;x<W;x++) for(int z=128;z<W;z++) put(x,H-1,z,ROCK);
  Mob *m=s.crit+FIRST_WISP;
  int alternatives=0;
  for(int x=128;x<W;x++) if(relocate(m,x,193)) {
    assert((m->pos.x<128 || m->pos.z<128) && !mob_blocked(m,m->pos));
    alternatives++;
  }
  assert(alternatives>0);
  for(int x=0;x<W;x++) for(int z=0;z<W;z++) put(x,H-1,z,ROCK);
  return_wild(m);
  assert(!m->hp && m->wait==60);
  printf("PASS %d deterministic returns on seven maps, %d local, %d other island, %d delayed, five-block clearance for both travelers, covered islands and full sky\n",
         all,local,away,all-local-away);
}
