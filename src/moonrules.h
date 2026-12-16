#pragma once
// The under-glass stone has at most 49 positions and four flower masks.
// Search the real stops, including the effects of crossed flowers. The
// hint always starts at the current position, even after a long detour.
enum { MOON_NODES=4*MOON_CELLS };
typedef struct { int direction,remaining; } MoonHint;
static inline int moon_node(int cell,int petals) { return petals*MOON_CELLS+cell; }
static inline MoonHint moon_route(const MoonMap *a,int cell,int petals,U *depth) {
  U queue[MOON_NODES],first[MOON_NODES];
  memset(depth,255,MOON_NODES);
  int head=0,n=1,start=moon_node(cell,petals);
  queue[0]=start;
  first[start]=4;
  depth[start]=0;
  int goal=moon_node(a->nest,a->flowers);
  while (head<n) {
    int q=queue[head++];
    if (q==goal) continue;
    for (int d=0;d<4;d++) {
      int p=q/MOON_CELLS;
      int k=moon_step(a,q%MOON_CELLS,d,&p);
      int next=moon_node(k,p);
      if (depth[next]!=255) continue;
      depth[next]=depth[q]+1;
      first[next]=q==start ? d : first[q];
      queue[n++]=next;
    }
  }
  return (MoonHint){depth[goal] && depth[goal]!=255 ? first[goal] : -1,depth[goal]};
}
static bool moon_playable(int id,int cell,int petals,D turns) {
  static U distance[MOON_BOARDS][MOON_NODES];
  static bool ready[MOON_BOARDS];
  const MoonMap *a=moonMaps+id;
  if ((unsigned)cell>=MOON_CELLS || (petals&~a->flowers)) return false;
  if (!ready[id]) {
    moon_route(a,a->start,0,distance[id]);
    ready[id]=true;
  }
  D steps=distance[id][moon_node(cell,petals)];
  return steps!=255 && steps<=turns;
}
static bool moon_transition(const MoonMap *a,int cell,int p,int d,int to,int after) {
  return cell!=to && moon_step(a,cell,d,&p)==to && p==after;
}
static bool valid_moons(const State *t) {
  static const Hollows empty;
  if (!t->hollow.built) return !memcmp(&t->hollow,&empty,sizeof empty);
  if (t->hollow.built!=1 || !t->far.layout) return false;
  for (int id=0;id<MOON_BOARDS;id++) {
    const MoonMap *a=moonMaps+id;
    MoonGame b=t->hollow.game[id];
    if (!b.revision) {
      MoonGame start={.cell=a->start};
      if(memcmp(&b,&start,sizeof b)) return false;
      continue;
    }
    if (!moon_ready(t,id) || b.revision>0x7fffffffu ||
        (b.when>t->tick && b.when-t->tick<0x80000000u) ||
        (b.best && (b.best<a->par || b.best>b.revision)) ||
        b.author>=N || b.slides>b.revision || !b.action || b.action>MOON_AGAIN ||
        !moon_playable(id,b.cell,b.petals,b.slides) ||
        !moon_playable(id,b.from,b.before,b.revision) ||
        (moon_done(a,b) && (!b.best || b.best>b.slides))) return false;
    if (b.action==MOON_AGAIN) {
      if (b.cell!=a->start || b.petals || b.slides) return false;
    } else if (b.action==MOON_UNDO) {
      bool ok=false;
      for(int d=0;d<4;d++) if(moon_transition(a,b.cell,b.petals,d,b.from,b.before)) ok=true;
      if(!ok || b.revision<b.slides+2u || moon_done(a,b) ||
         (b.from==a->nest && b.before==a->flowers) ||
         !moon_playable(id,b.from,b.before,b.slides+1)) return false;
    } else if (!b.slides || (b.from==a->nest && b.before==a->flowers) ||
               !moon_transition(a,b.from,b.before,b.action-1,b.cell,b.petals) ||
               !moon_playable(id,b.from,b.before,b.slides-1)) return false;
  }
  return true;
}
static bool moons_continue(const State *t) {
  if(t->hollow.built!=s.hollow.built) return false;
  if(t->hollow.built) for(int i=0;i<MOON_BOARDS;i++) {
    const MoonGame *b=t->hollow.game+i,*a=s.hollow.game+i;
    if (b->revision<a->revision || (a->best && (!b->best || b->best>a->best)) ||
        (a->revision==b->revision && memcmp(a,b,sizeof *a))) return false;
    if(b->revision==a->revision+1) {
      if(b->from!=a->cell || b->before!=a->petals) return false;
      if(b->action==MOON_UNDO) {
        if(!a->slides || !a->action || a->action>4 || b->cell!=a->from ||
           b->petals!=a->before || b->slides!=a->slides-1) return false;
      } else if(b->action!=MOON_AGAIN && b->slides!=min(255,a->slides+1)) return false;
      U best=a->best;
      if(moon_done(moonMaps+i,*b) && (!best || b->slides<best)) best=b->slides;
      if(b->best!=best) return false;
    }
  }
  return true;
}
// Only generation and a checked copy can carve these cells. A new
// snapshot must contain the complete structure, including the empty
// volume. Live updates cannot replace even an empty cell in a hall.
static bool valid_hollows(const State *t,const U *blocks) {
  if (!t->hollow.built) return true;
  for (int i=0;i<SHORES;i++) for (int d=105;d<=119;d++) for (int u=50;u<=78;u++)
    for(int y=5;y<=13;y++) if(moon_span(u,y,d) &&
       blocks[moon_index(i,u,y,d)]!=moon_block(t,i,u,y,d)) return false;
  return true;
}
