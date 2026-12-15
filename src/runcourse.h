#pragma once
static int track_stock(int tile) { return tile==RUN_BELL ? BLOCK : tile==RUN_CLOCK ? LAMP : WOOL; }
// Run Clock courses are read from the blocks on the island. Replacing one
// arrangement with another preserves a separate best for each layout.
enum { RUN_UP=10, RUN_DOWN=6, RIBBON_FINISH=1, RIBBON_FOUR=2, RIBBON_HIGH=4, RUN_RIBBONS=7 };
typedef struct {
  D origin,layout,bell[MAX_RUN_BELLS],mat[16];
  int count,springs,low,high;
} RunCourse;
static D track_tile(int k) {
  return valid_cell(k) ? paw_id(k%W,k/(W*W)+1,k/W%W) : 0;
}
static bool inside_run(D start,int x,int y,int z) {
  int h=y+1-(int)(start>>16);
  return abs(x-(int)(start&255))<=RUN_RANGE && abs(z-(int)((start>>8)&255))<=RUN_RANGE &&
         h>=-RUN_DOWN && h<=RUN_UP;
}
static RunCourse read_course(BlockRead map,int w,D start) {
  RunCourse c={.origin=start};
  if(!paw_inside(start,w) || final_block(map,tie_index(start,w))!=RUN_CLOCK) return c;
  int x=start&255,z=(start>>8)&255,y=(int)(start>>16)-1;
  c.low=c.high=y;
  D h=hash(0x67b962u^start);
  // Scan a plane at a time in row order. Ordinarily no copies are
  // necessary. For an in-flight build, overlay only the cells inside
  // this plane in wire order, including repeated writes to one tile.
  int left=max(0,x-RUN_RANGE),right=min(w-1,x+RUN_RANGE);
  int startZ=max(0,z-RUN_RANGE),stopZ=min(w-1,z+RUN_RANGE),span=right-left+1;
  enum { SIDE=2*RUN_RANGE+1 };
  U layer[SIDE*SIDE];
  for(int j=max(0,y-RUN_DOWN);j<=min(H-3,y+RUN_UP);j++) {
    int base=(j*w+startZ)*w+left;
    if(map.count) {
      for(int k=startZ;k<=stopZ;k++)
        memcpy(layer+(k-startZ)*span,map.blocks+base+(k-startZ)*w,span);
      for(int n=0;n<map.count;n++) {
        int rel=(int)map.index[n]-base;
        if(rel>=0 && rel<(stopZ-startZ)*w+span && rel%w<span)
          layer[rel/w*span+rel%w]=map.edits[n*5+4];
      }
    }
    for(int k=startZ;k<=stopZ;k++) {
      const U *row=map.count ? layer+(k-startZ)*span : map.blocks+base+(k-startZ)*w;
      for(int i=left;i<=right;i++) {
        int a=row[i-left];
        if(a!=RUN_BELL && a!=SPRING_MAT) continue;
        D tile=paw_id(i,j+1,k);
        h=hash(h^tile^((D)a<<24));
        if(a==SPRING_MAT) {
          if(c.springs<LEN(c.mat)) c.mat[c.springs]=tile;
          c.springs++;continue;
        }
        c.low=min(c.low,j);c.high=max(c.high,j);
        if(c.count<MAX_RUN_BELLS) c.bell[c.count]=tile;
        c.count++;
      }
    }
  }
  c.layout=h ? h : 1;
  return c;
}
static RunCourse live_course(D origin) {
  typedef struct { RunCourse course; D rev; } Viewed;
  static Viewed recent[N+1];
  static unsigned nextCache;
  for(int j=0;j<LEN(recent);j++)
    if(recent[j].rev==terrainRevision && recent[j].course.origin==origin) return recent[j].course;
  Viewed *e=recent+nextCache++%LEN(recent);
  e->course=read_course((BlockRead){.blocks=world},W,origin);
  e->rev=terrainRevision;
  return e->course;
}
static int run_record(const RunBook *book,D origin,D layout) {
  for(int i=0;i<RUN_RECORDS;i++)
    if(book->best[i].origin==origin && book->best[i].layout==layout) return i;
  return -1;
}
static int ring_order(D order,int i) { return (int)(order>>(4*i)&15)-1; }
static unsigned rung(D order) {
  unsigned bits=0;
  while(order) { bits|=1u<<(order&15);order>>=4; }
  return bits>>1;
}
static int rung_count(D order) {
  int n=0;
  while(order) { order>>=4;n++; }
  return n;
}
static bool layout_matches(const RunLap *l,const RunCourse *c) {
  return l->origin==c->origin && l->layout==c->layout && l->count==c->count;
}
static bool valid_lap(RunLap l,int w,bool complete) {
  if(!paw_inside(l.origin,w) || !l.layout || !l.seat || l.seat>N || l.count<2 ||
      l.count>MAX_RUN_BELLS || l.ticks>RUN_DURATION) return false;
  unsigned mask=0;
  for(D o=l.order;o;o>>=4) {
    int i=ring_order(o,0);
    if(i<0 || i>=l.count || (mask&(1u<<i))) return false;
    mask|=1u<<i;
  }
  return complete ? mask==(1u<<l.count)-1 && l.ticks>l.count :
         l.ticks>=rung_count(l.order);
}
static bool valid_run_book(const State *t) {
  const RunBook *b=&t->runs;
  static const RunBook empty;
  if(!b->built) return !memcmp(b,&empty,sizeof empty);
  if(b->built!=1 || b->write>=RUN_RECORDS || b->reserved || (b->medals&~RUN_RIBBONS)) return false;
  int w=side_of(t),n=0;
  for(int i=0;i<RUN_RECORDS;i++) {
    RunLap a=b->best[i];
    if(!a.origin) {
      if(memcmp(&a,empty.best,sizeof a)) return false;
      continue;
    }
    if(n++!=i || !valid_lap(a,w,true) || run_record(b,a.origin,a.layout)!=i ||
       (a.count>=4 && !(b->medals&RIBBON_FOUR))) return false;
  }
  if((n<RUN_RECORDS && b->write!=n) || (!n && b->medals) || (n && !(b->medals&RIBBON_FINISH))) return false;
  for(int i=0;i<N;i++) {
    PadContact p=b->pad[i];
    if(p.kind>MAT_LEAP || p.age>18 || (p.kind && (!p.serial || !p.age || !paw_inside(p.pad,w))) ||
       (!p.kind && (p.pad || p.age))) return false;
    CourseRun r=b->run[i];
    if(!r.mode) { if(memcmp(&r,empty.run,sizeof r)) return false;continue; }
    RunLap a=r.lap;
    bool done=r.mode>=RUN_DONE;
    if(r.mode>RUN_BEST || !valid_lap(a,w,done) || a.seat!=i+1 || r.wait>RUN_DURATION ||
       (r.mode<RUN_LIVE && (a.ticks || a.order)) || (r.mode>=RUN_LIVE && r.wait) ||
       (done && (!r.show || r.show>150 || !(b->medals&RIBBON_FINISH))) ||
       (!done && r.show)) return false;
  }
  return true;
}
static bool valid_run_tiles(const State *t,BlockRead map) {
  if(!t->runs.built) return true;
  for(int j=0;j<N;j++) {
    CourseRun r=t->runs.run[j];
    if(!r.mode || r.mode>=RUN_DONE) continue;
    RunLap l=r.lap;
    // Validate the entire course on restore or when a course block
    // changes in transit. Reuse the indexed live scan otherwise.
    bool pending=false;
    if(map.blocks==world) for(int n=0;n<map.count;n++) {
      int k=map.index[n];
      if((track_block(world[k]) || track_block(map.edits[n*5+4])) &&
         inside_run(l.origin,k%W,k/(W*W),k/W%W)) { pending=true;break; }
    }
    RunCourse c=map.blocks==world && !pending ? live_course(l.origin) :
                read_course(map,side_of(t),l.origin);
    if(!layout_matches(&l,&c)) return false;
  }
  return true;
}
