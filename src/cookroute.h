#pragma once
// Start with a brand-new Haven. Mine, trade, plant, open the fair,
// earn the boots and take a moon eel back across the island.
// This entire route, including the previous village jobs and reloads,
// uses player actions only. No edits to terrain, clocks or stock.
static void market_kitchen(const char *base) {
  slot=5;
  fair_route(base);
  openpage(PLAY);
  Player *p=self();
  assert(day_scale()==1 && night_market(1));
  walk_to(87.5f,65.5f);
  walk_to(89.5f,65.5f);
  walk_to(89.5f,66.5f);
  harvest(92,18,66,.5f);
  walk_to(89.5f,69.5f);
  harvest(92,18,69,.5f);
  act_tick((Cmd){.slot=-1,.op=CRAFT,.item=12});
  walk_to(89.5f,65.5f);
  walk_to(87.5f,65.5f);
  walk_to(87.5f,64.5f);
  walk_to(76.5f,64.5f);
  walk_to(65.5f,64.5f);
  walk_to(65.5f,65.5f);
  walk_to(61.5f,65.5f);
  walk_to(61.5f,72.5f);
  walk_to(64.5f,72.5f);
  pier_walk();
  assert(cast_cell(p,aim(p))>=0);
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(s.anglers[0].timer);
  while(s.anglers[0].timer>GOLD_TICK) act_tick((Cmd){.slot=-1});
  act_tick((Cmd){.slot=-1,.bits=USE});
  assert(s.anglers[0].fish==1 && basket(&s,0,MOON_EEL)==1);
  walk_to(64.5f,72.5f);
  walk_to(61.5f,72.5f);
  walk_to(61.5f,65.5f);
  walk_to(65.5f,65.5f);
  walk_to(65.5f,64.5f);
  walk_to(76.5f,64.5f);
  walk_to(87.5f,64.5f);
  walk_to(87.5f,65.5f);
  act_tick((Cmd){.slot=5});
  assert(look_at(v(88.5f,18.79f,66.5f)).k==idx(88,18,66));
  assert(pie_yield(idx(88,18,66))==3 && can_cook(p,aim(p)) && night_market(1));
  assert(p->inv[BOARD]==16 && p->inv[BUSH]==6 && p->inv[BEAN]==5 && p->inv[FOOD]==1 && p->inv[FRUIT]==7);
  assert(savegame() && openworld(base,5,0,1)==1 && !badmain && valid(&s));
  assert(basket(&s,0,MOON_EEL)==1);
  openpage(PLAY);
  hd=0;
}
