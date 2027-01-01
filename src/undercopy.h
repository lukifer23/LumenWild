#pragma once
enum { ADD_UNDER=8*ADD_HALLS };
// Tunnels, mined ore and the docks' own pilings give way, as they do on a
// new island. Anything an explorer built stays, and so does the copy's
// old ground. Nobody may be standing in it.
static bool built_here(const U *data,int k,int area,int natural) {
  int a=data[k];
  if (a==natural || a==AIR || a==SEA || a==ROCK || a==DIRT || a==SAND || a==CHAR || a==COPPER || a==STAR) return false;
  if (a!=LOG) return true;
  while (k/area<=UNDER_TOP) if (data[k+=area]!=LOG) return true;
  return false;
}
static const char *restore_underway(State *t,U *data) {
  if (t->under.built) return "THE UNDERWAY IS ALREADY HERE";
  if (t->crit[WEST_MOTH].kind!=MOTH) return "ADD GLOWDEEP FIRST";
  U *natural=calloc(HOME_AREA,H);
  if (!natural) return "NOT ENOUGH MEMORY";
  D rng=t->seed;
  geology(natural,NULL,t->seed,terrain_style(t),&rng);
  int w=side_of(t);
  const char *issue=NULL;
  static char spot[48];
  for (int y=1;y<=UNDER_TOP && !issue;y++) for (int z=UNDER_Z0;z<=UNDER_Z1 && !issue;z++) for (int x=UNDER_X0;x<=UNDER_X1 && !issue;x++) {
    if (under_cell(x,y,z)==255) continue;
    int k=x+(z+y*w)*w;
    if (built_here(data,k,w*w,natural[home_cell(x,y,z)])) {
      snprintf(spot,sizeof spot,"%.12s AT X%d Y%d Z%d   SKIP UNDERWAY",names[data[k]],x,y,z);
      issue=spot;
    }
    for (int i=0;i<N;i++) {
      const Player *p=t->p+i;
      Body b=crew_body(t,i);
      b.low-=.08f;
      if (in_cell(p->pos,b,x,y,z) || (p->homeX==x && p->homeZ==z && y>=p->homeY-1 && y<=p->homeY+1) ||
          (p->mine && p->aim==k) || (t->anglers[i].timer && t->anglers[i].cell==k)) issue="CREW IN THE WAY   SKIP THE UNDERWAY";
    }
    for (int i=0;i<M;i++) {
      if (in_cell(t->crit[i].pos,(Body){.46f,-.08f,1.85f},x,y,z)) issue="RESIDENT IN THE WAY   SKIP THE UNDERWAY";
      if (i>=HERD || !t->herd[i].order) continue;
      const Bond *b=t->herd+i;
      for (int h=0;h<2;h++) {
        D q=paw_id(x,y+h,z);
        if (q && (q==b->home || q==b->leg || q==b->scent)) issue="PET ROUTE   SKIP THE UNDERWAY";
      }
    }
  }
  free(natural);
  if (!issue) install_underway(t,data);
  return issue;
}
