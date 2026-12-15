#pragma once
// Validate relative keys before converting to an index in the incoming
// island. Its width can differ from the island on the title screen.
static bool valid_families(const State *t) {
  const Families *r=&t->reef;
  static const Families empty;
  if(!r->visited) return !memcmp(r,&empty,sizeof empty);
  if((r->home>>(COVES*YOUNG)) || (r->visited>>COVES) || r->reserved) return false;
  int calls=0,full=0;
  for(int c=0;c<COVES;c++) {
    if(home_count(t,c)==YOUNG) full++;
    int k=r->den[c];
    if(!(r->visited&(1<<c))) {
      if(k || family_mask(t,c) || memcmp(r->site[c],empty.site[c],sizeof r->site[c])) return false;
      continue;
    }
    if(!cove_exists(t,c) || k<1 || k>POOL_LAYER || (k-1)%POOL_U==0 || (k-1)%POOL_U==POOL_U-1 ||
       k<=POOL_U || k>POOL_LAYER-POOL_U || (c==1 && pool_u(k)>59) ||
       (c==2 && pool_d(c,k)<7)) return false;
  }
  for(int i=0;i<N;i++) {
    const Escort *e=r->lead+i;
    if(r->rest[i]>BURST_WAIT || r->glide[i]>BURST_TICKS || r->glide[i]>r->rest[i] ||
       (!full && r->rest[i])) return false;
    if(!e->child) {
      if(memcmp(e,empty.lead,sizeof *e)) return false;
      continue;
    }
    if(e->child>COVES*YOUNG || !(r->visited&(1<<family_of(e->child)))) return false;
    int bit=1<<(e->child-1);
    if(((calls|r->home)&bit) || e->facing>6 ||
       !e->from || e->from>POOL_CELLS || !e->to || e->to>POOL_CELLS ||
       e->wait>WAIT_AT_CELL || (e->wait && (e->wait==WAIT_AT_CELL)!=!!e->phase) ||
       e->phase>SHELL_STEPS) return false;
    int side=stroke_side(e);
    if(e->phase ? side<0 || pool_step(e->from,side)!=e->to : e->from!=e->to) return false;
    calls|=bit;
  }
  for(int c=0;c<COVES;c++) if(r->den[c]) {
    int n=0,keys[2*YOUNG];
    for(int j=0;j<YOUNG;j++) {
      int k=r->site[c][j],mask=1<<(escort_id(c,j+1)-1);
      if(k>POOL_CELLS || (!!k)==!!((calls|r->home)&mask)) return false;
      if(k) keys[n++]=k;
      if(r->home&mask) keys[n++]=berth(r->den[c],j+1);
    }
    for(int i=0;i<N;i++) {
      const Escort *e=r->lead+i;
      if(!e->child || family_of(e->child)!=c) continue;
      keys[n++]=e->from;
      if(e->to!=e->from) keys[n++]=e->to;
    }
    for(int i=0;i<n;i++) {
      if(under_mother(c,r->den[c],keys[i])) return false;
      for(int j=0;j<i;j++) if(keys[i]==keys[j]) return false;
    }
  }
  return true;
}
static bool wet_cell(BlockRead map,int w,int c,int k) {
  V q=pool_pos(c,k);
  return final_block(map,fl(q.x)+(fl(q.z)+fl(q.y)*w)*w)==SEA;
}
static bool valid_coves(const State *t,BlockRead map) {
  const Families *r=&t->reef;
  if(!r->visited) return true;
  int w=side_of(t);
  for(int c=0;c<COVES;c++) if(r->den[c]) {
    for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) {
      int k=r->den[c]+i+j*POOL_U;
      V q=pool_pos(c,k);
      int above=fl(q.x)+(fl(q.z)+(1+fl(q.y))*w)*w;
      if(!wet_cell(map,w,c,k) || !wet_cell(map,w,c,k+POOL_LAYER) || final_block(map,above)!=AIR)
        return false;
    }
    for(int j=0;j<YOUNG;j++) if(r->site[c][j] && !wet_cell(map,w,c,r->site[c][j])) return false;
  }
  for(int i=0;i<N;i++) if(r->lead[i].child) {
    const Escort *e=r->lead+i;
    int c=family_of(e->child);
    if(!wet_cell(map,w,c,e->from) || !wet_cell(map,w,c,e->to)) return false;
  }
  return true;
}
static bool family_continues(const State *t) {
  if((s.reef.home&~t->reef.home) || (s.reef.visited&~t->reef.visited)) return false;
  for(int c=0;c<COVES;c++)
    if(s.reef.den[c] && t->reef.den[c]!=s.reef.den[c]) return false;
  return true;
}
