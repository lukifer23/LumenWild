#pragma once
// A new Haven island, driven only by normal 30 Hz player commands.
// No edits to the player, world or random state between ticks.
static void act_tick(Cmd c) {
  in[0] = c;
  step();
}
static void walk_to(float x,float z) {
  Player *p=self();
  for(int i=0;i<210;i++) {
    float dx=x-p->pos.x,dz=z-p->pos.z, d=hypotf(dx,dz);
    if(d<.01f) return;
    float a=cosf(p->yaw)/fmaxf(.131f,d),b=sinf(p->yaw)/fmaxf(.131f,d);
    act_tick((Cmd){.slot=-1,.dx=a*dx+b*dz,.dz=b*dx-a*dz});
  }
  printf("Seed %u destination %.1f %.1f\n",s.seed,x,z);
  for(int j=0;j<M;j++) if (dist(p->pos,s.crit[j].pos)<3) printf("Nearby %d %.2f %.2f %.2f\n",j,s.crit[j].pos.x,s.crit[j].pos.y,s.crit[j].pos.z);
  printf("Stopped at %f %f %f\n",p->pos.x,p->pos.y,p->pos.z);
  assert(0);
}
static Hit look_at(V target) {
  Player *p=self();
  for(int i=0;i<4;i++) {
    V d=add(target,mul(eyes(p),-1));
    float yaw=remainderf(atan2f(d.x,-d.z)-p->yaw,2*PI);
    float pitch=atan2f(d.y,hypotf(d.x,d.z))-p->pitch;
    act_tick((Cmd){.slot=-1,.yaw=limit(yaw,-1,1),.pit=limit(pitch,-1,1)});
    if(fabsf(yaw)<=1 && fabsf(pitch)<=1) break;
  }
  return aim(p);
}
static void harvest_to(int x,int y,int z,float offset,int expected) {
  int k=idx(x,y,z);
  Hit h=look_at(v(x+offset,y+.5f,z+.5f));
  if(h.k!=k) printf("Miss %d %d %d hit %d %d %d\n",x,y,z,h.k%W,h.k/(W*W),h.k/W%W);
  assert(h.k==k && world[k]);
  for(int i=0;i<30 && world[k]!=expected;i++) act_tick((Cmd){.slot=-1,.bits=DIG});
  assert(world[k]==expected);
}
static void harvest(int x,int y,int z,float offset) {
  harvest_to(x,y,z,offset,AIR);
}
static void furnish(int x,int y,int z,int item,V support) {
  Player *p=self();
  if(p->belt[p->slot]!=item) act_tick((Cmd){.slot=-1,.op=EQUIP,.item=item});
  Hit h=look_at(support);
  if(h.prev!=idx(x,y,z)) printf("Place %d %d %d got %d %d %d\n",x,y,z,h.prev%W,h.prev/(W*W),h.prev/W%W);
  assert(h.prev==idx(x,y,z) && p->belt[p->slot]==item);
  int n=p->inv[item];
  act_tick((Cmd){.slot=-1,.bits=USE});
  if(at(x,y,z)!=item) printf("Failed %d %d %d item %d stock %d %s\n",x,y,z,item,n,p->note);
  assert(at(x,y,z)==item && p->inv[item]==n-(s.mode!=2));
}
static void stack_on(int x,int y,int z,int item) {
  furnish(x,y,z,item,v(x+.5f,y-.01f,z+.5f));
}
#ifndef HEADLESS
static void cabin_view(const char *base,const char *name);
#else
#define cabin_view(base,name) ((void)0)
#endif
static void await_ground(void) {
  for(int i=0;i<60 && !self()->ground;i++) act_tick((Cmd){.slot=-1});
  assert(self()->ground);
}
static void cabin(const char *base) {
  assert(openworld(base,8,1,11790)==0);
  Player *p=self();
  walk_to(64.5f,65.5f);
  for(int x=58;x<=70;x+=12) {
    walk_to(x==58 ? 60.5f : 68.5f,65.5f);
    harvest(x==58 ? 59 : 69,21,65,.5f);
    for(int y=18;y<22;y++) harvest(x,y,65,.5f);
  }
  assert(p->inv[LOG]==8);
  puts("Harvested 8 cedar");
  walk_to(61.31f,65.5f);
  for(int y=17;y>=14;y--) harvest(60,y,65,.13f);
  assert(p->inv[COPPER]==1);
  for(int y=15;y<=17;y++) furnish(60,y,65,DIRT,v(59.99f,y+.35f,65.5f));
  walk_to(60.5f,65.5f);
  for(int z=64;z<=66;z++) {
    walk_to(60.5f,z+.5f);
    harvest(61,17,z,.5f);
    harvest(61,16,z,.5f);
    furnish(61,17,z,p->inv[DIRT] ? DIRT : TILES,v(62.01f,17.5f,z+.5f));
  }
  assert(p->inv[ROCK]==3);
  for(int i=0;i<2;i++) act_tick((Cmd){.slot=-1,.op=CRAFT_FIVE,.item=0});
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=1});
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=8});
  assert(p->inv[BOARD]==50 && p->inv[BLOCK]==4 && p->inv[CHEST]==1);
  puts("Mined copper and 3 stone, crafted 40 planks, 4 cut stone and a vault");
  walk_to(60.5f,69.5f);
  walk_to(64.5f,69.5f);
  for(int y=18;y<=20;y++)
    for(int pass=0;pass<2;pass++)
    for(int x=-2;x<=2;x++) for(int z=-2;z<=2;z++) {
      if(abs(x)!=2 && abs(z)!=2) continue;
      if((abs(x)==2 && abs(z)==2) != (pass==0)) continue;
      if(y==20) {
        await_ground();
        act_tick((Cmd){.slot=-1,.bits=JUMP});
        for(int i=0;i<8;i++) act_tick((Cmd){.slot=-1});
      }
      bool corner=abs(x)==2 && abs(z)==2;
      int item=y==18 && corner ? BLOCK : y==19 && corner && x==2 ? LAMP : BOARD;
      stack_on(64+x,y,69+z,item);
    }
  await_ground();
  // Cut a two-block entrance, side windows, then close the ceiling inward.
  harvest(64,19,67,.5f);
  harvest(66,18,69,.5f);
  harvest(64,19,71,.5f);
  harvest(66,19,69,.5f);
  for(int i=0;i<3;i++) { int x=(int[]){-1,1,0}[i];
    for(int z=-1;z<=1;z+=2)
      furnish(64+x,20,69+z,BOARD,v(64.5f+x,20.1f,69.5f+z*1.51f));
  }
  for(int i=0;i<3;i++) { int x=(int[]){-1,1,0}[i];
    furnish(64+x,20,69,BOARD,v(64.5f+x,20.1f,70.01f));
  }
  stack_on(63,18,70,CHEST);
  stack_on(65,18,70,LAMP);
  walk_to(65.2f,68.45f);
  act_tick((Cmd){.slot=3});
  look_at(v(63.5f,18.5f,70.5f));
  cabin_view(base,"vault");
  int berries=p->inv[BUSH];
  act_tick((Cmd){.slot=-1,.op=STORE,.item=BUSH});
  assert(s.vault[BUSH]==berries && !p->inv[BUSH]);
  walk_to(65.2f,69.5f);
  walk_to(71.5f,69.5f);
  walk_to(71.5f,71.3f);
  look_at(v(64.5f,19.5f,69.5f));
  for(int i=0;i<35;i++) act_tick((Cmd){.slot=3});
  cabin_view(base,"cabin");
  D before=digest(world,SZ);
  assert(savegame() && openworld(base,8,1,0)==1 && !badmain);
  assert(before==digest(world,SZ) && s.vault[BUSH]==berries && self()->inv[BOARD]==3);
  walk_to(71.5f,69.5f);
  walk_to(64.5f,69.5f);
  act_tick((Cmd){.slot=-1,.op=TAKE,.item=BUSH});
  assert(self()->inv[BUSH]==berries && !s.vault[BUSH]);
  printf("PASS cabin, full roof, two windows, 3 lamps, vault deposit, exit, reload, re-entry and withdrawal at tick %u\n",s.tick);
}

// A separate Creative build, using the same bounded movement and aim commands.
static void use_shape(int shape,int count) {
  act_tick((Cmd){.slot=-1,.bits=USE | (shape<<SHAPE_SHIFT)});
  if (nc!=count) printf("Build %d changed %d cells. %s\n",shape,nc,self()->note);
  assert(nc==count);
}
static void lodge(const char *base) {
  assert(openworld(base,7,2,11790)==0);
  act_tick((Cmd){.slot=-1,.bits=FLY});
  Player *p=self();
  walk_to(64.5f,69.5f);
  for(int y=18;y<=19;y++)
    for(int pass=0;pass<2;pass++)
      for(int x=-2;x<=2;x++) for(int z=-2;z<=2;z++) {
        bool corner=abs(x)==2 && abs(z)==2;
        if((abs(x)!=2 && abs(z)!=2) || corner!=(pass==0) || (x==2 && !z)) continue;
        int item=corner ? LOG : y==19 && (!x || !z || x==2) ? GLASS : y==18 ? BLOCK : BOARD;
        stack_on(64+x,y,69+z,item);
      }
  stack_on(63,18,70,CHEST);
  stack_on(63,18,68,BED);
  stack_on(63,19,70,LAMP);
  act_tick((Cmd){.slot=0,.op=EQUIP,.item=BOARD});
  look_at(v(63.5f,17.99f,69.5f));
  use_shape(LIBRARY,1);
  assert(at(63,18,69)==SHELF);
  walk_to(69.5f,69.5f);
  // Use a temporary lintel support, then replace it with a door.
  stack_on(66,18,69,BOARD);
  stack_on(66,19,69,BOARD);
  look_at(v(66.5f,19.5f,69.5f));
  act_tick((Cmd){.slot=-1,.bits=JUMP});
  for(int i=0;i<8;i++) act_tick((Cmd){.slot=-1});
  look_at(v(66.5f,19.99f,69.5f));
  use_shape(GABLE,25);
  await_ground();
  assert(at(64,22,69)==BOARD && at(62,20,69)==BOARD);
  harvest(66,19,69,.5f);
  harvest(66,18,69,.5f);
  act_tick((Cmd){.slot=-1,.op=EQUIP,.item=BOARD});
  look_at(v(66.5f,17.99f,69.5f));
  use_shape(ENTRY,2);
  assert(at(66,18,69)==DOOR && at(66,19,69)==DOOR_TOP);
  walk_to(71.5f,69.5f);
  walk_to(71.5f,71.5f);
  act_tick((Cmd){.slot=-1,.op=EQUIP,.item=BLOCK});
  look_at(v(69.5f,17.99f,71.5f));
  use_shape(STAIRS,6);
  walk_to(67.5f,71.5f);
  assert(fl(p->pos.y)==21);
  walk_to(71.5f,71.5f);
  await_ground();
  walk_to(71.5f,68.3f);
  act_tick((Cmd){.slot=-1,.bits=FLY});
  for(int i=0;i<14;i++) act_tick((Cmd){.slot=-1,.bits=JUMP});
  walk_to(74.2f,69.85f);
  look_at(v(64.5f,20.25f,69.5f));
  for(int i=0;i<75;i++) act_tick((Cmd){.slot=5});
  cabin_view(base,"lodge");
  D before=digest(world,SZ);
  assert(savegame() && openworld(base,7,2,0)==1 && !badmain && digest(world,SZ)==before);
  walk_to(71.5f,69.5f);
  act_tick((Cmd){.slot=-1,.bits=FLY});
  await_ground();
  walk_to(69.5f,69.5f);
  look_at(v(66.5f,18.5f,69.5f));
  use_shape(SINGLE,2);
  walk_to(64.5f,69.5f);
  assert(at(66,18,69)==OPEN_DOOR);
  look_at(v(63.5f,18.5f,69.5f));
  use_shape(SINGLE,0);
  assert(p->ttl);
  cabin_view(base,"reading");
  puts("PASS Creative lodge, shelf, glass, two-sided door, roof, stair ascent, reload and re-entry");
}

// Gather, cook, save mid-bake and barter using a new Haven player's supplies.
static void village_route(const char *base) {
  assert(openworld(base,6,1,1701)==0);
  walk_to(65.5f,66.5f);
  walk_to(65.5f,64.5f);
  walk_to(78.5f,64.5f);
  walk_to(81.5f,64.5f);
  walk_to(81.5f,66.5f);
  Player *p=self();
  int plot=idx(80,18,66);
  act_tick((Cmd){.slot=6});
  walk_to(82.5f,66.5f);
  assert(look_at(v(80.5f,17.97f,66.5f)).prev==plot && watered(plot));
  use_shape(SINGLE,1);
  assert(world[plot]==SPROUT && p->inv[BEAN]==1);
  bool flower=false;
  for(int i=0;i<720 && world[plot]!=FRUIT;i++) {
    act_tick((Cmd){.slot=-1});
    if (!flower && world[plot]==BLOOM) {
      flower=true;
      cabin_view(base,"bloom");
    }
  }
  assert(flower && world[plot]==FRUIT);
  look_at(v(80.5f,18.5f,66.5f));
  use_shape(SINGLE,1);
  assert(p->inv[FRUIT]==3 && p->inv[BEAN]==2);
  walk_to(81.5f,64.5f);
  walk_to(86.5f,64.5f);
  walk_to(86.5f,66.5f);
  int stove=idx(88,18,66);
  for(int batch=0;batch<2;batch++) {
    assert(look_at(v(88.5f,18.5f,66.5f)).k==stove);
    use_shape(SINGLE,1);
    assert(world[stove]==BAKING || world[stove]==BROWNING);
    if (!batch) {
      cabin_view(base,"oven");
      int state=world[stove];
      assert(savegame() && openworld(base,6,1,0)==1 && !badmain);
      assert(world[stove]==state && p->inv[BOARD]==15 && p->inv[FRUIT]==2);
    }
    for(int i=0;i<360 && world[stove]!=READY;i++) act_tick((Cmd){.slot=-1});
    assert(world[stove]==READY);
    use_shape(SINGLE,1);
    assert(p->inv[FOOD]==2*(batch+1) && world[stove]==OVEN);
  }
  walk_to(86.5f,64.5f);
  walk_to(89.5f,64.5f);
  act_tick((Cmd){.slot=0,.op=EQUIP,.item=FOOD});
  look_at(add(s.crit[9].pos,v(0,1,0)));
  assert(victim(p,4)==9);
  use_shape(SINGLE,0);
  assert(p->inv[COPPER]==2 && p->inv[FOOD]==1);
  cabin_view(base,"baker");
  walk_to(85.5f,64.5f);
  walk_to(85.5f,70.5f);
  look_at(v(85.5f,19.5f,60.5f));
  for(int i=0;i<75;i++) act_tick((Cmd){.slot=5});
  cabin_view(base,"village");
  assert(savegame() && openworld(base,6,1,0)==1 && !badmain);
  assert(p->inv[COPPER]==2 && p->inv[FOOD]==1 && p->inv[BOARD]==14);
  puts("PASS village walk, planting, bloom, harvest, oven reload, four pies, barter and saved inventory");
}

// Build from the west approach. Walk beneath the arch onto the raised deck.
static void crossing(const char *base) {
  assert(openworld(base,8,2,1701)==0);
  act_tick((Cmd){.slot=0,.bits=FLY});
  walk_to(58.5f,68.5f);
  look_at(v(61.5f,17.99f,68.5f));
  use_shape(ARCH,13);
  assert(at(61,21,68)==BOARD && at(61,18,66)==BOARD);
  look_at(v(62.5f,17.99f,68.5f));
  use_shape(BRIDGE,25);
  assert(at(66,19,69)==BOARD && at(66,18,68)==BOARD && !at(66,19,68));
  look_at(v(60.5f,17.99f,67.5f));
  use_shape(CLOCKWORK,1);
  look_at(v(60.5f,18.5f,67.5f));
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(strstr(self()->note,"MARKET"));
  look_at(v(60.5f,17.99f,69.5f));
  use_shape(CHIMES,1);
  look_at(v(60.5f,18.5f,69.5f));
  use_shape(SINGLE,1);
  assert(at(60,18,69)==MUSIC_ON);
  walk_to(56.5f,68.5f);
  look_at(v(61.5f,19.5f,68.5f));
  cabin_view(base,"crossing");
  assert(savegame() && openworld(base,8,0,1)==1 && at(60,18,69)==MUSIC_ON);
  walk_to(59.5f,68.5f);
  look_at(v(60.5f,18.5f,69.5f));
  use_shape(SINGLE,1);
  assert(at(60,18,69)==MUSIC_BOX);
  walk_to(65.5f,68.5f);
  assert(self()->pos.y>=19);
  puts("PASS arch, bridge traversal, weather clock, music box toggle and reload");
}

// Earn the plans without seeded stock. Every exchange goes through aiming
// and the normal use input, including after a mid-project reload.
static void deliver(int id,int item) {
  act_tick((Cmd){.slot=0,.op=EQUIP,.item=item});
  assert(self()->belt[0]==item);
  look_at(add(s.crit[id].pos,v(0,1,0)));
  assert(victim(self(),4)==id);
  use_shape(SINGLE,0);
}
static void homestead(const char *base) {
  assert(openworld(base,5,1,1701)==0);
  Player *p=self();
  walk_to(65.5f,66.5f);
  walk_to(65.5f,63.5f);
  deliver(10,BUSH);
  assert(p->inv[SAND]==3);
  walk_to(65.5f,64.5f);
  walk_to(78.5f,64.5f);
  walk_to(85.5f,64.5f);
  for (int z=65;z<=71;z++) {
    walk_to(85.5f,z+.5f);
    harvest(84,17,z,.5f);
    harvest(84,16,z,.5f);
  }
  assert(p->inv[ROCK]==7);
  act_tick((Cmd){.slot=-1,.op=CRAFT_FIVE,.item=1});
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=5});
  assert(p->inv[BLOCK]==8 && p->inv[GLASS]==6);
  walk_to(85.5f,64.5f);
  while (s.tick<2200) act_tick((Cmd){.slot=-1});
  assert(market_hours());
  walk_to(83.5f,64.5f);
  deliver(8,BLOCK);
  assert(s.trust[1]==1 && p->inv[FRUIT]==6);
  assert(savegame() && openworld(base,5,0,0)==1 && s.trust[1]==1);
  walk_to(87.5f,64.5f);
  deliver(9,GLASS);
  assert(s.trust[1]==2 && p->inv[WOOL]==2);
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=13});
  walk_to(83.5f,64.5f);
  deliver(8,FOOD);
  assert(s.trust[1]==3 && p->inv[LAMP]==8 && !s.trust[0]);
  walk_to(73.5f,64.5f);
  walk_to(65.5f,64.5f);
  walk_to(65.5f,65.5f);
  walk_to(64.5f,65.5f);
  act_tick((Cmd){.slot=0,.op=EQUIP,.item=DIRT});
  look_at(v(64.5f,17.99f,67.5f));
  use_shape(GARDEN,9);
  assert(!p->inv[BLOCK] && at(64,18,68)==SEA);
  act_tick((Cmd){.slot=6});
  look_at(v(64.5f,18.99f,67.5f));
  use_shape(SINGLE,1);
  int k=idx(64,19,67);
  assert(world[k]==SPROUT && watered(k));
  for(int i=0;i<730 && world[k]!=FRUIT;i++) act_tick((Cmd){.slot=-1});
  assert(world[k]==FRUIT);
  look_at(v(64.5f,19.5f,67.5f));
  walk_to(61.5f,65.5f);
  walk_to(61.5f,70.5f);
  act_tick((Cmd){.slot=5});
  look_at(v(64.5f,18.7f,68.5f));
  cabin_view(base,"garden");
  walk_to(61.5f,65.5f);
  act_tick((Cmd){.slot=6});
  walk_to(64.5f,65.5f);
  look_at(v(64.5f,19.5f,67.5f));
  use_shape(SINGLE,1);
  assert(world[k]==AIR && p->inv[FRUIT]==7);
  assert(savegame() && openworld(base,5,0,0)==1 && at(64,18,68)==SEA);
  puts("PASS barter, mine, craft, complete three live requests, irrigate, harvest and reload");
}
static void hamlet(const char *base) {
  assert(openworld(base,4,2,1701)==0);
  act_tick((Cmd){.slot=0,.bits=FLY});
  walk_to(64.5f,65.5f);
  look_at(v(64.5f,17.99f,68.5f));
  use_shape(BAKEHOUSE,18);
  int stove=idx(64,18,70);
  assert(world[stove]==OVEN);
  look_at(v(64.5f,18.5f,70.5f));
  use_shape(SINGLE,1);
  assert(world[stove]==BAKING);
  walk_to(68.5f,65.5f);
  look_at(v(68.5f,17.99f,68.5f));
  use_shape(INN,23);
  assert(at(69,18,69)==BED && at(67,18,69)==CHEST);
  walk_to(68.5f,68.5f);
  look_at(v(69.5f,18.5f,69.5f));
  use_shape(SINGLE,0);
  assert(self()->homeX==69);
  walk_to(68.5f,65.5f);
  act_tick((Cmd){.slot=-1,.bits=FLY});
  for(int i=0;i<35;i++) act_tick((Cmd){.slot=-1,.bits=JUMP});
  walk_to(65.5f,61.5f);
  look_at(v(66.5f,19.5f,69.5f));
  for(int i=0;i<75;i++) act_tick((Cmd){.slot=5});
  cabin_view(base,"hamlet");
  assert(savegame() && openworld(base,4,0,0)==1 && self()->homeX==69);
  for(int i=0;i<360 && world[stove]!=READY;i++) act_tick((Cmd){.slot=-1});
  assert(world[stove]==READY && at(67,18,69)==CHEST);
  puts("PASS bakehouse, oven, lodge, respawn point and saved vault block");
}

// Walk down from spawn, visit both branches and return using player commands.
static void approach_cave(void) {
  walk_to(64.5f,65.5f);
  walk_to(68.5f,65.5f);
  walk_to(68.5f,63.5f);
  look_at(v(68.5f,19.4f,58));
}
static void glow_route(const char *base) {
  assert(openworld(base,2,0,1701)==0);
  approach_cave();
  act_tick((Cmd){.slot=5});
  assert(savegame() && openworld(base,2,0,1)==1 && !glow_rank());
  cabin_view(base,"entrance");
  assert(openworld(base,1,0,1701)==0);
  Player *p=self();
  approach_cave();
  walk_to(68.5f,50.5f);
  walk_to(68.5f,43.5f);
  await_ground();
  assert(fl(p->pos.y)==FLOOR_Y);
  for (int i=WEST_MOTH;i<=EAST_MOTH;i++) {
    int side=i==WEST_MOTH ? -1 : 1;
    walk_to(roost_x(i)+.5f-side*2.2f,43.5f);
    act_tick((Cmd){.slot=5});
    look_at(add(s.crit[i].pos,v(0,1,0)));
    assert(victim(p,4)==i);
    if (i==WEST_MOTH) cabin_view(base,"roost");
    act_tick((Cmd){.slot=-1,.bits=USE});
    assert(bonded(s.crit+i) && p->inv[BUSH]==4-glow_rank());
    act_tick((Cmd){.slot=-1,.bits=USE});
    assert(p->inv[BUSH]==4-glow_rank());
    if (i==EAST_MOTH) cabin_view(base,"bond");
    assert(savegame() && openworld(base,1,0,0)==1 && glow_rank()==i-WEST_MOTH+1);
    walk_to(68.5f,43.5f);
  }
  walk_to(78.5f,43.5f);
  walk_to(78.5f,44.8f);
  for (int x=77;x<=79;x++) harvest(x,7,46,.5f);
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=4});
  assert(p->inv[PICK]==1);
  walk_to(78.5f,42.2f);
  harvest(78,8,40,.5f);
  harvest(78,7,40,.5f);
  assert(p->inv[STAR]==1);
  walk_to(78.5f,43.5f);
  walk_to(68.5f,43.5f);
  walk_to(68.5f,53.5f);
  walk_to(68.5f,61.5f);
  walk_to(66.5f,61.5f);
  deliver(10,STAR);
  assert(p->inv[FOOD]==4 && !p->inv[STAR]);
  assert(savegame() && openworld(base,1,0,0)==1 && glow_rank()==2 && p->inv[FOOD]==4);
  puts("PASS camp descent, two glowmoth bonds, repeat feeding, reload, ore, ascent and Pip barter");
}

static void pier_walk(void) {
  walk_to(64.5f,73.5f);
  walk_to(64.5f,83.3f);
  act_tick((Cmd){.slot=6});
  look_at(v(64.5f,18,86.5f));
}
static void lagoon_route(const char *base) {
  assert(openworld(base,1,0,1701)==0);
  pier_walk();
  assert(cast_cell(self(),aim(self()))>=0 && savegame());
  assert(openworld(base,1,0,0)==1);
  cabin_view(base,"pier");
  assert(openworld(base,2,0,1701)==0);
  pier_walk();
  Player *p=self();
  Angler *a=s.anglers;
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(a->timer>REEL_TICKS && p->inv[BEAN]==1);
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(!a->timer && !a->fish);
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(a->timer>REEL_TICKS && !p->inv[BEAN]);
  assert(savegame() && openworld(base,2,0,1)==1);
  while (a->timer>REEL_TICKS) act_tick((Cmd){.slot=-1});
  assert(a->timer==REEL_TICKS);
  cabin_view(base,"bite");
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(a->fish==1 && !a->timer);
  assert(savegame() && openworld(base,2,0,1)==1 && a->fish==1);
  walk_to(64.5f,80.5f);
  look_at(v(63.5f,18.5f,79.5f));
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(!a->fish && p->inv[FOOD]==2 && p->inv[BOARD]==15);
  walk_to(64.5f,88.5f);
  for (int i=0;i<45;i++) act_tick((Cmd){.slot=-1,.bits=DOWN});
  assert(get(eyes(p))==SEA && a->airUsed>0);
  look_at(v(64.5f,14,92));
  cabin_view(base,"reef");
  walk_to(64.5f,92.5f);
  harvest_to(64,13,94,.5f,SEA);
  assert(p->inv[JADE]==1);
  walk_to(64.5f,87.5f);
  for (int i=0;i<45;i++) act_tick((Cmd){.slot=-1,.bits=JUMP});
  assert(!a->airUsed && p->hp==10);
  for (int i=0;i<40 && p->pos.z>83.5f;i++) act_tick((Cmd){.slot=-1,.bits=JUMP,.dz=-1});
  assert(p->pos.z<84 && p->pos.y>=17.99f);
  assert(savegame() && openworld(base,2,0,1)==1 && p->inv[JADE]==1 && p->inv[FOOD]==2);
  puts("PASS pier walk, early reel, saved line, catch, oven, dive, arch, jadite and surface");
}

// Drive placement and planting through normal input, then obstruct Sol's porch.
static void courtyard(const char *base) {
  assert(openworld(base,3,2,1701)==0);
  act_tick((Cmd){.slot=0,.bits=FLY});
  walk_to(64.5f,65.5f);
  look_at(v(64.5f,17.99f,68.5f));
  use_shape(GREENHOUSE,24);
  assert(at(64,18,69)==SEA && at(64,21,69)==GLASS);
  walk_to(64.5f,67.5f);
  act_tick((Cmd){.slot=6});
  look_at(v(63.85f,18.99f,69.5f));
  use_shape(SINGLE,1);
  int crop=idx(63,19,69);
  assert(world[crop]==SPROUT && watered(crop));
  walk_to(64.5f,65.5f);
  walk_to(68.5f,65.5f);
  act_tick((Cmd){.slot=0});
  look_at(v(68.5f,17.99f,68.5f));
  use_shape(PAVILION,17);
  assert(at(69,20,69)==LAMP && at(68,20,69)==TILES);
  act_tick((Cmd){.slot=-1,.bits=FLY});
  for(int i=0;i<43;i++) act_tick((Cmd){.slot=-1,.bits=JUMP});
  walk_to(66.5f,74.5f);
  look_at(v(66.5f,19.5f,69.5f));
  cabin_view(base,"courtyard");
  walk_to(70.5f,68.5f);
  walk_to(70.5f,64.5f);
  for(int i=0;i<43;i++) act_tick((Cmd){.slot=-1,.bits=DOWN});
  walk_to(86.5f,64.5f);
  walk_to(86.5f,63.5f);
  stack_on(89,18,63,BOARD);
  walk_to(85.5f,63.5f);
  look_at(v(88.5f,19,63.5f));
  Mob *sol=s.crit+9;
  bool detour=false;
  D end=rain_start()+280;
  while (s.tick<end) {
    act_tick((Cmd){.slot=-1});
    assert(!blocked(sol->pos));
    if (!detour && fabsf(sol->pos.x-89.5f)>.9f && fl(sol->pos.z)==63) {
      detour=true;
      cabin_view(base,"detour");
      assert(savegame() && openworld(base,3,2,0)==1);
    }
  }
  assert(detour && dist(sol->pos,v(89.5f,18,62.5f))<.01f);
  assert(world[crop]==FRUIT && at(69,20,69)==LAMP);
  puts("PASS greenhouse irrigation and fruit, pavilion lights, porch detour and mid-walk reload");
}

#ifndef HEADLESS
static void fair_panels(const char *base);
#endif
// Continue the three-request Haven route with its earned inventory.
static void fair_route(const char *base) {
  homestead(base);
  Player *p=self();
  walk_to(65.5f,65.5f);
  walk_to(65.5f,64.5f);
  walk_to(78.5f,64.5f);
  walk_to(85.5f,64.5f);
  for (int z=65;z<=67;z++) {
    walk_to(85.5f,z+.5f);
    harvest(86,17,z,.5f);
    harvest(86,16,z,.5f);
  }
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=1});
  assert(p->inv[BLOCK]==4 && p->inv[GLASS]==3);
  walk_to(85.5f,64.5f);
  walk_to(87.5f,64.5f);
  assert(nearby(p,OVEN));
#ifndef HEADLESS
  fair_panels(base);
#else
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=KILN_MOSAIC});
#endif
  assert(p->inv[TILES]==10 && !p->inv[BLOCK] && p->inv[GLASS]==1);
  deliver(9,TILES);
  assert(p->inv[TILES]==2 && p->inv[COPPER]==4 && s.trust[1]==4);
  walk_to(85.5f,64.5f);
  walk_to(85.5f,71.5f);
  act_tick((Cmd){.slot=5});
  look_at(v(85.5f,20.6f,64.5f));
  while (s.tick<6400) act_tick((Cmd){.slot=-1});
  assert(night_market(1) && !night_market(0));
  assert(s.crit[8].pos.z==64.5f && s.crit[9].pos.z==64.5f);
  cabin_view(base,"fair");
  assert(savegame() && openworld(base,5,1,0)==1 && night_market(1));
  walk_to(85.5f,64.5f);
  walk_to(83.5f,64.5f);
  deliver(8,TILES);
  assert(!p->inv[TILES] && p->inv[WOOL]==4);
  walk_to(87.5f,64.5f);
  deliver(9,GLASS);
  assert(!p->inv[GLASS] && p->inv[LAMP]==10);
  walk_to(87.5f,66.5f);
  look_at(add(s.crit[9].pos,v(0,1.4f,0)));
  for(int j=0;j<65;j++) act_tick((Cmd){.slot=4});
  cabin_view(base,"sol");
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=10});
  assert(savegame() && openworld(base,5,1,0)==1 && p->inv[BOOTS]==1);
  assert(p->inv[COPPER]==2 && p->inv[WOOL]==2 && p->inv[LAMP]==10);
  puts("PASS fourth request, kiln mosaic, night market, two fair trades, boots and reload");
}

#ifndef HEADLESS
static void grove_panels(const char *base);
#endif
static void up_trail(void) {
  walk_to(65.5f,66.5f);
  walk_to(65.5f,64.5f);
  walk_to(54.5f,64.5f);
  walk_to(54.5f,49.5f);
  walk_to(54.5f,43.6f);
  await_ground();
  assert(fl(self()->pos.y)==GROVE_Y);
}
// Use the same locked copy path as World Select. These checkpoints are
// created only in the new directory allocated by --grove.
static void grove_checkpoint(const char *base,int slotId) {
  assert(savegame());
  Head h;
  memcpy(&h,packet,sizeof h);
  closeworld();
  assert(!copy_slot(base,7,slotId,1,h.sum));
  assert(openworld(base,7,1,0)==1 && !badmain);
}
static void grove_route(const char *base) {
  assert(openworld(base,7,1,1701)==0);
  Player *p=self();
  up_trail();
  act_tick((Cmd){.slot=5});
  look_at(v(54.5f,21.6f,40.5f));
  assert(victim(p,4)==FERN);
  grove_checkpoint(base,1);
  cabin_view(base,"fern");
#ifndef HEADLESS
  grove_panels(base);
#endif
  use_shape(SINGLE,0);
  Mob *m=s.crit+FERN;
  assert(m->hp==LEADING_FERN && p->inv[BUSH]==3 && p->inv[WOOL]==1);
  for(int i=0;i<95;i++) act_tick((Cmd){.slot=-1});
  assert(m->pos.z<39 && m->pos.z>37);
  float mid=m->pos.z;
  assert(savegame() && openworld(base,7,1,0)==1 && m->pos.z==mid);
  for(int i=0;i<110;i++) act_tick((Cmd){.slot=-1});
  assert(m->pos.z>34 && dist(p->pos,m->pos)>7);
  walk_to(54.5f,42.1f);
  walk_to(52.5f,42.1f);
  walk_to(52.5f,35.5f);
  look_at(v(54.5f,21.45f,33.8f));
  for(int i=0;i<150 && m->wait!=30;i++) act_tick((Cmd){.slot=-1});
  assert(m->wait==30 && m->hp==LEADING_FERN);
  cabin_view(base,"dig");
  for(int i=0;i<32;i++) act_tick((Cmd){.slot=-1});
  assert(m->hp==FOUND_ORE && at(53,21,32)==AIR);
  walk_to(52.5f,33.5f);
  harvest(53,20,32,.5f);
  assert(p->inv[COPPER]==1);
  walk_to(52.5f,35.5f);
  look_at(v(51.5f,21.5f,34.5f));
  use_shape(SINGLE,1);
  assert(p->inv[BUSH]==5);
  walk_to(52.5f,37.5f);
  harvest(49,22,37,.5f);
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=3});
  assert(p->inv[LAMP]==8 && !p->inv[COPPER]);
  walk_to(54.5f,37.5f);
  walk_to(54.5f,44.5f);
  act_tick((Cmd){.slot=0});
  look_at(v(54.5f,20.99f,39.5f));
  use_shape(ARBOR,19);
  assert(!p->inv[BOARD] && p->inv[BUSH]==3 && p->inv[LAMP]==7);
  int bed=idx(53,21,38);
  assert(world[bed]==CANE || world[bed]==BUD);
  assert(savegame() && openworld(base,7,1,0)==1 && m->hp==FOUND_ORE);
  for(int i=0;i<1080 && world[bed]!=RIPE;i++) act_tick((Cmd){.slot=-1});
  assert(world[bed]==RIPE);
  act_tick((Cmd){.slot=5});
  walk_to(55.6f,44.5f);
  look_at(v(54.5f,22.4f,38.5f));
  grove_checkpoint(base,2);
  cabin_view(base,"arbor");
  walk_to(54.5f,44.5f);
  walk_to(54.5f,40.5f);
  look_at(v(53.9f,21.5f,38.5f));
  assert(aim(p).k==bed);
  use_shape(SINGLE,1);
  assert(p->inv[BUSH]==5 && world[bed]!=RIPE);
  assert(savegame() && openworld(base,7,1,0)==1 && p->inv[BUSH]==5 && world[bed]!=RIPE);
  puts("PASS Fern, mid-trail reload, copper dig, forage, mine, craft, arbor, regrowth and harvest");
}

static V center_of(int k) { return v(k%W+.5f,k/(W*W)+.5f,k/W%W+.5f); }
static void court_walk(int i,int x,int z) {
  walk_to(px[i]+.5f+x,pz[i]+.5f+z*outward(i));
}
static void ring_test(int i,int n) {
  int k=bell(i,n);
  assert(look_at(center_of(k)).k==k);
  act_tick((Cmd){.slot=-1,.bits=USE});
  if(world[k]!=AWAKENED) printf("Court %d, %s\n",i,self()->note);
  assert(world[k]==AWAKENED);
}
static void solve_court(int i) {
  Player *p=self();
  assert(locked_court(i));
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(!boon(i));
  court_walk(i,1,-2);
  court_walk(i,1,1);
  court_walk(i,0,1);
  court_walk(i,0,3);
  if(i==ECHO) {
    for(int j=1;j<=3;j++) ring_test(i,j);
  } else if(i==PEARL) {
    court_walk(i,0,6);
    for(int j=0;j<26;j++) act_tick((Cmd){.slot=-1,.bits=DOWN});
    assert(get(eyes(p))==SEA);
    ring_test(i,1);
    for(int j=0;j<34;j++) act_tick((Cmd){.slot=-1,.bits=JUMP});
    court_walk(i,0,3);
  } else if(i==FROST) {
    court_walk(i,0,8);
    await_ground();
    ring_test(i,1);
    court_walk(i,0,3);
  } else {
    if (p->inv[BOARD]<3) {
      harvest(px[i]+2,s.court[i],pz[i]+2,.5f);
      act_tick((Cmd){.slot=-1,.op=CRAFT,.item=0});
    }
    for(int z=6;z>=4;z--)
      furnish(px[i],s.court[i]-1,pz[i]+z,BOARD,center_of(court_cell(i,0,-2,z)));
    assert(deck_count()==3);
    court_walk(i,0,6);
    ring_test(i,1);
    court_walk(i,0,3);
  }
  assert(!locked_court(i));
  court_walk(i,0,1);
  court_walk(i,1,1);
  court_walk(i,1,-2);
  court_walk(i,0,-2);
  await_ground();
  assert(look_at(center_of(court_cell(i,0,0,0))).k==court_cell(i,0,0,0));
}
static void follow_road(int i,int z) {
  int x=px[i],side=x<64 ? -1 : 1, dir=z<64 ? -1 : 1;
  walk_to(64.5f+side,66.5f);
  walk_to(64.5f+side,64.5f);
  for(int u=64+side*10;abs(u-64)<abs(x-64);u+=side*10) walk_to(u+.5f,64.5f);
  walk_to(x+.5f,64.5f);
  for(int w=64+dir*10;abs(w-64)<abs(z-64);w+=dir*10) walk_to(x+.5f,w+.5f);
  walk_to(x+.5f,z+.5f);
}
static void visit_shrine(int i) {
  int x=px[i], z=pz[i], dir=z<64 ? -1 : 1;
  follow_road(i,z-2*dir);
  await_ground();
  Hit h=look_at(v(x+.5f,self()->pos.y+.5f,z+.5f));
  assert(h.k>=0 && world[h.k]==RELIC);
  if (locked_court(i)) solve_court(i);
  // An outer farm can ripen on this very tick. The seal must be the
  // first edit and the crew must earn exactly one, even on a wide map.
  int seals=s.seals;
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(nc>=1 && changes[0]==h.k && world[h.k]==LAMP && s.seals==seals+1);
  for(int n=1;n<nc;n++) {
    int m=world[changes[n]];
    assert(changes[n]!=h.k && (m==BLOOM || m==FRUIT || m==BUD || m==RIPE));
  }
}
