#pragma once
enum { ADD_HALLS=ALL_TRAILS+1 };
// Only install in a new copy. Reconstruct the old unmined volume once
// from its own seed. Include air, the support under each actor's feet,
// dormant camps and pet routes. Never skip a conflict to finish a room.
static const char *vault_conflict(const State *t,const U *data,const U *natural) {
  int w=side_of(t),devices=0;
  for(int j=0;j<HALLS;j++) {
    VaultMap m=vault_map(t->seed,j);
    devices+=2*m.lanes+m.count;
  }
  for(int i=0;i<volume_of(t);i++)
    if(light_part(data[i]) && ++devices>LIGHT_LIMIT) return "TOO MANY LIGHT PARTS   R2 SKIP VAULTS";
  for(int z=38;z<=86;z++) for(int x=35;x<=53;x++) for(int y=2;y<=10;y++) {
    if(!hall_site(x,y,z)) continue;
    int k=x+(z+y*w)*w;
    if(data[k]!=natural[home_cell(x,y,z)]) {
      static char conflict[48];
      snprintf(conflict,sizeof conflict,"EDIT X%d Y%d Z%d   R2 SKIP VAULTS",x,y,z);
      return conflict;
    }
    for(int i=0;i<N;i++) {
      const Player *p=t->p+i;
      Body b=crew_body(t,i);
      b.low-=.08f;
      if(in_cell(p->pos,b,x,y,z) ||
         (p->homeX==x && p->homeZ==z && y>=p->homeY-1 && y<=p->homeY+1) ||
         (p->mine && p->aim==k) || (t->anglers[i].timer && t->anglers[i].cell==k))
        return "CREW IN MINE   R2 SKIP VAULTS";
    }
    for(int i=0;i<M;i++) {
      if(in_cell(t->crit[i].pos,(Body){.46f,-.08f,1.85f},x,y,z))
        return "RESIDENT IN MINE   R2 SKIP VAULTS";
      if(i>=HERD || !t->herd[i].order) continue;
      const Bond *b=t->herd+i;
      for(int h=0;h<2;h++) {
        D q=paw_id(x,y+h,z);
        if(q && (q==b->home || q==b->leg || q==b->scent)) return "PET ROUTE   R2 SKIP VAULTS";
      }
    }
  }
  return NULL;
}
static const char *restore_halls(State *t,U *data) {
  if(has_halls(t)) return "THE VAULTS ARE ALREADY HERE";
  if(t->crit[WEST_MOTH].kind!=MOTH) return "ADD GLOWDEEP FIRST";
  U *natural=calloc(HOME_AREA,H);
  if(!natural) return "NOT ENOUGH MEMORY";
  D rng=t->seed;
  geology(natural,NULL,t->seed,terrain_style(t),&rng);
  const char *issue=vault_conflict(t,data,natural);
  free(natural);
  if(!issue) install_halls(t,data);
  return issue;
}
