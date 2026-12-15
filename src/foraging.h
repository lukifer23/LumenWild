#pragma once
static bool trail_clear(float z) {
  int row=fl(z-.42f);
  return solid(at(GROVE_X,GROVE_Y-1,row)) && !door(at(GROVE_X,GROVE_Y-1,row)) &&
         at(GROVE_X,GROVE_Y,row)==AIR && at(GROVE_X,GROVE_Y+1,row)==AIR;
}
static const char *fern_prompt(void) {
  Mob *m=s.crit+FERN;
  if (m->hp==WAITING_FERN) return "FERN - L2 OFFER A BERRY";
  if (m->hp==FOUND_ORE) return "FERN - CHECK THE DIG AT 54 32";
  if (m->pos.z<=dig_stop) return "FERN IS DIGGING";
  if (!trail_clear(m->pos.z-.04f)) return "FERN - CLEAR PATH AND FILL HOLES";
  return "FOLLOW FERN NORTH";
}
static void feed_fern(Player *p,int item) {
  Mob *m=s.crit+FERN;
  if (m->hp!=WAITING_FERN || item!=BUSH || (!p->inv[BUSH] && s.mode!=2)) {
    msg(p,fern_prompt());
    return;
  }
  if (p->inv[WOOL]>=999) { msg(p,"MAKE ROOM FOR FLEECE"); return; }
  if (s.mode!=2) p->inv[BUSH]--;
  give(p,WOOL,1);
  m->hp=LEADING_FERN;
  m->wait=36;
  allmsg("FERN GAVE FLEECE - FOLLOW HER NORTH");
}
static void guide_step(Mob *m,Player *p,float distance) {
  if (m->hp!=LEADING_FERN || distance>7) {
    if (distance<7) m->a=atan2f(p->pos.x-m->pos.x,m->pos.z-p->pos.z);
    return;
  }
  if (m->pos.z>dig_stop) {
    if (m->wait) { m->wait--; return; }
    m->a=0;
    float z=fmaxf(dig_stop,m->pos.z-.04f);
    if (!trail_clear(z) || mob_blocked(m,v(m->pos.x,m->pos.y,z))) return;
    for (int i=0;i<N;i++)
      if (present_player(i) && dist(s.p[i].pos,v(m->pos.x,m->pos.y,z))<.78f) return;
    m->pos.z=z;
    if (z==dig_stop) m->wait=60;
    return;
  }
  m->a=0;
  if (m->wait && --m->wait) return;
  if (nc+3>LEN(changes)) return;
  // Only remove the original loose soil. Never replace a player's edits or
  // regenerate copper that was mined before the guide arrived.
  for (int x=GROVE_X-1;x<=GROVE_X+1;x++) {
    int k=idx(x,GROVE_Y,DIG_Z);
    if (world[k]==MOUND) change(k,AIR);
  }
  m->hp=FOUND_ORE;
  allmsg("FERN FINISHED DIGGING - CHECK 54 32");
}
static void pick_berries(Player *p,int k) {
  if (world[k]!=RIPE) { msg(p,"WAIT FOR RED BERRIES"); return; }
  int berries=nourished(p-s.p,BERRY_BUN) ? 3 : 2;
  if (p->inv[BUSH]>999-berries) {
    msg(p,berries==3 ? "MAKE ROOM FOR THREE BERRIES" : "MAKE ROOM FOR TWO BERRIES");
    return;
  }
  if (nc==LEN(changes)) return;
  change(k,CANE);
  give(p,BUSH,berries);
  msg(p,berries==3 ? "BERRY BUN   +3 BERRIES" : "PICKED 2 BERRIES - CANES REGROW");
}
