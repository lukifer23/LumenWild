#pragma once
// Night raids on a base of your own. A raid only starts from a watchfire
// someone lights, and only then can creatures break blocks. Every block
// they take is written down here and put back when the raid is over.
enum { RAID_REACH=12, RAID_TRAPS=48, RAID_WAVES=5, RAID_CROWD=6, DUSK=5542 };
enum { RAID_IDLE, RAID_SET, RAID_ON, RAID_MEND };
enum { HELD_GATE=1, HELD_TEMPER=3, HELD_EMBERS=6, HELD_GOLD=10 };
static bool raid_part(int m) { return m>=WATCHFIRE && m<=CRUSHER; }
static bool dart_post(int m) { return m>=DART_N && m<=DART_W; }
static bool raid_rules(void) { return s.raid.ready && (s.mode==0 || s.mode==3); }
static bool raid_lit(void) { return s.raid.phase==RAID_SET || s.raid.phase==RAID_ON; }
// Three bytes of position, independent of the width of the map.
static D cell_tile(int k) { return (D)(k%W) | (D)(k/W%W)<<8 | (D)(k/(W*W))<<16; }
static int tile_cell(D q,int w) { return (q&255)+(int)((q>>8)&255)*w+(int)((q>>16)&255)*w*w; }
typedef struct { U item,n; } TrapPart;
static const TrapPart *trap_parts(int block) {
  static const TrapPart fire[3]={{LOG,4},{BLOCK,2},{COPPER,1}},spikes[3]={{BOARD,1},{COPPER,1}},
    dart[3]={{BLOCK,2},{COPPER,2},{BOARD,1}},crush[3]={{BLOCK,3},{COPPER,2},{0,0}};
  return block<=WATCHFIRE_LIT ? fire : block==SPIKES ? spikes : block==CRUSHER ? crush : dart;
}
static D wreck_tile(D w) { return w&0xffffff; }
static int wreck_block(D w) { return w>>24; }
static int wrecks(const State *t) {
  int n=0;
  while(n<WRECKS && t->raid.wreck[n]) n++;
  return n;
}
static int wreck_at(int k) {
  D q=cell_tile(k);
  for(int i=0;i<WRECKS && s.raid.wreck[i];i++) if(wreck_tile(s.raid.wreck[i])==q) return i;
  return -1;
}
static bool valid_raid(const State *t) {
  const Raid *r=&t->raid;
  if(!r->ready) return !memcmp(r,&(Raid){0},sizeof *r);
  if(r->ready!=1 || r->built>1 || r->phase>RAID_MEND || (r->phase && !r->built)) return false;
  Raid rest={.ready=1,.built=r->built,.held=r->held};
  if(!r->phase) return !memcmp(r,&rest,sizeof rest);
  if((t->mode!=0 && t->mode!=3) || r->wave>RAID_WAVES || r->left>24 || r->fire>r->full || r->full>105 || r->side>8 ||
     r->crew>N || r->spare[0] || r->spare[1] || r->spare[2] || (r->phase==RAID_ON && (!r->fire || t->hunt.area))) return false;
  int w=side_of(t);
  if((int)(r->site&255)>=w || (int)((r->site>>8)&255)>=w || (r->site>>16)<1 || (r->site>>16)>=H-2) return false;
  bool end=false;
  for(int i=0;i<WRECKS;i++) {
    D q=r->wreck[i];
    if(!q) { end=true;continue; }
    if(end || (q>>16&255)<1 || (q>>16&255)>=H || (int)(q&255)>=w || (int)((q>>8)&255)>=w ||
       !wreck_block(q) || !valid_block(wreck_block(q)) || wreck_block(q)==SEA) return false;
  }
  for(int i=0;i<SHOTS;i++) {
    const TrapShot *a=r->shot+i;
    if(a->life>30 || a->reach>10 || a->spare || (a->life && ((a->tile>>16)>=H || !raid_part(a->kind)))) return false;
  }
  return true;
}
static bool lit_site(const State *t,int k) {
  return (t->raid.phase==RAID_SET || t->raid.phase==RAID_ON) && k==tile_cell(t->raid.site,side_of(t));
}
