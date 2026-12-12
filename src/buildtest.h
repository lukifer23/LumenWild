#pragma once
// Aim at the support face from camp and place through the regular player tick.
static void build_at(int x, int y, int z, int item) {
  Player *p = self();
  V d = add(v(x + .5f, y - .01f, z + .5f), mul(eyes(p), -1));
  p->yaw = atan2f(d.x, -d.z);
  p->pitch = atan2f(d.y, hypotf(d.x, d.z));
  command(p, EQUIP, item);
  assert(p->belt[p->slot] == item && aim(p).prev == idx(x,y,z));
  int before = p->inv[item];
  in[0] = (Cmd){.slot = -1, .bits = USE};
  step();
  assert(at(x,y,z) == item && p->inv[item] == before - 1);
}
static void build_camp(const char *base) {
  assert(openworld(base, 2, 0, 1701) == 0);
  Player *p = self();
  for (int i = 0; i < 12; i++)
    step();
  // Three-plank counter with lanterns either side of a crafted shared vault.
  for (int x = 63; x <= 65; x++)
    build_at(x, 18, 69, BOARD);
  build_at(63, 19, 69, LAMP);
  build_at(65, 19, 69, LAMP);
  give(p, COPPER, 1);
  command(p, CRAFT, 8);
  build_at(64, 19, 69, CHEST);
  command(p, STORE, BOARD);
  assert(!p->inv[BOARD] && s.vault[BOARD] == 7 && s.deeds[0] == 6);
  assert(savegame());
  D built = digest(world, SZ);
  closeworld();
  assert(openworld(base, 2, 0, 1) == 1 && digest(world, SZ) == built);
  assert(p->belt[0] == CHEST && p->inv[LAMP] == 1 && s.vault[BOARD] == 7);
  command(p, TAKE, BOARD);
  assert(!s.vault[BOARD] && p->inv[BOARD] == 7);
  assert(savegame());
  puts("PASS six aimed placements, lantern counter, craft, vault, reload and take");
}
static void grazer_test(void) {
  generate(1701, 0);
  Player *p = self();
  Mob *m = s.crit;
  m->pos = v(64.5f, 18, 69.5f);
  p->slot = 5;
  p->yaw = PI;
  p->pitch = -.35f;
  s.p[1].active = 1;
  s.p[1].pos = v(64.5f, 18, 70.5f);
  m->a = PI;
  float before = dist(m->pos, p->pos);
  mobs();
  assert(dist(m->pos, p->pos) < before);
  s.p[1].active = 0;
  use(p, aim(p));
  assert(p->inv[WOOL] == 1 && p->inv[BUSH] == 3 && m->wait == 900);
  use(p, aim(p));
  assert(p->inv[WOOL] == 1 && p->inv[BUSH] == 3);
  int k = idx(64, 18, 68);
  world[k] = BUSH;
  p->inv[BUSH] = 997;
  Hit h = aim(p);
  assert(h.k == k && victim(p, h.t) < 0);
  for (int i = 0; i < 7; i++)
    mine(p,h);
  assert(world[k] == BUSH && p->inv[BUSH] == 997);
  p->inv[BUSH]--;
  for (int i = 0; i < 7; i++)
    mine(p,h);
  assert(world[k] == AIR && p->inv[BUSH] == 999);
  puts("PASS grazer lure, feed, cooldown, occlusion and full-stack mining");
}
static void pattern_tests(const char *base) {
  assert(openworld(base, 3, 1, 1701) == 0);
  Player *p = self();
  p->yaw = PI;
  p->pitch = -.5f;
  Hit h = aim(p);
  Plan plan = plan_build(p, h, WALL);
  assert(plan.n == 6 && !plan.error && plan.cells[1] == h.prev);
  D before = digest(world, SZ);
  p->inv[BOARD] = 5;
  use_pattern(p,h,WALL);
  assert(digest(world,SZ) == before && p->inv[BOARD] == 5);
  p->inv[BOARD] = 16;
  s.p[1].active = 1;
  s.p[1].pos = v(63.5f,18.05f,69.5f);
  use_pattern(p,h,WALL);
  assert(digest(world,SZ) == before && p->inv[BOARD] == 16);
  s.p[1].active = 0;
  world[plan.cells[4]] = ROCK;
  use_pattern(p,h,WALL);
  assert(world[plan.cells[0]] == AIR && p->inv[BOARD] == 16);
  world[plan.cells[4]] = AIR;
  merge(&in[0],(Cmd){.bits=USE | (WALL << SHAPE_SHIFT), .slot=-1});
  merge(&in[0],(Cmd){.slot=-1});
  step();
  assert(nc == 6 && p->inv[BOARD] == 10 && s.deeds[0] == 6);
  step();
  assert(nc == 0 && p->inv[BOARD] == 10);
  assert(savegame() && openworld(base,3,1,1)==1);
  for (int i=0; i<plan.n; i++)
    assert(world[plan.cells[i]] == BOARD);
  p->pos.x = 60.5f;
  h = aim(p);
  Plan floor = plan_build(p,h,DECK);
  assert(floor.n == 9 && !floor.error);
  use_pattern(p,h,DECK);
  assert(p->inv[BOARD] == 1 && nc == 9);
  p->inv[LOG] = 7;
  command(p,CRAFT_FIVE,0);
  assert(p->inv[BOARD] == 26 && p->inv[LOG] == 2);
  p->inv[BOARD] = 994;
  command(p,CRAFT_FIVE,0);
  assert(p->inv[BOARD] == 999 && p->inv[LOG] == 1);
  command(p,CRAFT_FIVE,0);
  assert(p->inv[BOARD] == 999 && p->inv[LOG] == 1);
  puts("PASS wall collisions, inventory rollback, merged input, persistence, floor and batch limits");
}
static void settlement_tests(const char *base) {
  assert(openworld(base,4,1,1701)==0);
  Player *p=self();
  p->yaw=PI;
  p->pitch=-.5f;
  Hit h=aim(p);
  int k=h.prev;
  Plan roof=plan_build(p,h,GABLE);
  assert(roof.n==25 && roof.error);
  D before=digest(world,SZ);
  use_pattern(p,h,GABLE);
  assert(before==digest(world,SZ) && p->inv[BOARD]==16);
  use_pattern(p,h,ENTRY);
  assert(world[k]==DOOR && world[k+W*W]==DOOR_TOP && p->inv[BOARD]==14);
  Hit upper={.k=k+W*W,.t=3};
  use(p,upper);
  assert(world[k]==OPEN_DOOR && !solid(world[k]));
  s.p[1].active=1;
  s.p[1].pos=v(k%W+.5f,k/(W*W)+.01f,k/W%W+.5f);
  use(p,upper);
  assert(world[k]==OPEN_DOOR);
  s.p[1].active=0;
  assert(savegame() && openworld(base,4,1,0)==1 && world[k]==OPEN_DOOR);
  use(p,upper);
  assert(world[k]==DOOR);
  p->inv[BOARD]=998;
  for(int i=0;i<7;i++) mine(p,upper);
  assert(world[k]==DOOR && p->inv[BOARD]==998);
  p->inv[BOARD]=14;
  for(int i=0;i<7;i++) mine(p,upper);
  assert(!world[k] && !world[upper.k] && p->inv[BOARD]==16);
  p->pos=v(64.5f,18.01f,63.5f);
  p->yaw=0;
  p->pitch=-.28f;
  p->slot=5;
  assert(victim(p,4)==10);
  use(p,aim(p));
  assert(p->inv[BUSH]==2 && p->inv[SAND]==3);
  p->inv[SAND]=998;
  use(p,aim(p));
  assert(p->inv[BUSH]==2 && p->inv[SAND]==998);
  mine(p,aim(p));
  assert(s.crit[10].hp==3);
  int plot=idx(64,18,68);
  world[plot]=SPROUT;
  assert(outdoors(plot));
  world[plot+2*W*W]=GLASS;
  assert(!outdoors(plot));
  world[plot+2*W*W]=AIR;
  s.tick=3000+hash(s.seed)%1800;
  assert(showers());
  for(int i=0;i<720;i++) step();
  assert(world[plot]==FRUIT);
  puts("PASS door occupancy, double-drop protection, trader barter and rain-fed crop");
}
static void harvest_tests(const char *base) {
  assert(openworld(base,5,0,1701)==0);
  Player *p=self();
  for(int i=6;i<=9;i++) {
    assert(s.crit[i].kind==(i%2 ? BAKER : FARMER));
    assert(!blocked(s.crit[i].pos));
  }
  // A fence and a gap in the floor close all five paths from the porch.
  Mob *sol=s.crit+9;
  for(int x=87;x<=91;x++) change(idx(x,18,63),BOARD);
  change(idx(89,18,63),AIR);
  change(idx(89,17,63),AIR);
  V porch=sol->pos;
  for(int i=0;i<120;i++) step();
  assert(dist(sol->pos,porch)<.001f);
  change(idx(89,17,63),BLOCK);
  for(int x=87;x<=91;x++) change(idx(x,18,63),AIR);
  // A second player with berries should attract grazers, never the baker.
  s.p[1]=*p;
  s.p[1].pos=v(85.5f,18,62.5f);
  s.p[1].slot=5;
  p->pos=v(89.5f,18,63.5f);
  step();
  assert(fabsf(fabsf(sol->a)-PI)<.01f && dist(sol->pos,porch)<.001f);
  s.p[1]=(Player){0};
  spawn(p);
  for(int i=0;i<110;i++) step();
  assert(s.crit[9].pos.z>66);
  s.tick=rain_start()+300;
  for(int i=0;i<190;i++) step();
  assert(s.crit[9].pos.z<63 && storm());
  // Compare exposure at the same storm tick, avoiding a regular hunger tick.
  D t=0;
  for(int day=0;day<10 && !t;day++) {
    s.tick=DAY*day;
    D start=s.tick+rain_start()+300;
    for(D q=start+1;q<start+450;q++)
      if (q%300==0 && q%1050!=0) { t=q-1; break; }
  }
  assert(t);
  for(int mode=0;mode<3;mode++) {
    s.tick=t; p->food=10;
    assert(storm());
    p->inv[COAT]=mode==1;
    p->pos=mode==2 ? v(81.5f,18,59.5f) : v(64.5f,18,66.5f);
    step();
    assert(p->food==(mode ? 10 : 9));
  }
  p->pos=v(64.5f,18,66.5f);
  p->yaw=PI; p->pitch=-.5f;
  p->belt[0]=BRICK;
  p->inv[BRICK]=1;
  Hit h=aim(p);
  use_pattern(p,h,KILN);
  int k=h.prev;
  assert(world[k]==OVEN && !p->inv[BRICK]);
  int boards=p->inv[BOARD];
  bake(p,k);
  assert(world[k]==OVEN && boards==p->inv[BOARD]);
  p->inv[FRUIT]=1;
  bake(p,k);
  bake(p,k);
  assert(world[k]==BAKING && !p->inv[FRUIT] && p->inv[BOARD]==boards-1);
  for(int i=0;i<360;i++) step();
  assert(world[k]==READY);
  p->inv[FOOD]=998;
  bake(p,k);
  assert(world[k]==READY && p->inv[FOOD]==998);
  p->inv[FOOD]=0;
  bake(p,k);
  bake(s.p+1,k);
  assert(world[k]==OVEN && p->inv[FOOD]==2 && !s.p[1].inv[FOOD]);
  p->hp=3; p->food=1;
  in[0]=(Cmd){.slot=-1,.bits=ACT};
  step();
  assert(p->hp>=7 && p->food>=8 && p->inv[FOOD]==1);
  puts("PASS resident schedules, storm shelter, cloak, brick oven, capacity, shared collection and meal");
}
static void project_tests(const char *base) {
  assert(openworld(base,6,1,1701)==0);
  s.tick=2100;
  for(int i=0;i<90;i++) step();
  for(int j=6;j<10;j++) assert(fabsf(s.crit[j].pos.z-64.5f)<.1f);
  Player *p=self();
  p->inv[BLOCK]=4;
  p->inv[GLASS]=2;
  assert(!craft_batches(p,KILN_MOSAIC,true));
  command(p,CRAFT,KILN_MOSAIC);
  assert(!p->inv[TILES] && p->inv[GLASS]==2 && p->inv[BLOCK]==4);
  p->inv[GLASS]=0;
  p->inv[FRUIT]=995;
  exchange(p,&s.crit[6],BLOCK);
  assert(!s.trust[0] && p->inv[BLOCK]==4);
  p->inv[FRUIT]=0;
  exchange(p,&s.crit[6],BLOCK);
  assert(s.trust[0]==1 && !p->inv[BLOCK] && p->inv[FRUIT]==6);
  s.p[1].inv[BLOCK]=4;
  exchange(&s.p[1],&s.crit[6],BLOCK);
  assert(s.p[1].inv[BLOCK]==4 && s.trust[0]==1);
  assert(savegame() && openworld(base,6,0,1)==1 && s.trust[0]==1);
  s.p[1].inv[GLASS]=3;
  exchange(s.p+1,&s.crit[7],GLASS);
  assert(s.trust[0]==2 && s.p[1].inv[WOOL]==2);
  p->inv[FOOD]=2;
  exchange(p,&s.crit[6],FOOD);
  assert(s.trust[0]==3 && p->inv[LAMP]==8 && !s.trust[1]);
  assert(offer(s.crit+6,BUSH).count==9 && offer(s.crit+8,BUSH).count==6);
  assert(offer(s.crit+7,FOOD).count==3 && offer(s.crit+9,FOOD).count==2);
  assert(savegame() && openworld(base,6,0,1)==1 && s.trust[0]==3);
  p->inv[DIRT]=8; p->inv[BOARD]=3; p->inv[SAND]=3;
  command(p,CRAFT,KILN_BRICK);
  assert(!p->inv[BRICK] && p->inv[DIRT]==8);
  p->pos=v(47.5f,18,66.5f);
  int ovenCell=idx(46,18,66);
  assert(world[ovenCell]==OVEN);
  world[ovenCell]=BAKING;
  command(p,CRAFT,KILN_GLASS);
  assert(!p->inv[GLASS] && p->inv[SAND]==3);
  world[ovenCell]=OVEN;
  command(p,CRAFT,KILN_GLASS);
  command(p,CRAFT_FIVE,KILN_BRICK);
  assert(p->inv[BRICK]==16 && p->inv[GLASS]==9 && !p->inv[DIRT] && !p->inv[BOARD]);
  p->inv[LOG]=3;
  exchange(p,s.crit+6,LOG);
  exchange(p,s.crit+7,BRICK);
  assert(!p->inv[LOG] && p->inv[BRICK]==12 && p->inv[WOOL]==2 && p->inv[COPPER]==2);
  command(p,CRAFT,10);
  assert(p->inv[BOOTS]==1 && !p->inv[WOOL] && !p->inv[COPPER]);
  s.tick=2900;
  exchange(p,s.crit+7,BRICK);
  assert(!p->inv[COPPER] && p->inv[BRICK]==12);
  assert(savegame() && openworld(base,6,0,1)==1 && self()->inv[BOOTS]==1);
  // Rank three worlds keep their existing friendship trades. A shared
  // fourth commission must be paid exactly once even on the same tick.
  p->inv[BLOCK]=8;
  p->inv[GLASS]=4;
  p->inv[TILES]=990;
  command(p,CRAFT_FIVE,KILN_MOSAIC);
  assert(p->inv[TILES]==990 && p->inv[BLOCK]==8 && p->inv[GLASS]==4);
  p->inv[TILES]=0;
  assert(craft_batches(p,KILN_MOSAIC,true)==2);
  command(p,CRAFT_FIVE,KILN_MOSAIC);
  assert(p->inv[TILES]==20 && !p->inv[BLOCK] && !p->inv[GLASS]);
  p->inv[COPPER]=996;
  exchange(p,s.crit+7,TILES);
  assert(s.trust[0]==3 && p->inv[TILES]==20);
  p->inv[COPPER]=0;
  s.p[1].inv[TILES]=8;
  exchange(p,s.crit+7,TILES);
  exchange(s.p+1,s.crit+7,TILES);
  assert(s.trust[0]==4 && p->inv[TILES]==12 && p->inv[COPPER]==4);
  assert(s.p[1].inv[TILES]==8 && !s.p[1].inv[COPPER]);
  assert(offer(s.crit+6,BUSH).count==9 && offer(s.crit+7,FOOD).count==3);
  assert(!night_market(0) && offer(s.crit+6,TILES).pay!=TILES);
  s.tick=7200;
  assert(night_market(0) && !night_market(1));
  assert(offer(s.crit+6,TILES).pay==TILES && offer(s.crit+8,TILES).pay!=TILES);
  assert(offer(s.crit+7,GLASS).pay==GLASS && offer(s.crit+9,GLASS).pay!=GLASS);
  assert(offer(s.crit+7,ROCK).pay==ROCK && offer(s.crit+7,FOOD).count==3);
  s.tick=DAY+100;
  assert(!night_market(0) && offer(s.crit+7,GLASS).pay!=GLASS);
  s.trust[0]=5;
  assert(!valid(&s));
  s.trust[0]=4;
  assert(valid(&s));
  puts("PASS kiln unlock, batch limits, simultaneous delivery, night offers and dawn closing");
  puts("PASS idle oven recipes, batch quantities, road market to boots, closing time and reload");
  puts("PASS market, shared requests, capacity, duplicate delivery, local friendship rewards and reload");
}

static void site_tests(const char *base) {
  assert(openworld(base,7,1,1701)==0);
  Player *p=self();
  p->yaw=PI;
  p->pitch=-.5f;
  Hit h=aim(p);
  for (int shape=PAVILION;shape<=GREENHOUSE;shape++) {
    Blueprint b=blueprint(shape);
    assert(b.n==(shape==GREENHOUSE ? 24 : 17));
    for (int j=1;j<ITEMS;j++) if (b.cost[j]) p->inv[j]=b.cost[j];
    Plan lot=plan_build(p,h,shape);
    assert(lot.n==b.n && !lot.error);
    int missing=shape==GREENHOUSE ? GLASS : TILES;
    p->inv[missing]--;
    D before=digest(world,SZ);
    use_pattern(p,h,shape);
    assert(digest(world,SZ)==before && p->inv[BOARD]==b.cost[BOARD]);
    p->inv[missing]++;
    merge(in,(Cmd){.slot=-1,.bits=USE | (shape<<SHAPE_SHIFT)});
    merge(in,(Cmd){.slot=-1});
    step();
    assert(nc==b.n);
    for (int j=1;j<ITEMS;j++) if (b.cost[j]) assert(!p->inv[j]);
    for (int j=0;j<lot.n;j++) {
      assert(world[lot.cells[j]]==lot.blocks[j]);
      change(lot.cells[j],AIR);
    }
    nc=0;
  }
  puts("PASS pavilion and greenhouse, missing stock, queued use and exact costs");
  assert(!unlocked(GARDEN));
  s.trust[1]=1;
  assert(unlocked(GARDEN) && !unlocked(BAKEHOUSE));
  s.trust[1]=2;
  assert(unlocked(BAKEHOUSE) && !unlocked(INN));
  p->inv[BOARD]=19;
  p->inv[LAMP]=2;
  p->inv[BED]=1;
  p->inv[CHEST]=1;
  assert(plan_build(p,h,INN).error);
  s.trust[1]=3;
  Plan lot=plan_build(p,h,INN);
  assert(lot.n==23 && !lot.error);
  p->inv[CHEST]=0;
  D before=digest(world,SZ);
  use_pattern(p,h,INN);
  assert(digest(world,SZ)==before && p->inv[BOARD]==19);
  p->inv[CHEST]=1;
  int k=lot.cells[0];
  change(k,ROCK);
  use_pattern(p,h,INN);
  assert(world[k]==ROCK && p->inv[CHEST]==1 && p->inv[BOARD]==19);
  change(k,AIR);
  s.p[1].active=1;
  s.p[1].pos=v(k%W+.5f,k/(W*W),k/W%W+.5f);
  use_pattern(p,h,INN);
  assert(world[k]==AIR && p->inv[CHEST]==1);
  s.p[1].active=0;
  use_pattern(p,h,INN);
  assert(world[k]==BOARD && !p->inv[BOARD] && !p->inv[CHEST] && !p->inv[BED] && !p->inv[LAMP]);
  for(int i=0;i<lot.n;i++) if(lot.blocks[i]==BED) {
    use(p,(Hit){.k=lot.cells[i]});
    spawn(p);
    assert(!blocked(p->pos) && fl(p->pos.y)==19);
  }
  command(p,STORE,BUSH);
  assert(s.vault[BUSH]==4 && !p->inv[BUSH]);
  assert(savegame() && openworld(base,7,0,0)==1 && s.vault[BUSH]==4);
  command(self(),TAKE,BUSH);
  assert(self()->inv[BUSH]==4 && !s.vault[BUSH]);
  puts("PASS trust locks, missing stock, obstruction, teammate, exact debit, indoor spawn and vault reload");
}
